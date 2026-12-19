#pragma once

#include <CryAnimation/IVertexPostSkinning.h>
#include <CryThreading/CryThread.h>
#include "MeshDynamics.h"
#include "StudioComputeAdapter.inl"

namespace StudioMesh
{
// The physics solver belongs to the application. CryAnimation owns the
// connection and copied per-frame input, and drains callbacks on disconnect.
class SurfaceModifier final : public IVertexPostSkinningModifier
{
public:
    explicit SurfaceModifier(unsigned slot) : m_slot(slot) {}

    ~SurfaceModifier() override
    {
        if(m_binding) m_binding->Disconnect();
        m_gpu.clear();
    }

    bool Initialize(IAttachmentSkin& attachment,const void* blob,unsigned length)
    {
        const auto module=GetModuleHandleW(L"CryAnimation.dll");
        const auto version=module?reinterpret_cast<VertexPostSkinningVersionQuery>(GetProcAddress(module,"CryGetVertexPostSkinningVersion")):nullptr;
        if(!version || version()!=IVertexPostSkinningBinding::InterfaceVersion) return false;
        if(!m_sim.model.load(blob,length)) return false;
        m_binding=attachment.BindPostSkinningModifier(*this);
        return bool(m_binding);
    }

    bool IsConnected() const { return m_binding && m_binding->IsConnected(); }

    bool Submit(const Frame& frame,Stats& output,Telemetry& metrics)
    {
        if(!m_binding || !m_binding->SetFrameData(&frame,sizeof(frame))) return false;
        CryAutoLock<CryCriticalSection> guard(m_lock);
        output=m_sim.st;
        metrics=m_metrics;
        return true;
    }

    bool Modify(SVertexPostSkinningMesh mesh,const void* frameData,uint32 frameSize) noexcept override
    {
        CryAutoLock<CryCriticalSection> guard(m_lock);
        if(frameSize!=sizeof(Frame) || mesh.vertexCount!=m_sim.model.vertices || mesh.indexCount!=m_sim.model.triangles*3)
        {
            m_sim.st.finite=-1;
            return false;
        }

        Frame frame;
        memcpy(&frame,frameData,sizeof(frame));
        if(m_sim.lastSeq>frame.seq && m_sim.epoch==frame.epoch) return false;
        try
        {
            if(m_sim.lastSeq!=frame.seq || m_sim.epoch!=frame.epoch)
            {
                const auto start=gEnv->pTimer->GetAsyncTime();
                m_sim.input.resize(m_sim.model.vertices);
                for(unsigned i=0;i<m_sim.model.vertices;++i) m_sim.input[i]=mesh.positions[i];
                m_metrics=Telemetry();
                auto integrate=[&](Simulation& simulation,int steps,bool& reset)
                {
                    if(!frame.gpu) return false;
                    bool ok=m_gpu.solve(simulation,frame,mesh.indices,steps,reset,m_metrics);
                    m_metrics.backend=float(m_gpu.state);
                    if(!ok)
                    {
                        if(m_wasGpu || (simulation.solid.rest.empty() && simulation.model.kind==1)) reset=true;
                        simulation.st.inverted=simulation.st.before=simulation.st.after=0.f;
                    }
                    m_wasGpu=ok;
                    return ok;
                };
                m_sim.advanceImpl(frame,mesh.indices,integrate);
                if(m_sim.model.kind==2) m_metrics.swept+=m_sim.cloth.sweptCount;

#if defined(CRY_STUDIO_SURFACE_TEST)
                // Preserve the existing geometric audit format.
                if(m_slot<3 && frame.seq && m_sim.output.size()==m_sim.input.size())
                {
                    char directory[512]={};
                    DWORD len=GetEnvironmentVariableA("VS_BENCH_RECORD",directory,sizeof(directory));
                    if(len>0 && len<sizeof(directory))
                    {
                        char path[700]={};
                        sprintf_s(path,"%s/%03u-%d.bin",directory,frame.seq,m_slot);
                        if(auto* fp=fopen(path,"wb"))
                        {
                            fwrite(&frame,148,1,fp);
                            fwrite(m_sim.input.data(),12,m_sim.input.size(),fp);
                            fwrite(m_sim.output.data(),12,m_sim.output.size(),fp);
                            fwrite(mesh.indices,sizeof(*mesh.indices),m_sim.model.triangles*3,fp);
                            fclose(fp);
                        }
                    }
                }
#endif
                m_sim.st.us=float((gEnv->pTimer->GetAsyncTime()-start).GetSeconds()*1.e6);
            }
            if(m_sim.output.size()!=m_sim.model.vertices) return false;
            for(unsigned i=0;i<m_sim.model.vertices;++i) mesh.positions[i]+=m_sim.output[i];
            return true;
        }
        catch(...)
        {
            // The engine keeps the skinned positions when this modifier fails.
            m_sim.st.finite=-1;
            m_sim.lastSeq=0;
            return false;
        }
    }

private:
    static_assert(sizeof(Frame)<=IVertexPostSkinningBinding::MaxFrameBytes,"Surface frame packet");
    static_assert(std::is_trivially_copyable<Frame>::value,"Surface frame must be copied by value");
    const unsigned m_slot;
    CryCriticalSection m_lock;
    VertexPostSkinningBindingPtr m_binding;
    Simulation m_sim;
    GpuAdapter m_gpu;
    Telemetry m_metrics;
    bool m_wasGpu=false;
};
}
