// Included only in the opted-in CryAnimation build. Slots live in the same module as
// vertex commands, so a delayed worker never calls back into unloaded project code.
#include "MeshDynamics.h"
#include "StudioComputeAdapter.inl"
#include <deque>
namespace StudioMesh
{
struct Slot
{
    CryCriticalSection lock;
    IVertexAnimation* owner=nullptr;
    unsigned revision=0;
    Frame frame;
    Simulation sim;
    GpuAdapter gpu;
    Telemetry metrics;
    bool wasGpu=false;
};
struct Registry
{
    CryCriticalSection lock;
    // End insertion keeps the addresses held by render jobs valid.
    std::deque<Slot> slots;
};
static Registry& registry(){static Registry instance;return instance;}

extern "C" __declspec(dllexport) int StudioSurfaceV7(unsigned api,unsigned index,IVertexAnimation* owner,
                 const Frame* frame,const void* blob,unsigned length,Stats* output,Telemetry* metrics)
{
    if(api!=Version||index>=4*4096)return 0;
    auto& reg=registry();
    CryAutoLock<CryCriticalSection> mapLock(reg.lock);
    if(index>=reg.slots.size()){
        if(!owner)return 1;
        reg.slots.resize(index+1);
    }
    Slot& slot=reg.slots[index];
    if(!owner || blob)
    {
        CryAutoLock<CryCriticalSection> lock(slot.lock);
        slot.owner=nullptr;++slot.revision;
        slot.gpu.clear();slot.metrics={};slot.wasGpu=false;
        slot.sim=Simulation();
        if(!owner)return 1;
        if(!slot.sim.model.load(blob,length))return 0;
        slot.owner=owner;
    }
    if(slot.owner!=owner||!frame)return 0;
    slot.frame=*frame;
    if(output)
    {
        CryAutoLock<CryCriticalSection> lock(slot.lock);
        *output=slot.sim.st;
        if(metrics)*metrics=slot.metrics;
    }
    return 1;
}

struct Deform : VertexCommand
{
    Slot* target=nullptr;
    unsigned slot=0,revision=0;
    Frame frame;
    Deform():VertexCommand(&apply){}
    static void apply(VertexCommand& raw,CVertexData& data)
    {
        auto& cmd=static_cast<Deform&>(raw);
        auto& slot=*cmd.target;
        CryAutoLock<CryCriticalSection> guard(slot.lock);
        if(slot.revision!=cmd.revision)return;
        Simulation& sim=slot.sim;
        if(data.GetVertexCount()!=sim.model.vertices||data.GetIndexCount()!=sim.model.triangles*3)
        {
            sim.st.finite=-1;return;
        }
        const Frame& f=cmd.frame;
        if(sim.lastSeq>f.seq && sim.epoch==f.epoch)return;
        auto pos=data.GetPositions();
        if(sim.lastSeq!=f.seq || sim.epoch!=f.epoch)
        {
            auto start=gEnv->pTimer->GetAsyncTime();
            sim.input.resize(sim.model.vertices);
            for(unsigned i=0;i<sim.model.vertices;++i)sim.input[i]=pos[i];
            slot.metrics=Telemetry();
            auto integrate=[&](Simulation& p,int steps,bool& reset) {
                if(!f.gpu || !cmd.revision)return false;
                bool ok=slot.gpu.solve(p,f,data.GetIndices(),steps,reset,slot.metrics);
                slot.metrics.backend=float(slot.gpu.state);
                if(!ok){
                    // Reinitialize the CPU history if a running compute stream is lost.
                    if(slot.wasGpu || (p.solid.rest.empty() && p.model.kind==1))reset=true;
                    p.st.inverted=p.st.before=p.st.after=0.f;
                }
                slot.wasGpu=ok;
                return ok;
            };
            sim.advanceImpl(f,data.GetIndices(),integrate);
            if(sim.model.kind==2)slot.metrics.swept+=sim.cloth.sweptCount;

#if defined(CRY_STUDIO_SURFACE_TEST)
            // MeshCrossings uses the common 148 byte V5 pose prefix, never a raw application pointer.
            if(cmd.slot<3 && f.seq && sim.output.size()==sim.input.size()){
                char directory[512]={};
                DWORD len=GetEnvironmentVariableA("VS_BENCH_RECORD",directory,sizeof(directory));
                if(len>0 && len<sizeof(directory)){
                    char path[700]={};
                    sprintf_s(path,"%s/%03u-%d.bin",directory,f.seq,cmd.slot);
                    if(auto* fp=fopen(path,"wb")){
                        fwrite(&f,148,1,fp);
                        fwrite(sim.input.data(),12,sim.input.size(),fp);
                        fwrite(sim.output.data(),12,sim.output.size(),fp);
                        fwrite(data.GetIndices(),sizeof(*data.GetIndices()),sim.model.triangles*3,fp);
                        fclose(fp);
                    }
                }
            }
#endif
            sim.st.us=float((gEnv->pTimer->GetAsyncTime()-start).GetSeconds()*1.e6);
        }
        if(sim.output.size()!=sim.model.vertices)return;
        auto vel=data.GetVelocities();
        for(unsigned i=0;i<sim.model.vertices;++i)
        {
            pos[i]+=sim.output[i];
            if(data.GetPreviousPositions())vel[i]-=sim.output[i];
        }
    }
};
static_assert(sizeof(Deform)<256,"Vertex command length must fit one byte");
static void append(IVertexAnimation* owner,CVertexCommandBuffer& buffer)
{
    Registry& reg=registry();
    CryAutoLock<CryCriticalSection> mapLock(reg.lock);
    for(unsigned i=0;i<reg.slots.size();++i)
    {
        auto& slot=reg.slots[i];
        if(slot.owner!=owner)continue;
        if(auto cmd=buffer.AddCommand<Deform>()){cmd->target=&slot;cmd->slot=i;cmd->revision=slot.revision;cmd->frame=slot.frame;}
        return;
    }
}
}
