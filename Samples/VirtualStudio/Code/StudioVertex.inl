// Included only in the opted-in CryAnimation build. Slots live in the same module as
// vertex commands, so a delayed worker never calls back into unloaded project code.
#include "MeshDynamics.h"
namespace StudioMesh
{
struct Slot
{
    CryCriticalSection lock;
    IVertexAnimation* owner=nullptr;
    unsigned revision=0;
    Frame frame;
    Simulation sim;
};
struct Registry
{
    CryCriticalSection lock;
    Slot slots[16];
};
static Registry& registry(){static Registry instance;return instance;}

extern "C" __declspec(dllexport) int StudioSurfaceV5(unsigned api,unsigned index,IVertexAnimation* owner,
                 const Frame* frame,const void* blob,unsigned length,Stats* output)
{
    if(api!=Version||index>=16)return 0;
    auto& reg=registry();
    CryAutoLock<CryCriticalSection> mapLock(reg.lock);
    Slot& slot=reg.slots[index];
    if(!owner || blob)
    {
        CryAutoLock<CryCriticalSection> lock(slot.lock);
        slot.owner=nullptr;++slot.revision;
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
    }
    return 1;
}

struct Deform : VertexCommand
{
    unsigned slot=0,revision=0;
    Frame frame;
    Deform():VertexCommand(&apply){}
    static void apply(VertexCommand& raw,CVertexData& data)
    {
        auto& cmd=static_cast<Deform&>(raw);
        auto& slot=registry().slots[cmd.slot];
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
            sim.advance(f,data.GetIndices());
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
    for(unsigned i=0;i<16;++i)
    {
        auto& slot=reg.slots[i];
        if(slot.owner!=owner)continue;
        if(auto cmd=buffer.AddCommand<Deform>()){cmd->slot=i;cmd->revision=slot.revision;cmd->frame=slot.frame;}
        return;
    }
}
}
