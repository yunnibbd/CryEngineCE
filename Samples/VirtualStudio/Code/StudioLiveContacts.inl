#pragma once

#include <CryAnimation/TriangleSelfCollision.h>
#include <map>

namespace StudioMesh
{
// Import formats identify layers at the material/part boundary. The derived
// sidecar never changes the source topology, UVs or authored material roles.
class ImportedSurfaceContacts
{
    struct Chunk
    {
        unsigned slot;
        std::vector<Contacts::Face> faces;
    };
    struct Layer
    {
        struct DisplacementGrid
        {
            using Cell=std::array<int32,3>;
            struct Stencil
            {
                std::array<uint32,8> node;
                std::array<float,8> weight;
            };
            std::vector<Stencil> stencils;
            std::map<Cell,uint32> indices;
            float spacing=0.f;
            unsigned nodes=0;

            void Prepare(const Points& bind,const std::vector<uint32>& weld,float size)
            {
                indices.clear();spacing=size;
                stencils.resize(bind.size());
                nodes=0;
                for(unsigned i=0;i<bind.size();++i)
                {
                    const Vec3 p=bind[weld[i]]/spacing;
                    const int32 x=int32(floorf(p.x)),y=int32(floorf(p.y)),z=int32(floorf(p.z));
                    const Vec3 offset=p-Vec3(float(x),float(y),float(z));
                    for(unsigned corner=0;corner<8;++corner)
                    {
                        const int32 a=corner&1,b=(corner>>1)&1,c=(corner>>2)&1;
                        const auto entry=indices.emplace(std::array<int32,3>{x+a,y+b,z+c},nodes);
                        if(entry.second)++nodes;
                        stencils[i].node[corner]=entry.first->second;
                        stencils[i].weight[corner]=(a?offset.x:1.f-offset.x)*
                            (b?offset.y:1.f-offset.y)*(c?offset.z:1.f-offset.z);
                    }
                }
            }

            // Splat desired contact displacements into rest-space control
            // nodes and interpolate a continuous field over the whole panel.
            // Only active penetrating samples drive a clearance projection;
            // an authored fitting field also retains its zero samples.
            Points Collect(const Points& points,const Points& source,const std::vector<unsigned>& vertices,
                           const std::vector<uint32>& weld,const std::vector<float>& mass,bool activeOnly) const
            {
                Points offsets(nodes,Vec3(ZERO));
                std::vector<float> weights(nodes,0.f);
                for(unsigned i=0;i<vertices.size();++i)
                {
                    const unsigned v=vertices[i];
                    if(weld[i]!=i)continue;
                    const bool movable=mass.empty() || mass[v]>0.f;
                    const Vec3 delta=movable?points[v]-source[v]:Vec3(ZERO);
                    // Shared body vertices are zero-displacement samples, so
                    // the field tapers smoothly at a sewn/pinned boundary.
                    if(activeOnly && movable && delta.GetLengthSquared()<1.e-12f)continue;
                    const auto& sample=stencils[i];
                    for(unsigned k=0;k<8;++k)
                    {
                        offsets[sample.node[k]]+=delta*sample.weight[k];
                        weights[sample.node[k]]+=sample.weight[k];
                    }
                }
                for(unsigned i=0;i<nodes;++i)if(weights[i]>1.e-8f)offsets[i]/=weights[i];
                return offsets;
            }

            void Apply(Points& points,const Points& source,const std::vector<unsigned>& vertices,
                       const std::vector<uint32>& weld,const std::vector<float>& mass,bool activeOnly) const
            {
                const Points offsets=Collect(points,source,vertices,weld,mass,activeOnly);
                for(unsigned i=0;i<vertices.size();++i)
                {
                    const unsigned v=vertices[i];
                    Vec3 delta=ZERO;
                    if(mass[v]>0.f)
                    {
                        const auto& sample=stencils[i];
                        for(unsigned k=0;k<8;++k)delta+=offsets[sample.node[k]]*sample.weight[k];
                    }
                    points[v]=source[v]+delta;
                }
            }

            Vec3 Sample(const Vec3& bind,const Points& offsets) const
            {
                if(offsets.empty())return ZERO;
                const Vec3 p=bind/spacing;
                const int32 x=int32(floorf(p.x)),y=int32(floorf(p.y)),z=int32(floorf(p.z));
                const Vec3 fraction=p-Vec3(float(x),float(y),float(z));
                Vec3 result=ZERO;
                for(unsigned k=0;k<8;++k)
                {
                    const int32 a=k&1,b=(k>>1)&1,c=(k>>2)&1;
                    const auto it=indices.find({x+a,y+b,z+c});
                    if(it==indices.end())continue;
                    const float weight=(a?fraction.x:1.f-fraction.x)*
                        (b?fraction.y:1.f-fraction.y)*(c?fraction.z:1.f-fraction.z);
                    result+=offsets[it->second]*weight;
                }
                return result;
            }
        };
        std::vector<Chunk> chunks;
        std::vector<Contacts::Face> faces;
        Contacts::TriangleSurface surface;
        std::vector<unsigned> vertices;
        std::vector<uint32> weld;
        std::vector<uint32> projectionWeld;
        std::array<DisplacementGrid,2> fitGrid;
        Points propagatedFit;
        std::vector<Contacts::Face> selfFaces;
        std::vector<Contacts::Edge> fabricEdges;
        Contacts::TriangleSelfCollision self;
        unsigned role=0;

        Points Compact(const Points& positions) const
        {
            Points result(vertices.size());
            for(unsigned i=0;i<vertices.size();++i)result[i]=positions[vertices[i]];
            return result;
        }

        template<class Vertex> void PrepareSelf(const std::vector<Vertex>& rest)
        {
            weld.resize(vertices.size());selfFaces.clear();
            // Keep exact source indices and also identify split UV/hard-edge
            // vertices from the bind mesh. Opposite shell sides stay distinct.
            std::map<std::array<int32,3>,std::vector<uint32>> locations;
            std::vector<uint32> local(rest.size(),~0u);
            Points bind(vertices.size());
            for(unsigned i=0;i<vertices.size();++i)
            {
                const auto& v=rest[vertices[i]];
                bind[i]=v.p;local[vertices[i]]=i;weld[i]=i;
                const std::array<int32,3> cell={int32(lroundf(v.p.x*1.e5f)),int32(lroundf(v.p.y*1.e5f)),int32(lroundf(v.p.z*1.e5f))};
                auto& entries=locations[cell];
                for(uint32 other:entries)
                {
                    if((bind[other]-v.p).GetLengthSquared()<1.e-10f && rest[vertices[other]].n.Dot(v.n)>.1f)
                    {weld[i]=weld[other];break;}
                }
                entries.push_back(i);
            }
            for(const auto& f:faces)selfFaces.push_back({local[f[0]],local[f[1]],local[f[2]]});
            self.SetTopology(bind,selfFaces,weld);
            fabricEdges.clear();
            for(const auto& f:selfFaces)
                for(unsigned i=0;i<3;++i)
                {
                    const unsigned a=weld[f[i]],b=weld[f[(i+1)%3]];
                    if(a!=b)fabricEdges.push_back({std::min(a,b),std::max(a,b)});
                }
            std::sort(fabricEdges.begin(),fabricEdges.end());
            fabricEdges.erase(std::unique(fabricEdges.begin(),fabricEdges.end()),fabricEdges.end());

            projectionWeld=weld;
            if(role==1)return;
            std::vector<float> lengths;
            lengths.reserve(fabricEdges.size());
            for(const auto& edge:fabricEdges)
            {
                const float length=(bind[edge[1]]-bind[edge[0]]).GetLength();
                if(length>1.e-6f)lengths.push_back(length);
            }
            float spacing=.008f;
            if(!lengths.empty())
            {
                auto middle=lengths.begin()+lengths.size()/2;
                std::nth_element(lengths.begin(),middle,lengths.end());
                spacing=clamp_tpl(*middle*1.5f,.008f,.020f);
            }
            fitGrid[0].Prepare(bind,weld,spacing);
            // The transfer field must span the same neighbourhood as a deep
            // inner-garment contact, even on very densely tessellated fabric.
            fitGrid[1].Prepare(bind,weld,max(spacing*2.f,.026f));
            // A manufactured double-sided panel must move as a panel during
            // external contact. Independently pushing its front and backing
            // through the same body surface collapses the authored thickness.
            // Only mutually closest, opposed rest vertices on this garment
            // are paired; the self-collision topology remains independent.
            constexpr float radius=.004f;
            const auto cell=[](const Vec3& p)
            {
                return std::array<int32,3>{int32(floorf(p.x/radius)),int32(floorf(p.y/radius)),int32(floorf(p.z/radius))};
            };
            std::map<std::array<int32,3>,std::vector<uint32>> nearby;
            for(unsigned i=0;i<vertices.size();++i)if(weld[i]==i)nearby[cell(bind[i])].push_back(i);
            std::vector<uint32> partner(vertices.size(),~0u);
            for(unsigned i=0;i<vertices.size();++i)
            {
                if(weld[i]!=i)continue;
                const auto c=cell(bind[i]);
                const Vec3 normal=rest[vertices[i]].n.GetNormalizedSafe();
                float nearest=radius*radius;
                for(int x=-1;x<=1;++x)for(int y=-1;y<=1;++y)for(int z=-1;z<=1;++z)
                {
                    const auto found=nearby.find({c[0]+x,c[1]+y,c[2]+z});
                    if(found==nearby.end())continue;
                    for(uint32 j:found->second)
                    {
                        if(i==j || rest[vertices[j]].n.Dot(normal)>-.65f)continue;
                        const Vec3 delta=bind[j]-bind[i];
                        const float distance=delta.GetLengthSquared();
                        const float separation=delta.Dot(normal);
                        if(distance<nearest && separation*separation>=.36f*distance)
                        {partner[i]=j;nearest=distance;}
                    }
                }
            }
            for(unsigned i=0;i<vertices.size();++i)
                if(partner[i]<i && partner[partner[i]]==i)projectionWeld[i]=partner[i];
            for(unsigned i=0;i<vertices.size();++i)projectionWeld[i]=projectionWeld[weld[i]];
        }

        void ParticleMass(std::vector<float>& mass) const
        {
            // An authored shared vertex is pinned on all of its seam copies.
            for(unsigned i=0;i<vertices.size();++i)
                mass[vertices[weld[i]]]=min(mass[vertices[weld[i]]],mass[vertices[i]]);
            for(unsigned i=0;i<vertices.size();++i)mass[vertices[i]]=mass[vertices[weld[i]]];
        }

        void ProjectionMass(std::vector<float>& mass) const
        {
            for(unsigned i=0;i<vertices.size();++i)
                mass[vertices[projectionWeld[i]]]=min(mass[vertices[projectionWeld[i]]],mass[vertices[i]]);
            for(unsigned i=0;i<vertices.size();++i)mass[vertices[i]]=mass[vertices[projectionWeld[i]]];
        }

        void SmoothFit(Points& points,const Points& source,const std::vector<float>& mass,
                       unsigned resolution,bool activeOnly) const
        {
            fitGrid[resolution].Apply(points,source,vertices,weld,mass,activeOnly);
        }

        void ClearanceFit(Points& points,const std::vector<float>& mass,
                          const std::vector<Layer*>& colliders,float gap,unsigned resolution) const
        {
            for(const auto* collider:colliders)
            {
                const Points previous=points;
                ContactBatches()(vertices.size(),[&](size_t begin,size_t end)
                {
                    for(size_t i=begin;i<end;++i)
                    {
                        const unsigned v=vertices[i];
                        if(mass[v]<=0.f)continue;
                        Contacts::Contact hit;
                        if(!collider->surface.Closest(previous[v],.045f,hit))continue;
                        Vec3 normal=hit.normal;
                        const float side=(previous[v]-hit.point).Dot(normal);
                        const bool inside=collider->role==1 && side<0.f;
                        if(collider->role!=1 && side<0.f)normal=-normal;
                        const float depth=gap+(inside?hit.distance:-hit.distance);
                        if(depth>0.f)points[v]+=normal*depth;
                    }
                });
                SmoothFit(points,previous,mass,resolution,true);
            }
        }

        Contacts::SelfCollisionStats SolveSelf(Points& positions,const std::vector<float>& mass,
            const Points* previous,float clearance,float displacement,unsigned passes)
        {
            Points local=Compact(positions),history;
            std::vector<float> weights(vertices.size());
            for(unsigned i=0;i<vertices.size();++i)weights[i]=mass[vertices[i]];
            // Scrubbing a long distance in the timeline is a discontinuity.
            // Regular consecutive poses use continuous vertex/face and edge/edge tests.
            if(previous && previous->size()==positions.size() && !vertices.empty())
            {
                history=Compact(*previous);
                const Vec3 common=local[0]-history[0];
                for(unsigned i=0;i<local.size();++i)
                    if((local[i]-history[i]-common).GetLengthSquared()>.0225f){history.clear();break;}
            }
            Contacts::SelfCollisionSettings settings;
            settings.clearance=clearance;settings.maxCorrection=displacement;settings.passes=passes;
            settings.maxEdgeStretch=role==1?1.28f:1.5f;
            auto result=self.Apply(local,weights,settings,history.empty()?nullptr:&history,ContactBatches());
            if(passes)for(unsigned i=0;i<vertices.size();++i)positions[vertices[i]]=local[i];
            return result;
        }

        unsigned CrossCount(const Points& positions,const std::vector<Layer*>& colliders,
                            std::vector<unsigned>* perCollider=nullptr) const
        {
            if(perCollider)perCollider->clear();
            unsigned count=0;
            for(const auto* source:colliders)
            {
                const unsigned crossings=Contacts::Repair::CountCrossings(source->surface,positions,faces,{},true,ContactBatches());
                count+=crossings;
                if(perCollider)perCollider->push_back(crossings);
            }
            return count;
        }

        Contacts::SelfCollisionMeasure SelfMeasure(const Points& positions)
        {
            return self.Measure(Compact(positions),ContactBatches());
        }

        // Extend the contact displacement across adjacent welded particles.
        // The projection at one point of a deep fold can otherwise pull a
        // single triangle through its neighbors and be rejected wholesale.
        void SpreadContact(Points& points,const Points& source,const std::vector<float>& mass) const
        {
            Points offsets(vertices.size(),Vec3(ZERO));
            for(unsigned i=0;i<vertices.size();++i)
                if(weld[i]==i && mass[vertices[i]]>0.f)offsets[i]=points[vertices[i]]-source[vertices[i]];
            const Points anchors=offsets;
            for(unsigned pass=0;pass<3;++pass)
            {
                Points sum(vertices.size(),Vec3(ZERO));
                std::vector<unsigned> degree(vertices.size(),0);
                for(const auto& e:fabricEdges)
                {
                    sum[e[0]]+=offsets[e[1]];sum[e[1]]+=offsets[e[0]];
                    ++degree[e[0]];++degree[e[1]];
                }
                for(unsigned i=0;i<vertices.size();++i)
                {
                    if(!degree[i] || mass[vertices[i]]<=0.f)continue;
                    const Vec3 average=sum[i]/float(degree[i]);
                    offsets[i]=anchors[i].GetLengthSquared()>1.e-12f?anchors[i]*.75f+average*.25f:average*.65f;
                }
            }
            // Keep the same edge-stretch envelope used by fabric self
            // collision, including the two copies of a split vertex.
            for(unsigned pass=0;pass<3;++pass)
                for(const auto& e:fabricEdges)
                {
                    const unsigned a=vertices[e[0]],b=vertices[e[1]];
                    const float weight=mass[a]+mass[b];
                    const float length=(source[b]-source[a]).GetLength();
                    const Vec3 edge=source[b]+offsets[e[1]]-source[a]-offsets[e[0]];
                    const float moved=edge.GetLength();
                    if(weight<=0.f || min(length,moved)<1.e-7f)continue;
                    const Vec3 correction=edge*((moved-clamp_tpl(moved,length/1.5f,length*1.5f))/(moved*weight));
                    offsets[e[0]]+=correction*mass[a];offsets[e[1]]-=correction*mass[b];
                }
            for(unsigned i=0;i<vertices.size();++i)points[vertices[i]]=source[vertices[i]]+offsets[weld[i]];
        }

        float CrossDepth(const Points& points,const std::vector<Layer*>& colliders,
                         const std::vector<float>& mass,float gap,float search) const
        {
            std::vector<float> depth(vertices.size(),0.f);
            ContactBatches()(vertices.size(),[&](size_t begin,size_t end)
            {
                for(size_t i=begin;i<end;++i)
                {
                    const unsigned v=vertices[i];
                    if(mass[v]<=0.f)continue;
                    for(const auto* source:colliders)
                    {
                        Contacts::Contact hit;
                        if(!source->surface.Closest(points[v],search,hit))continue;
                        const bool inside=source->role==1 && (points[v]-hit.point).Dot(hit.normal)<0.f;
                        depth[i]=max(depth[i],gap+(inside?hit.distance:-hit.distance));
                    }
                }
            });
            return depth.empty()?0.f:*std::max_element(depth.begin(),depth.end());
        }

        // A surface's self-contact iteration may try to push a sleeve into
        // the body. Keep its correction on the incident side of every nearby
        // inner surface, while preserving shared UV-seam translations.
        void RestrictAgainst(Points& points,const Points& source,const std::vector<Layer*>& colliders,
                             const std::vector<float>& mass,float gap) const
        {
            Points delta(vertices.size(),Vec3(ZERO));
            ContactBatches()(vertices.size(),[&](size_t begin,size_t end)
            {
                for(size_t i=begin;i<end;++i)
                {
                    const unsigned v=vertices[i];
                    if(weld[i]!=i || mass[v]<=0.f)continue;
                    Vec3 move=points[v]-source[v];
                    if(move.GetLengthSquared()<1.e-14f)continue;
                    for(const auto* collider:colliders)
                    {
                        Contacts::Contact hit;
                        if(!collider->surface.Closest(source[v],move.GetLength()+gap,hit))continue;
                        Vec3 normal=hit.normal;
                        if(collider->role!=1 && (source[v]-hit.point).Dot(normal)<0.f)normal=-normal;
                        const float old=(source[v]-hit.point).Dot(normal);
                        const float required=min(gap,old);
                        const float depth=required-old-move.Dot(normal);
                        if(depth>0.f)move+=normal*depth;
                    }
                    delta[i]=move;
                }
            });
            for(unsigned i=0;i<vertices.size();++i)
                points[vertices[i]]=source[vertices[i]]+delta[weld[i]];
        }
    };
    std::vector<unsigned> m_roles;
    std::map<unsigned,Layer> m_layers;
    std::vector<unsigned char> m_visible;
    Points m_previous;
    bool m_ready=false;
public:
    void ResetHistory(){m_previous.clear();}
    bool HasLayers() const{return !m_layers.empty();}

    bool Read(ICryPak& fs,const string& key,unsigned slots)
    {
        stack_string file;
        file.Format("objects/studio/imports/%.32s.vsc",key.c_str());
        FILE* fp=fs.FOpen(file.c_str(),"rb");
        if(!fp)return false; // Old pre-generated scenes can still use their authored contact patches.
        unsigned header[2]={};
        bool valid=fs.FGetSize(fp)==sizeof(header)+sizeof(unsigned)*slots &&
            fs.FReadRaw(header,1,sizeof(header),fp)==sizeof(header) &&
            header[0]==0x31435356 && header[1]==slots;
        if(valid)
        {
            m_roles.resize(slots);
            valid=fs.FReadRaw(m_roles.data(),sizeof(unsigned),slots,fp)==slots;
            for(unsigned role:m_roles)
                if(role && (!(role>>16) || (role>>16)>5))valid=false;
        }
        fs.FClose(fp);
        if(!valid)m_roles.clear();
        return valid;
    }

    template<class Corner>
    void AddPage(unsigned slot,const std::vector<Corner>& corners,const std::vector<unsigned>& indices)
    {
        if(slot>=m_roles.size() || !m_roles[slot])return;
        auto& layer=m_layers[m_roles[slot]];
        layer.role=m_roles[slot]>>16;
        Chunk chunk;chunk.slot=slot;
        chunk.faces.reserve(indices.size()/3);
        for(unsigned k=0;k<indices.size();k+=3)
            chunk.faces.push_back({corners[indices[k]].index,corners[indices[k+1]].index,corners[indices[k+2]].index});
        layer.chunks.push_back(std::move(chunk));
    }

    template<class Material,class Vertex>
    bool Prepare(const std::vector<Material>& materials,const std::vector<Vertex>& rest)
    {
        std::vector<unsigned char> visible(materials.size());
        for(unsigned i=0;i<materials.size();++i)visible[i]=materials[i].show>.5f;
        if(m_ready && visible==m_visible)return false;
        m_visible=visible;m_ready=true;
        m_previous.clear();
        for(auto& kv:m_layers)
        {
            auto& layer=kv.second;
            layer.faces.clear();
            for(const auto& chunk:layer.chunks)
            {
                // The physical body may have an authored Nodraw region.
                // Visibility of a garment or hair group is respected.
                if(layer.role!=1 && !visible[chunk.slot])continue;
                layer.faces.insert(layer.faces.end(),chunk.faces.begin(),chunk.faces.end());
            }
            layer.surface.SetTopology(unsigned(rest.size()),layer.faces);
            layer.vertices.clear();
            for(const auto& f:layer.faces)
                for(unsigned v:f)layer.vertices.push_back(v);
            std::sort(layer.vertices.begin(),layer.vertices.end());
            layer.vertices.erase(std::unique(layer.vertices.begin(),layer.vertices.end()),layer.vertices.end());
            if(layer.role!=5)layer.PrepareSelf(rest);
        }
        return true;
    }

    template<class Vertex,class Material>
    void Apply(std::vector<Vertex>& deformed,const std::vector<Vertex>& rest,
               const std::vector<Material>& materials,unsigned seq,float clearance,
               bool enabled,bool reset,bool auditOnly,bool preview,ContactTelemetry* feedback,
               const Points& authoredFit)
    {
        if(feedback)for(unsigned i=0;i<4;++i)feedback[i]={};
        if(!enabled || m_layers.empty())
        {
            m_previous.clear();
            return;
        }
        reset |= Prepare(materials,rest);
        if(reset)m_previous.clear();
        Points positions(deformed.size());
        for(unsigned i=0;i<positions.size();++i)positions[i]=deformed[i].p;
        const Points initial=positions;
        std::vector<float> mass(positions.size(),0.f);
        std::vector<unsigned char> fixed(positions.size(),0);
        std::vector<Layer*> colliders;
        const bool continuous=m_previous.size()==positions.size();
        for(auto& kv:m_layers)
        {
            auto& layer=kv.second;
            if(layer.faces.empty())continue;
            const unsigned role=layer.role;
            const unsigned slot=role==1?0:role==5?3:role==2?2:1;
            ContactTelemetry scratch;
            auto& report=feedback?feedback[slot]:scratch;
            report.seq=seq;
            float hairTop=-1.e6f;
            if(role==5)for(unsigned i:layer.vertices)hairTop=max(hairTop,rest[i].p.z);
            std::fill(mass.begin(),mass.end(),0.f);
            AABB bounds(AABB::RESET);
            for(unsigned i:layer.vertices)
            {
                bounds.Add(positions[i]);
                if(fixed[i])continue;
                mass[i]=role==5?clamp_tpl((hairTop-.055f-rest[i].p.z)/.065f,0.f,1.f):1.f;
            }
            if(role!=5)layer.ParticleMass(mass);
            const Points beforeLayer=positions;
            const float gap=.00015f+.00045f*clearance;
            const Points* previous=continuous?&m_previous:nullptr;
            if(role==1)
            {
                const auto stats=layer.SolveSelf(positions,mass,previous,gap*.35f,.018f,auditOnly?0:preview?1:3);
                report.selfBefore=stats.before.crossings;report.selfAfter=stats.after.crossings;
                report.points=stats.before.nearContacts;report.swept=stats.before.sweptContacts;
                report.beforeMM=stats.before.depth*1000.f;report.afterMM=stats.after.depth*1000.f;
                report.correctionMM=stats.maxCorrection*1000.f;
            }
            else
            {
                const bool fabric=role!=5;
                const float maximum=fabric?.045f:.030f;
                std::vector<Layer*> tested;
                ContactTelemetry layerReport;
                for(unsigned i=0;i<colliders.size();++i)
                {
                    const unsigned mask=1u<<min(unsigned(i),31u);
                    layerReport.expected|=mask;
                    layerReport.resolved|=mask;
                    if(colliders[i]->surface.Overlaps(bounds,maximum+.045f))tested.push_back(colliders[i]);
                }
                std::vector<Contacts::Face> movable;
                for(const auto& f:layer.faces)
                    if(mass[f[0]]+mass[f[1]]+mass[f[2]]>0.f)movable.push_back(f);
                std::vector<uint32> particles;
                std::vector<float> projectionMass=mass;
                if(fabric)
                {
                    layer.ProjectionMass(projectionMass);
                    particles.resize(positions.size());std::iota(particles.begin(),particles.end(),0u);
                    for(unsigned i=0;i<layer.vertices.size();++i)particles[layer.vertices[i]]=layer.vertices[layer.projectionWeld[i]];
                }
                std::vector<unsigned> crossLimits;
                const unsigned crossBefore=layer.CrossCount(beforeLayer,tested,&crossLimits);
                const float depthBefore=layer.CrossDepth(beforeLayer,tested,mass,gap,.045f);
                unsigned selfBefore=0,bestSelf=0,bestCross=crossBefore;
                float selfDepth=0.f,bestSelfDepth=0.f;
                double bestSelfError=0.;
                Points best=beforeLayer;
                bool refining=false;
                if(fabric)
                {
                    if(auditOnly)
                    {
                        const auto stats=layer.SolveSelf(positions,mass,previous,gap,.028f,0);
                        selfBefore=bestSelf=stats.before.crossings;selfDepth=bestSelfDepth=stats.before.depth;
                        bestSelfError=stats.before.depthSum;
                        layerReport.points+=stats.before.nearContacts;layerReport.swept+=stats.before.sweptContacts;
                    }
                    else
                    {
                        const auto measure=layer.SelfMeasure(positions);
                        selfBefore=bestSelf=measure.crossings;selfDepth=bestSelfDepth=measure.depth;
                        bestSelfError=measure.depthSum;
                    }
                }
                auto clampDisplacement=[&]()
                {
                    for(unsigned v:layer.vertices)
                    {
                        Vec3 delta=positions[v]-beforeLayer[v];
                        delta.ClampLength(maximum);
                        positions[v]=beforeLayer[v]+delta;
                    }
                };
                auto accept=[&](bool allowEqual)
                {
                    clampDisplacement();
                    std::vector<unsigned> perCollider;
                    const unsigned cross=layer.CrossCount(positions,tested,&perCollider);
                    if(cross>bestCross)return false;
                    // Keep the original separate contact constraints. A
                    // reduction against the body must not introduce an
                    // intersection against a previously clear inner layer.
                    if(fabric)for(unsigned i=0;i<perCollider.size();++i)
                        if(perCollider[i]>crossLimits[i])return false;
                    const auto measure=fabric?layer.SelfMeasure(positions):Contacts::SelfCollisionMeasure();
                    const unsigned own=measure.crossings;
                    const bool lessDepth=refining && measure.depthSum+1.e-10<bestSelfError;
                    if((fabric && (own>selfBefore || (cross==bestCross && own>bestSelf))) ||
                       (!allowEqual && cross==bestCross && own==bestSelf && !lessDepth))return false;
                    bestCross=cross;bestSelf=own;best=positions;
                    bestSelfDepth=measure.depth;bestSelfError=measure.depthSum;
                    return true;
                };
                auto crossPass=[&](bool deep,bool useHistory=true,const Layer* only=nullptr)
                {
                    for(auto* collider:tested)
                    {
                        if(only && collider!=only)continue;
                        Contacts::RepairSettings settings;
                        settings.clearance=gap;
                        settings.searchRadius=deep?(collider->role==1?.045f:.026f):(fabric?.011f:.013f);
                        settings.maxCorrection=deep?(fabric?.032f:.022f):(fabric?.012f:.018f);
                        settings.outward=collider->role==1;settings.sharedIndices=true;
                        settings.passes=deep&&!preview?2:1;
                        if(auditOnly){settings.passes=0;settings.maxCorrection=0.f;}
                        const auto result=Contacts::Repair::Apply(collider->surface,positions,movable,{},projectionMass,
                            settings,deep || !useHistory?nullptr:previous,ContactBatches(),fabric?&particles:nullptr);
                        layerReport.points+=result.pointContacts;layerReport.swept+=result.sweptContacts;
                    }
                };
                auto acceptScaled=[&](const Points& from,bool allowEqual)
                {
                    if(accept(allowEqual))return true;
                    const Points projected=positions;
                    for(float scale:{.5f,.25f,.125f})
                    {
                        if(preview && scale<.5f)break;
                        for(unsigned v:layer.vertices)positions[v]=from[v]+(projected[v]-from[v])*scale;
                        if(accept(false))return true;
                    }
                    positions=projected;
                    return false;
                };
                auto selfPass=[&](const Points* history,unsigned passes,bool allowEqual=true)
                {
                    const Points source=positions;
                    const unsigned previousSelf=bestSelf;
                    const auto result=layer.SolveSelf(positions,mass,history,gap,.028f,passes);
                    layerReport.points+=result.before.nearContacts;layerReport.swept+=result.before.sweptContacts;
                    const Points projected=positions;
                    layer.RestrictAgainst(positions,source,tested,mass,gap);
                    const bool accepted=acceptScaled(source,allowEqual);
                    if(preview || result.after.crossings>=result.before.crossings || bestSelf<previousSelf)return accepted;
                    // If a one-sided constraint blocked the internal contact
                    // projection, solve both constraints before accepting it.
                    // This candidate must still satisfy the displacement and
                    // intersection checks for the whole garment.
                    positions=projected;
                    crossPass(false,false);
                    return acceptScaled(source,false) || accepted;
                };
                auto acceptExternal=[&](const Points& source,bool allowEqual=false)
                {
                    if(accept(allowEqual))return true;
                    const Points projected=positions;
                    if(fabric)
                    {
                        // A coherent field transports the external correction
                        // across both sides of the panel before fine contact.
                        layer.SmoothFit(positions,source,mass,0,true);
                        if(accept(false))return true;
                        if(!preview && selfPass(nullptr,3,false))return true;
                    }
                    positions=projected;
                    return acceptScaled(source,false);
                };
                if(!auditOnly)
                {
                    if(fabric && std::any_of(tested.begin(),tested.end(),[](const Layer* inner)
                    {return !inner->propagatedFit.empty();}))
                    {
                        // When an inner garment moves outward, transport its
                        // coherent correction to neighbouring outer fabric.
                        // Share the rest-space displacement, without adding
                        // the same correction again for every intervening layer.
                        ContactBatches()(layer.vertices.size(),[&](size_t begin,size_t end)
                        {
                            for(size_t i=begin;i<end;++i)
                            {
                                const unsigned v=layer.vertices[i];
                                if(mass[v]<=0.f)continue;
                                Vec3 delta=ZERO;
                                for(const auto* inner:tested)
                                {
                                    const Vec3 candidate=inner->fitGrid[1].Sample(rest[v].p,inner->propagatedFit);
                                    if(candidate.GetLengthSquared()>delta.GetLengthSquared())delta=candidate;
                                }
                                positions[v]+=delta;
                            }
                        });
                        if(!accept(false))
                        {
                            if(!preview && !selfPass(nullptr,3,false))
                            {
                                layer.ClearanceFit(positions,mass,tested,gap,0);
                                if(!accept(false))selfPass(nullptr,3,false);
                            }
                        }
                        positions=best;
                    }
                    // Validate the old body-fit proposal against the genuine
                    // posed mesh. A successful external fit is only admissible
                    // if it preserves the original self-collision budget.
                    if(fabric && authoredFit.size()==positions.size())
                    {
                        const bool hasFit=std::any_of(layer.vertices.begin(),layer.vertices.end(),[&](unsigned v)
                        {
                            return mass[v]>0.f && authoredFit[v].GetLengthSquared()>1.e-14f;
                        });
                        if(hasFit)for(unsigned resolution=0;resolution<(preview?1u:2u);++resolution)
                        {
                            positions=beforeLayer;
                            for(unsigned v:layer.vertices)if(mass[v]>0.f)positions[v]+=authoredFit[v];
                            layer.SmoothFit(positions,beforeLayer,mass,resolution,false);
                            if(accept(false) || (!preview && selfPass(nullptr,3,false)))break;
                        }
                        positions=best;
                    }
                    // Smooth outward clearance before individual triangle
                    // impulses. Retry at a coarser control spacing if a
                    // dense shell still folds at its initial resolution.
                    if(fabric && bestCross)
                    {
                        for(unsigned resolution=0;resolution<(preview?1u:2u);++resolution)
                        {
                            const unsigned previousCross=bestCross;
                            for(unsigned pass=0;pass<(preview?1u:2u) && bestCross;++pass)
                            {
                                const unsigned beforePass=bestCross;
                                layer.ClearanceFit(positions,mass,tested,gap,resolution);
                                if(!accept(false) && !preview)selfPass(nullptr,3,false);
                                positions=best;
                                if(bestCross>=beforePass)break;
                            }
                            if(bestCross*2<previousCross)break;
                        }
                    }
                    const Points initialFit=positions;
                    crossPass(false);
                    acceptExternal(initialFit,!fabric);
                    positions=best;
                    if(fabric)
                    {
                        selfPass(previous,preview?1:4);positions=best;
                    }
                    // A shallow one-sided projection cannot reach a garment
                    // buried several centimetres in another surface. Try a
                    // larger bounded projection only while such contacts remain.
                    if(bestCross && (depthBefore>.009f || bestCross*2>crossBefore))
                    {
                        const Points source=positions;
                        crossPass(true);
                        if(!acceptExternal(source) && fabric)selfPass(nullptr,preview?1:3);
                        positions=best;
                    }

                    // A deep fold can require alternating the two constraint
                    // sets. Continue from the last accepted geometry while
                    // retaining the original displacement cap and requiring a
                    // decrease in the measured intersection count or depth.
                    if(fabric && !preview)
                    {
                        refining=true;
                        for(unsigned attempt=0;attempt<2;++attempt)
                        {
                            const unsigned cross=bestCross,own=bestSelf;
                            const double error=bestSelfError;
                            const bool buried=bestCross && depthBefore>.009f && bestCross*2>crossBefore;
                            // Large initial piles of contacts can leave a
                            // small but physically deep fold even after most
                            // pairs have separated. Continue until the actual
                            // residual is near the selected contact clearance.
                            const bool folded=bestSelf && bestSelfDepth>gap;
                            if(!buried && !folded)break;
                            const Points source=best;
                            if(buried)
                            {
                                crossPass(true,false);
                                const Points projected=positions;
                                if(!acceptExternal(source))
                                {
                                    selfPass(nullptr,3,false);
                                    if(bestCross==cross && bestSelf==own)
                                    {
                                        // A coherent patch may satisfy both
                                        // constraints when isolated vertices cannot.
                                        positions=projected;
                                        layer.SpreadContact(positions,source,mass);
                                        if(!acceptScaled(source,false))selfPass(nullptr,3,false);
                                    }
                                }
                                positions=best;
                            }
                            if(folded && bestSelf)selfPass(nullptr,3,false);
                            positions=best;
                            if(bestCross>=cross && bestSelf>=own && bestSelfError+1.e-10>=error)break;
                        }
                        if(bestCross && tested.size()>1)
                        {
                            // The simultaneous pass may be stalled by two
                            // independent surfaces. Resolve the largest
                            // remaining pair, then check the entire layer
                            // including every other collider and self contact.
                            std::vector<unsigned> residuals;
                            layer.CrossCount(best,tested,&residuals);
                            Layer* target=tested[std::max_element(residuals.begin(),residuals.end())-residuals.begin()];
                            layer.ClearanceFit(positions,mass,{target},gap,1);
                            if(!accept(false))
                            {
                                layer.ClearanceFit(positions,mass,tested,gap,0);
                                if(!accept(false))selfPass(nullptr,3,false);
                            }
                            positions=best;
                            const Points fineSource=best;
                            crossPass(true,false,target);
                            acceptExternal(fineSource);
                            positions=best;
                        }
                    }
                }
                else crossPass(false);
                layerReport.crossingsBefore=crossBefore;layerReport.crossingsAfter=bestCross;
                layerReport.selfBefore=selfBefore;layerReport.selfAfter=bestSelf;
                layerReport.beforeMM=1000.f*max(depthBefore,selfDepth);
                const float finalSelfDepth=fabric?layer.SelfMeasure(positions).depth:0.f;
                layerReport.afterMM=1000.f*max(finalSelfDepth,layer.CrossDepth(positions,tested,mass,gap,.045f));
                for(unsigned v:layer.vertices)layerReport.correctionMM=max(layerReport.correctionMM,
                    1000.f*(positions[v]-beforeLayer[v]).GetLength());
                report.expected|=layerReport.expected;report.resolved|=layerReport.resolved;
                report.crossingsBefore+=layerReport.crossingsBefore;report.crossingsAfter+=layerReport.crossingsAfter;
                report.selfBefore+=layerReport.selfBefore;report.selfAfter+=layerReport.selfAfter;
                report.points+=layerReport.points;report.swept+=layerReport.swept;
                report.beforeMM=max(report.beforeMM,layerReport.beforeMM);
                report.afterMM=max(report.afterMM,layerReport.afterMM);
                report.correctionMM=max(report.correctionMM,layerReport.correctionMM);
            }
            // Subsequent outer layers use the corrected, current body/fabric.
            layer.propagatedFit.clear();
            if(!auditOnly && role>=2 && role<=4 && std::any_of(layer.vertices.begin(),layer.vertices.end(),[&](unsigned v)
            {return (positions[v]-initial[v]).GetLengthSquared()>1.e-12f;}))
                layer.propagatedFit=layer.fitGrid[1].Collect(positions,initial,layer.vertices,layer.weld,{},false);
            if(role!=5 && layer.surface.Refit(positions,continuous,reset))
                colliders.push_back(&layer);
            for(unsigned i:layer.vertices)fixed[i]=1;
        }
        if(!auditOnly)
        {
            // Keep authored shading normals on untouched geometry. On the
            // moved panels, transport them by the local face normal change.
            Points normalDelta(positions.size(),Vec3(ZERO));
            std::vector<float> areas(positions.size(),0.f);
            for(const auto& kv:m_layers)
            {
                const auto& layer=kv.second;
                for(const auto& f:layer.faces)
                {
                    if(positions[f[0]]==initial[f[0]] && positions[f[1]]==initial[f[1]] &&
                        positions[f[2]]==initial[f[2]])continue;
                    Vec3 from,to;
                    if(!Contacts::TriangleNormal(initial[f[0]],initial[f[1]],initial[f[2]],from) ||
                        !Contacts::TriangleNormal(positions[f[0]],positions[f[1]],positions[f[2]],to))continue;
                    const float area=(initial[f[1]]-initial[f[0]]).Cross(initial[f[2]]-initial[f[0]]).GetLength();
                    for(unsigned i:f){normalDelta[i]+=(to-from)*area;areas[i]+=area;}
                }
            }
            for(unsigned i=0;i<positions.size();++i)
            {
                deformed[i].p=positions[i];
                if(areas[i]>1.e-14f)
                    deformed[i].n=(deformed[i].n+normalDelta[i]/areas[i]).GetNormalizedSafe(deformed[i].n);
            }
        }
        m_previous=std::move(positions);
    }
};
}
