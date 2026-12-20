#pragma once

#include <CryAnimation/DeformedSurfaceCollision.h>
#include <CryAnimation/StrandSegmentCollision.h>

namespace StudioMesh
{
namespace Contacts = CryAnimation::SurfaceCollision;

struct ContactBatches
{
    template<class Fn> void operator()(size_t count,Fn&& fn) const
    {
        const int lanes=int(min(size_t(16),max(size_t(1),(count+2047)/2048)));
        parallelJobs(lanes,[&](int lane){fn(count*lane/lanes,count*(lane+1)/lanes);});
    }
};

struct StrandContactBatches
{
    template<class Fn> void operator()(size_t count,Fn&& fn) const
    {
        const int lanes=int(min(size_t(16),max(size_t(1),(count+127)/128)));
        parallelJobs(lanes,[&](int lane){fn(count*lane/lanes,count*(lane+1)/lanes);});
    }
};

inline void AddContactTelemetry(ContactTelemetry& result,const Contacts::RepairStats& repair)
{
    result.crossingsBefore+=repair.crossingsBefore;
    result.crossingsAfter+=repair.crossingsAfter;
    result.points+=repair.pointContacts;
    result.swept+=repair.sweptContacts;
    result.beforeMM=max(result.beforeMM,repair.depthBefore*1000.f);
    result.afterMM=max(result.afterMM,repair.depthAfter*1000.f);
    result.correctionMM=max(result.correctionMM,repair.maxCorrection*1000.f);
}

inline bool ConsecutiveSurfaceMotion(const Points& previous,const Points& current)
{
    if(previous.empty() || previous.size()!=current.size())return false;
    // Use the same discontinuity envelope as imported surface contact.
    // A common translation is left to continuous collision detection.
    const Vec3 translation=current[0]-previous[0];
    for(unsigned i=0;i<current.size();++i)
        if((current[i]-previous[i]-translation).GetLengthSquared()>.0225f)return false;
    return true;
}

// One character owns its own collider snapshots. The engine's ordered phases
// make these available from the same skinning frame, including when the body
// is a capture-only attachment. An unavailable source is reported and skipped.
class ActorContactSurfaces
{
    struct Source
    {
        Contacts::TriangleSurface surface;
        unsigned frame=0,seq=0,epoch=0;
        uint64 revision=1;
        bool ready=false;
#if defined(CRY_STUDIO_SURFACE_TEST)
        std::vector<vtx_idx> indices;
#endif
    };
    Source m_sources[3];
    CryCriticalSection m_lock;
public:
    void Invalidate(unsigned part)
    {
        if(part>=3)return;
        CryAutoLock<CryCriticalSection> lock(m_lock);
        m_sources[part]=Source();
    }

    void Publish(unsigned part,const SVertexPostSkinningMesh& mesh,const Frame& frame)
    {
        if(part>=3)return;
        CryAutoLock<CryCriticalSection> lock(m_lock);
        auto& source=m_sources[part];
        if(!source.surface.IsReady())
        {
            std::vector<Contacts::Face> faces;
            faces.reserve(mesh.indexCount/3);
            for(unsigned i=0;i<mesh.indexCount;i+=3)
                faces.push_back({mesh.indices[i],mesh.indices[i+1],mesh.indices[i+2]});
            if(!source.surface.SetTopology(mesh.vertexCount,faces)){source.ready=false;return;}
        }
        Points points(mesh.vertexCount);
        for(unsigned i=0;i<mesh.vertexCount;++i)points[i]=mesh.positions[i];
        const bool newPose=source.seq!=frame.seq || source.epoch!=frame.epoch;
        const bool consecutive=source.ready && source.epoch==frame.epoch &&
            frame.seq==source.seq+1 && frame.dt<=.16f && ConsecutiveSurfaceMotion(source.surface.Points(),points);
        if(!source.ready || source.surface.Points()!=points || newPose)++source.revision;
        source.ready=source.surface.Refit(points,consecutive,newPose && !consecutive);
        source.frame=mesh.skinningFrameId;
        source.seq=frame.seq;
        source.epoch=frame.epoch;
#if defined(CRY_STUDIO_SURFACE_TEST)
        source.indices.assign(mesh.indices,mesh.indices+mesh.indexCount);
#endif
    }

    uint64 Revision(unsigned mask,unsigned frameId,const Frame& frame)
    {
        CryAutoLock<CryCriticalSection> lock(m_lock);
        uint64 revision=1469598103934665603ull;
        for(unsigned i=0;i<3;++i)
        {
            if(!(mask&(1u<<i)))continue;
            auto& source=m_sources[i];
            const bool valid=source.ready && source.frame==frameId && source.seq==frame.seq && source.epoch==frame.epoch;
            revision=(revision^(valid?source.revision:0ull))*1099511628211ull;
        }
        return revision;
    }

    ContactTelemetry Solve(unsigned mask,unsigned frameId,const Frame& frame,Points& points,
        const std::vector<Contacts::Face>& faces,const std::vector<Contacts::Edge>& edges,
        const std::vector<float>& mass,const Points* previous,bool hair,bool auditOnly,
        const std::vector<uint32>* particleIds=nullptr)
    {
        CryAutoLock<CryCriticalSection> lock(m_lock);
        ContactTelemetry result;
        result.seq=frame.seq;result.expected=mask;
        const Points original=points;
        std::vector<Points> partialProjections;
        for(unsigned i=0;i<3;++i)
        {
            if(!(mask&(1u<<i)))continue;
            auto& source=m_sources[i];
            if(!source.ready || source.frame!=frameId || source.seq!=frame.seq || source.epoch!=frame.epoch)
                continue;
            Contacts::RepairSettings settings;
            settings.clearance=(hair?.0005f:.00022f)+.00055f*frame.separation;
            settings.searchRadius=particleIds?.014f:hair?.025f:.019f;
            settings.maxCorrection=particleIds?.012f:hair?.026f:.018f;
            settings.outward=i==0; // The garment layers are open surfaces.
            settings.passes=frame.preview || particleIds?1:hair?3:2;
            if(auditOnly){settings.passes=0;settings.maxCorrection=0.f;}
            const bool usePrevious=previous && source.surface.HasHistory();
            const auto stats=Contacts::Repair::Apply(source.surface,points,faces,edges,mass,settings,
                usePrevious?previous:nullptr,ContactBatches(),particleIds);
            AddContactTelemetry(result,stats);
            result.resolved|=1u<<i;
            if(!auditOnly && (mask&(mask-1)))partialProjections.push_back(points);
        }
        if(result.resolved&(result.resolved-1))
        {
            // A later layer may produce a new contact against an earlier
            // one. Measure the actual final configuration against all of them.
            auto crossings=[&](const Points& candidate)
            {
                unsigned count=0;
                for(unsigned i=0;i<3;++i)
                    if(result.resolved&(1u<<i))count+=Contacts::Repair::CountCrossings(m_sources[i].surface,
                        candidate,faces,edges,false,ContactBatches());
                return count;
            };
            auto clamp=[&](Points& candidate)
            {
                for(unsigned v=0;v<candidate.size();++v)
                {
                    Vec3 delta=candidate[v]-original[v];
                    delta.ClampLength(hair?.035f:.026f);
                    candidate[v]=original[v]+delta;
                }
            };
            clamp(points);
            result.crossingsBefore=crossings(original);
            result.crossingsAfter=crossings(points);
            bool remeasure=false;
            if(result.crossingsAfter>result.crossingsBefore && !partialProjections.empty())
            {
                // The final outer layer can invalidate a successful earlier
                // contact projection. Check the intermediate positions and
                // bounded partial steps against every actual collider before
                // falling back to the original penetrated geometry.
                Points best=original;
                unsigned bestCount=result.crossingsBefore;
                for(auto& projected:partialProjections)
                {
                    clamp(projected);
                    for(float scale:{1.f,.5f,.25f})
                    {
                        Points candidate=original;
                        for(unsigned v=0;v<candidate.size();++v)candidate[v]+=(projected[v]-original[v])*scale;
                        const unsigned count=crossings(candidate);
                        if(count<bestCount){bestCount=count;best=std::move(candidate);}
                    }
                }
                points=std::move(best);result.crossingsAfter=bestCount;
                remeasure=true;
            }
            if(remeasure)
            {
                // Report the final point penetration against all layers,
                // instead of the rejected projection's sequential readings.
                result.afterMM=0.f;
                std::vector<float> depth(points.size(),0.f);
                ContactBatches()(points.size(),[&](size_t begin,size_t end)
                {
                    for(size_t v=begin;v<end;++v)
                    {
                        if(mass[v]<=0.f)continue;
                        for(unsigned i=0;i<3;++i)
                        {
                            if(!(result.resolved&(1u<<i)))continue;
                            Contacts::Contact hit;
                            const float radius=particleIds?.014f:hair?.025f:.019f;
                            if(!m_sources[i].surface.Closest(points[v],radius,hit))continue;
                            const bool inside=i==0 && (points[v]-hit.point).Dot(hit.normal)<0.f;
                            const float gap=(hair?.0005f:.00022f)+.00055f*frame.separation;
                            depth[v]=max(depth[v],1000.f*(gap+(inside?hit.distance:-hit.distance)));
                        }
                    }
                });
                if(!depth.empty())result.afterMM=*std::max_element(depth.begin(),depth.end());
            }
            result.correctionMM=0.f;
            for(unsigned v=0;v<points.size();++v)
                result.correctionMM=max(result.correctionMM,1000.f*(points[v]-original[v]).GetLength());
        }
        return result;
    }

#if defined(CRY_STUDIO_SURFACE_TEST)
    void RecordFrame(const char* directory,const SVertexPostSkinningMesh& hair,const Frame& frame)
    {
        CryAutoLock<CryCriticalSection> lock(m_lock);
        auto write=[&](unsigned part,const Points& points,const vtx_idx* indices,unsigned count)
        {
            char path[700]={};
            sprintf_s(path,"%s/%03u-%u.bin",directory,frame.seq,part);
            Points zero(points.size(),Vec3(ZERO));
            if(FILE* fp=fopen(path,"wb"))
            {
                fwrite(&frame,148,1,fp);
                fwrite(points.data(),sizeof(Vec3),points.size(),fp);
                fwrite(zero.data(),sizeof(Vec3),zero.size(),fp);
                fwrite(indices,sizeof(vtx_idx),count,fp);
                fclose(fp);
            }
        };
        for(unsigned part=0;part<3;++part)
        {
            auto& source=m_sources[part];
            if(source.ready && source.frame==hair.skinningFrameId && source.seq==frame.seq && source.epoch==frame.epoch)
                write(part,source.surface.Points(),source.indices.data(),unsigned(source.indices.size()));
        }
        Points points(hair.vertexCount);
        for(unsigned i=0;i<hair.vertexCount;++i)points[i]=hair.positions[i];
        write(3,points,hair.indices,hair.indexCount);
    }
#endif
};

// Compact movable topology used by the native cloth and hair solvers.
// UV duplicates share the same particle and the same final correction.
struct PartContactProjection
{
    std::vector<Contacts::Face> faces;
    std::vector<Contacts::Face> ribbonFaces;
    std::vector<Contacts::Edge> edges;
    std::vector<Contacts::StrandSegment> strands;
    std::vector<unsigned> representative;
    std::vector<float> mass;
    std::vector<float> ribbonMass;
    std::vector<uint32> ribbonParticles;
    Points points,previous,original,lastRibbon,previousRibbon;
    unsigned seq=0,epoch=0;

    template<class Index> void Prepare(const Model& model,const Index* indices)
    {
        if(!representative.empty())return;
        const bool hair=model.kind==3;
        const unsigned count=hair?model.nodes*11:model.nodes;
        representative.resize(hair?count*2:count);
        for(unsigned i=0;i<model.vertices;++i)representative[model.remap[i]]=i;
        mass.assign(count,1.f);
        points.resize(count);
        if(hair)
        {
            for(unsigned i=0;i<count;++i)
            {
                if(i%11==0)mass[i]=0.f;
                else if(i%11==1)mass[i]=.55f;
                else
                {
                    // Leave the pinned scalp link intact.
                    edges.push_back({i-1,i});
                    strands.push_back({{i-1,i},i/11});
                }
            }
            ribbonMass.resize(model.vertices);
            ribbonParticles.resize(model.vertices);
            for(unsigned i=0;i<model.vertices;++i)
            {
                ribbonParticles[i]=model.remap[i]/2;
                ribbonMass[i]=mass[ribbonParticles[i]];
            }
            for(unsigned i=0;i<model.triangles;++i)
            {
                Contacts::Face face={indices[i*3],indices[i*3+1],indices[i*3+2]};
                if(ribbonParticles[face[0]]%11 && ribbonParticles[face[1]]%11 && ribbonParticles[face[2]]%11)
                    ribbonFaces.push_back(face);
            }
        }
        else
        {
            for(unsigned i=0;i<count;++i)mass[i]=model.fabric[i]?1.f:0.f;
            for(unsigned i=0;i<model.triangles;++i)
            {
                Contacts::Face face={model.remap[indices[i*3]],model.remap[indices[i*3+1]],model.remap[indices[i*3+2]]};
                if(face[0]!=face[1] && face[0]!=face[2] && face[1]!=face[2] &&
                    mass[face[0]] && mass[face[1]] && mass[face[2]])
                    faces.push_back(face);
            }
        }
    }

    void Input(const Model& model,const Points& input,const Points& offset,const Frame& frame)
    {
        if(seq!=frame.seq || epoch!=frame.epoch)
        {
            if(seq && epoch==frame.epoch && frame.seq==seq+1 && frame.dt<=.16f)
            {
                previous=points;previousRibbon=lastRibbon;
            }
            else{previous.clear();previousRibbon.clear();}
            seq=frame.seq;epoch=frame.epoch;
        }
        for(unsigned i=0;i<points.size();++i)
        {
            if(model.kind==3)
            {
                unsigned a=representative[i*2],b=representative[i*2+1];
                points[i]=(input[a]+offset[a]+input[b]+offset[b])*.5f;
            }
            else
            {
                unsigned a=representative[i];
                points[i]=input[a]+offset[a];
            }
        }
        if(!previous.empty() && !ConsecutiveSurfaceMotion(previous,points))
        {previous.clear();previousRibbon.clear();}
        original=points;
    }

    Points Ribbon(const Points& input,const Points& offset) const
    {
        Points ribbon(input.size());
        for(unsigned i=0;i<ribbon.size();++i)
        {
            const unsigned particle=ribbonParticles[i];
            ribbon[i]=input[i]+offset[i]+points[particle]-original[particle];
        }
        return ribbon;
    }

    ContactTelemetry Solve(ActorContactSurfaces& group,const Frame& frame,unsigned frameId,
        const Points& input,const Points& offset,bool hair,bool auditOnly)
    {
        if(!hair || frame.preview)
            return group.Solve(frame.sources,frameId,frame,points,faces,edges,mass,
                &previous,hair,auditOnly);
        // Fixed-quality hair uses the actual render ribbons. Each pair of
        // ribbon sides retains its shared centreline translation.
        Points ribbon=Ribbon(input,offset);
        const Points initial=ribbon;
        const auto report=group.Solve(frame.sources,frameId,frame,ribbon,ribbonFaces,{},ribbonMass,
            &previousRibbon,true,auditOnly,&ribbonParticles);
        if(!auditOnly)
            for(unsigned i=0;i<points.size();++i)
            {
                unsigned vertex=representative[i*2];
                points[i]+=ribbon[vertex]-initial[vertex];
            }
        return report;
    }

    void Output(Simulation& sim,bool feedback)
    {
        const Model& model=sim.model;
        if(model.kind==2)
            for(auto pair:model.followers)
                points[pair[0]]+=points[pair[1]]-original[pair[1]];
        for(unsigned i=0;i<model.vertices;++i)
        {
            unsigned k=model.kind==3?model.remap[i]/2:model.remap[i];
            sim.output[i]+=points[k]-original[k];
        }
        if(!feedback)return;
        // Correct the CPU predictor's persistent position so that it does not
        // immediately drive the same particle through the collider next frame.
        // The GPU cloth adapter also warm-starts from this CPU cloth state.
        auto& state=model.kind==2?sim.cloth.x:sim.hair.x;
        auto& velocity=model.kind==2?sim.cloth.velocity:sim.hair.v;
        if(state.size()!=points.size() || velocity.size()!=points.size())return;
        for(unsigned i=0;i<points.size();++i)
        {
            const Vec3 correction=points[i]-original[i];
            if(correction.GetLengthSquared()<=1.e-14f)continue;
            state[i]+=correction;
            const Vec3 normal=correction.GetNormalizedSafe(Vec3(ZERO));
            const float incoming=velocity[i].Dot(normal);
            if(incoming<0.f)velocity[i]-=normal*incoming;
        }
    }
};
}
