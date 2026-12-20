#pragma once

#include <CryAnimation/IVertexPostSkinning.h>
#include <CryThreading/CryThread.h>
#include "MeshDynamics.h"
#include "StudioComputeAdapter.inl"
#include "StudioContactSurfaces.inl"

namespace StudioMesh
{
// The physics solver belongs to the application. CryAnimation owns the
// connection and copied per-frame input, and drains callbacks on disconnect.
class SurfaceModifier final : public IVertexPostSkinningModifier
{
public:
    SurfaceModifier(unsigned slot,std::shared_ptr<ActorContactSurfaces> group)
        : m_slot(slot),m_group(std::move(group)) {}

    ~SurfaceModifier() override
    {
        if(m_binding) m_binding->Disconnect();
        if(m_group)m_group->Invalidate(m_slot%4);
        m_gpu.clear();
    }

    bool Initialize(IAttachmentSkin& attachment,const void* blob,unsigned length)
    {
        const auto module=GetModuleHandleW(L"CryAnimation.dll");
        const auto version=module?reinterpret_cast<VertexPostSkinningVersionQuery>(GetProcAddress(module,"CryGetVertexPostSkinningVersion")):nullptr;
        if(!version || version()!=IVertexPostSkinningBinding::InterfaceVersion) return false;
        if(!m_sim.model.load(blob,length)) return false;
        static constexpr unsigned phases[]={1,3,2,4}; // body, pants, outer top, hair
        m_binding=m_group?attachment.BindOrderedPostSkinningModifier(*this,phases[m_slot%4])
                         :attachment.BindPostSkinningModifier(*this);
        return bool(m_binding);
    }

    bool IsConnected() const { return m_binding && m_binding->IsConnected(); }

    bool Submit(const Frame& frame,Stats& output,Telemetry& metrics,ContactTelemetry& contacts,unsigned& consumedPoseRequest)
    {
        if(!m_binding || !m_binding->SetFrameData(&frame,sizeof(frame))) return false;
        CryAutoLock<CryCriticalSection> guard(m_lock);
        output=m_sim.st;
        metrics=m_metrics;
        contacts=m_contacts;
        consumedPoseRequest=m_consumedPoseRequest;
        return true;
    }

    bool Modify(SVertexPostSkinningMesh mesh,const void* frameData,uint32 frameSize) noexcept override
    {
        CryAutoLock<CryCriticalSection> guard(m_lock);
        m_consumedPoseRequest=0;
        if(frameSize!=sizeof(Frame) || mesh.vertexCount!=m_sim.model.vertices || mesh.indexCount!=m_sim.model.triangles*3)
        {
            m_sim.st.finite=-1;
            return false;
        }

        Frame frame;
        memcpy(&frame,frameData,sizeof(frame));
        if(m_lastFrameSeq>frame.seq && m_lastFrameEpoch==frame.epoch) return false;
        bool written=false;
        try
        {
            const bool newSample=m_lastFrameSeq!=frame.seq || m_lastFrameEpoch!=frame.epoch ||
                m_simulate!=bool(frame.simulate) || m_sourceMask!=frame.sources;
            if(newSample)
            {
                const auto start=gEnv->pTimer->GetAsyncTime();
                m_sim.input.resize(m_sim.model.vertices);
                for(unsigned i=0;i<m_sim.model.vertices;++i) m_sim.input[i]=mesh.positions[i];
                m_metrics=Telemetry();
                if(m_simulate!=bool(frame.simulate))
                {
                    m_sim.lastSeq=0;
                    m_gpu.clear();
                }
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
                if(frame.simulate)
                {
                    if(m_preContactOutput.size()==m_sim.output.size())m_sim.output=m_preContactOutput;
                    m_sim.advanceImpl(frame,mesh.indices,integrate);
                    if(m_sim.model.kind==2) m_metrics.swept+=m_sim.cloth.sweptCount;
                }
                else
                {
                    m_sim.st=Stats();
                    m_sim.output.assign(m_sim.model.vertices,Vec3(ZERO));
                }
                m_lastFrameSeq=frame.seq;m_lastFrameEpoch=frame.epoch;
                m_simulate=bool(frame.simulate);m_sourceMask=frame.sources;
                m_preContactOutput=m_sim.output;
                m_contacts={};m_contacts.seq=frame.seq;m_contacts.expected=frame.sources;
                m_feedbackApplied=false;
                m_sim.st.us=frame.simulate?float((gEnv->pTimer->GetAsyncTime()-start).GetSeconds()*1.e6):0.f;
            }
            const bool wantsContacts=m_group && frame.sources && frame.simulate;
            uint64 revision=wantsContacts?m_group->Revision(frame.sources,mesh.skinningFrameId,frame):0;
            bool changedPose=wantsContacts && m_contactInput.size()!=mesh.vertexCount;
            if(wantsContacts && !changedPose)
                for(unsigned i=0;i<mesh.vertexCount;++i)
                    if((m_contactInput[i]-mesh.positions[i]).GetLengthSquared()>1.e-12f){changedPose=true;break;}
            const bool solveContacts=wantsContacts && (newSample || changedPose || revision!=m_contactRevision);
            if(solveContacts)
            {
                const auto start=gEnv->pTimer->GetAsyncTime();
                m_sim.output=m_preContactOutput;
                if(m_sim.output.size()!=m_sim.model.vertices)return false;
                m_contactInput.resize(mesh.vertexCount);
                for(unsigned i=0;i<mesh.vertexCount;++i)m_contactInput[i]=mesh.positions[i];
                m_contactRevision=revision;
                m_projection.Prepare(m_sim.model,mesh.indices);
                m_projection.Input(m_sim.model,m_contactInput,m_sim.output,frame);
                Contacts::StrandContactStats strandContacts;
                const bool strandSelf=m_sim.model.kind==3 && (frame.collision&3)==3 && !frame.preview;
                const float strandRadius=.00066f;
                Points separated;
                if(strandSelf)
                {
                    strandContacts=Contacts::StrandContactRepair::Apply(m_projection.points,m_projection.strands,
                        m_projection.mass,strandRadius,frame.auditOnly?0.f:.0014f,StrandContactBatches());
                    separated=m_projection.points;
                }
                m_contacts=m_projection.Solve(*m_group,frame,mesh.skinningFrameId,
                    m_contactInput,m_preContactOutput,m_sim.model.kind==3,frame.auditOnly!=0);
                if(strandSelf)
                {
                    m_contacts.selfBefore=strandContacts.before;
                    auto countStrandContacts=[&]()
                    {
                        unsigned count=0;
                        Contacts::StrandContactRepair::Visit(m_projection.points,m_projection.strands,strandRadius,
                            [&](const Contacts::Edge&,const Contacts::Edge&,const Contacts::SegmentContact&){++count;},StrandContactBatches());
                        return count;
                    };
                    m_contacts.selfAfter=m_contacts.correctionMM>0.f?countStrandContacts():strandContacts.after;
                    if(m_contacts.selfAfter>m_contacts.selfBefore)
                    {
                        // A body/cloth projection can compress adjacent strands.
                        // Recheck scaled and jointly repaired candidates against
                        // both the actual ribbons and the centreline contacts.
                        const Points projected=m_projection.points;
                        Points best=separated;
                        unsigned bestSelf=strandContacts.after,bestCross=m_contacts.crossingsBefore;
                        float bestDepth=m_contacts.beforeMM;
                        auto consider=[&](unsigned after)
                        {
                            if(after>m_contacts.selfBefore)return;
                            const auto check=m_projection.Solve(*m_group,frame,mesh.skinningFrameId,
                                m_contactInput,m_preContactOutput,true,true);
                            const unsigned cross=check.crossingsBefore;
                            if(cross>bestCross || (cross==bestCross && after>=bestSelf))return;
                            best=m_projection.points;bestSelf=after;bestCross=cross;bestDepth=check.beforeMM;
                        };
                        for(float scale:{.5f,.25f})
                        {
                            for(size_t i=0;i<projected.size();++i)
                                m_projection.points[i]=separated[i]+(projected[i]-separated[i])*scale;
                            consider(countStrandContacts());
                        }
                        m_projection.points=projected;
                        Contacts::StrandContactRepair::Apply(m_projection.points,m_projection.strands,
                            m_projection.mass,strandRadius,.0014f,StrandContactBatches());
                        for(size_t i=0;i<projected.size();++i)
                        {
                            Vec3 delta=m_projection.points[i]-separated[i];
                            delta.ClampLength(.035f);
                            m_projection.points[i]=separated[i]+delta;
                        }
                        consider(countStrandContacts());
                        m_projection.points=std::move(best);
                        m_contacts.selfAfter=bestSelf;m_contacts.crossingsAfter=bestCross;m_contacts.afterMM=bestDepth;
                        m_contacts.correctionMM=0.f;
                        for(size_t i=0;i<projected.size();++i)
                            m_contacts.correctionMM=max(m_contacts.correctionMM,1000.f*(m_projection.points[i]-separated[i]).GetLength());
                    }
                }
                if(m_sim.model.kind==3 && !frame.preview)
                    m_projection.lastRibbon=m_projection.Ribbon(m_contactInput,m_preContactOutput);
                const bool feedback=!frame.auditOnly && !m_feedbackApplied && m_contacts.resolved==frame.sources;
                m_projection.Output(m_sim,feedback);
                m_feedbackApplied|=feedback;
                m_sim.st.us+=float((gEnv->pTimer->GetAsyncTime()-start).GetSeconds()*1.e6);
            }

#if defined(CRY_STUDIO_SURFACE_TEST)
                // Legacy fabric captures remain compatible with the replay
                // tool. The new cross-layer audit records all sources together.
                const bool matchedCapture=GetEnvironmentVariableA("VS_CONTACT_FRAME_RECORD",nullptr,0)>0;
                if(!matchedCapture && (newSample || solveContacts) && m_slot<4 && frame.seq && m_sim.output.size()==m_sim.input.size())
                {
                    char directory[512]={};
                    DWORD len=GetEnvironmentVariableA("VS_BENCH_RECORD",directory,sizeof(directory));
                    if(len>0 && len<sizeof(directory))
                    {
                        char path[700]={};
                        sprintf_s(path,"%s/%03u-%d.bin",directory,frame.seq,m_slot);
                        Points captured(mesh.vertexCount);
                        for(unsigned i=0;i<mesh.vertexCount;++i)captured[i]=mesh.positions[i];
                        if(auto* fp=fopen(path,"wb"))
                        {
                            fwrite(&frame,148,1,fp);
                            fwrite(captured.data(),12,captured.size(),fp);
                            fwrite(m_sim.output.data(),12,m_sim.output.size(),fp);
                            fwrite(mesh.indices,sizeof(*mesh.indices),m_sim.model.triangles*3,fp);
                            fclose(fp);
                        }
                    }
                }
#endif
            if(m_sim.output.size()!=m_sim.model.vertices) return false;
            for(unsigned i=0;i<m_sim.model.vertices;++i) mesh.positions[i]+=m_sim.output[i];
            written=true;
            if(m_group)m_group->Publish(m_slot%4,mesh,frame);
#if defined(CRY_STUDIO_SURFACE_TEST)
            if(matchedCapture && m_slot==3 && m_group && frame.seq && (newSample || solveContacts))
            {
                char directory[512]={};
                const DWORD len=GetEnvironmentVariableA("VS_BENCH_RECORD",directory,sizeof(directory));
                if(len>0 && len<sizeof(directory))m_group->RecordFrame(directory,mesh,frame);
            }
#endif
            m_consumedPoseRequest=frame.poseRequest;
            return true;
        }
        catch(...)
        {
            // The engine keeps the skinned positions when this modifier fails.
            m_sim.st.finite=-1;
            m_sim.lastSeq=0;
            m_lastFrameSeq=0;
            if(m_group)m_group->Invalidate(m_slot%4);
            return written;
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
    ContactTelemetry m_contacts;
    std::shared_ptr<ActorContactSurfaces> m_group;
    PartContactProjection m_projection;
    Points m_preContactOutput,m_contactInput;
    uint64 m_contactRevision=0;
    unsigned m_lastFrameSeq=0,m_lastFrameEpoch=0,m_sourceMask=0,m_consumedPoseRequest=0;
    bool m_simulate=true,m_feedbackApplied=false;
    bool m_wasGpu=false;
};
}
