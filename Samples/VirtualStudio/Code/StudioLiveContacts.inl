#pragma once

#include <CryAnimation/LayeredClothCollision.h>
#include <map>
#include <set>
#include <tuple>
#include "ImportedClothIPC.inl"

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
        std::vector<std::array<Vec2,3>> uv;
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
        std::vector<uint32_t> charts;
        Contacts::TriangleSurface surface;
        Contacts::TriangleSurface fittingSurface;
        std::vector<unsigned> vertices;
        std::vector<uint32> weld;
        std::vector<uint32> projectionWeld;
        std::array<DisplacementGrid,2> fitGrid;
        Points propagatedFit;
        std::vector<Contacts::Face> selfFaces;
        std::vector<Contacts::Edge> fabricEdges;
        Contacts::TriangleSelfCollision self;
        unsigned role=0;
        bool sewnToSkin=false;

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
                        const bool outward=collider->role==1;
                        const bool inside=outward && side<0.f;
                        if(!outward && side<0.f)normal=-normal;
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
    Points m_fittingPrevious;
    Points m_previewInput,m_previewFit;
    std::array<ContactTelemetry,3> m_previewFeedback{};
    float m_previewClearance=0.f;
    bool m_previewValid=false,m_previewFeedbackValid=false;
    ImportedClothIPC m_physicalCloth;
    Contacts::LayeredClothCollision m_layeredCloth;
    Contacts::LayeredClothCollision m_adaptiveGuard;
    bool m_ready=false;
    bool m_explicitClothBody=false;

    struct ContourEnd
    {
        Contacts::Contact hit;
        unsigned side=0,edge=0;
    };
    struct IntersectionContour
    {
        std::array<ContourEnd,2> ends;
        float length=0.f;
    };

    struct IncidentSide
    {
        unsigned vertex=0;
        Contacts::Face face{};
        float orientation=0.f;
        bool movingVertex=false;
    };

    // A disjoint thin panel can tunnel completely through another and end
    // without an intersecting triangle. Retain the incident face side for
    // close interior vertex/face contacts. Discard edge projections where
    // the point can legitimately slide away from the reference triangle.
    static void CaptureIncidentSides(const Contacts::TriangleSurface& surface,const Points& points,
        const std::vector<unsigned>& vertices,float radius,bool movingVertex,std::vector<IncidentSide>& output)
    {
        std::vector<IncidentSide> candidates(vertices.size());
        ContactBatches()(candidates.size(),[&](size_t begin,size_t end)
        {
            for(size_t i=begin;i<end;++i)
            {
                const unsigned v=vertices[i];Contacts::Contact hit;
                if(!surface.Closest(points[v],radius,hit) || hit.distance<1.e-6f)continue;
                const float signedDistance=(points[v]-hit.point).Dot(hit.normal);
                if(fabsf(signedDistance)<hit.distance*.5f)continue;
                const Contacts::Triangle face={points[hit.face[0]],points[hit.face[1]],points[hit.face[2]]};
                const auto weights=Contacts::TriangleWeights(face,hit.point);
                if(min(weights[0],min(weights[1],weights[2]))<.01f)continue;
                candidates[i]={v,hit.face,signedDistance<0.f?-1.f:1.f,movingVertex};
            }
        });
        for(const auto& candidate:candidates)if(candidate.orientation!=0.f)output.push_back(candidate);
    }

    static bool ReversedIncidentSide(const IncidentSide& contact,const Points& points,float gap)
    {
        const auto& f=contact.face;
        Vec3 n;
        if(!Contacts::TriangleNormal(points[f[0]],points[f[1]],points[f[2]],n))return false;
        const Vec3& p=points[contact.vertex];
        const float side=(p-points[f[0]]).Dot(n);
        if(side*contact.orientation>=-gap*.05f)return false;
        return Contacts::InsideTriangle(p-n*side,points[f[0]],points[f[1]],points[f[2]],n);
    }

    static IntersectionContour FindContour(const Contacts::Triangle& a,const Contacts::Triangle& b)
    {
        std::array<ContourEnd,6> hits;
        unsigned count=0;
        for(unsigned side=0;side<2;++side)
        {
            const auto& edge=side?b:a;
            const auto& face=side?a:b;
            for(unsigned i=0;i<3;++i)
            {
                Contacts::Contact hit;
                if(Contacts::SegmentCrossesTriangle(edge[i],edge[(i+1)%3],face[0],face[1],face[2],hit))
                    hits[count++]={hit,side,i};
            }
        }
        IntersectionContour contour;
        float distance=0.f;
        for(unsigned i=0;i<count;++i)for(unsigned j=i+1;j<count;++j)
        {
            const float length=(hits[i].hit.point-hits[j].hit.point).GetLengthSquared();
            if(length>distance){distance=length;contour.ends={hits[i],hits[j]};}
        }
        contour.length=sqrtf(distance);
        return contour;
    }

#include "StudioClothIntersections.inl"

    void ResetPreview()
    {
        m_previewInput.clear();m_previewFit.clear();m_previewValid=false;m_previewFeedbackValid=false;
    }

    Contacts::AdaptiveClothProposalStats GuardPreview(Points& positions,const Points& initial,
        const Points* previous,unsigned seq,bool trace)
    {
        const auto stats=m_adaptiveGuard.ConstrainAdaptiveProposal(positions,initial,{},previous,ContactBatches());
        if(!stats.verified)positions=initial;
        m_previewValid=stats.verified;
        if(trace)CryLogAlways("[CryAdaptiveClothGuard] seq=%u verified=%u restored=%u continuous=%u requested=%u retained=%u support=%u clipped=%u motion=%.7g->%.7g passes=%u contactBlocked=%u strainBlocked=%u",
            seq,unsigned(stats.verified),unsigned(stats.restoredInput),unsigned(previous!=nullptr),stats.requestedParticles,stats.retainedParticles,stats.supportParticles,
            stats.clippedParticles,stats.requestedMotion,stats.retainedMotion,stats.passes,stats.blockedContacts,stats.blockedStrain);
        return stats;
    }

    // The sequential fitting pass is a useful initial guess, but an outer
    // panel cannot repair every contact with a completely immovable inner
    // garment. Resolve residual crossings over the whole clothing system.
    // The body remains fixed, and a shared sewn vertex is a single particle.
    void RefineClothing(Points& positions,const Points& initial,float gap,bool preview,
                        ContactTelemetry* feedback,unsigned seq,bool trace,float timeStep,const ClothColliderGeometry& colliders,
                        Points& fittingHistory)
    {
        struct Pair {Layer* inner;Layer* outer;};
        struct Impulse {unsigned particle;Vec3 delta;};
        struct Measure
        {
            std::vector<unsigned> crossing;
            std::vector<double> pairError;
            std::vector<Contacts::SelfCollisionMeasure> self;
            Contacts::SelfCollisionMeasure skinSelf;
            unsigned total=0,introduced=0,newClear=0,selfTotal=0,reversed=0;
            double crossingError=0.,bodyError=0.,selfError=0.;
        };
        std::vector<Layer*> layers,fabric;
        std::vector<Pair> pairs;
        for(auto& entry:m_layers)
        {
            auto& layer=entry.second;
            if(layer.faces.empty() || layer.role==5)continue;
            if(layer.role!=1)
            {
                for(auto* inner:layers)pairs.push_back({inner,&layer});
                fabric.push_back(&layer);
            }
            layers.push_back(&layer);
        }
        const Points* motionStart=timeStep>0.f && m_previous.size()==positions.size() &&
            ConsecutiveSurfaceMotion(m_previous,initial)?&m_previous:nullptr;
        // Interactive preview has no fixed output step. Use its last
        // certified surface and compare the consecutive *raw* targets,
        // which distinguishes animation from a seek even if an earlier
        // clothing correction was large.
        const Points* previewMotionStart=preview && m_previewValid && m_previous.size()==positions.size() &&
            ConsecutiveSurfaceMotion(m_previewInput,initial)?&m_previous:nullptr;
        if(fabric.empty())
        {
            if(preview)
            {
                GuardPreview(positions,initial,previewMotionStart,seq,trace);
                for(auto* layer:layers)layer->surface.Refit(positions);
                fittingHistory=positions;
                if(feedback)
                {
                    feedback[0].selfBefore=feedback[0].selfAfter=0;
                    feedback[0].correctionMM=0.f;
                    for(auto* layer:layers)if(layer->role==1)
                    {
                        feedback[0].selfBefore+=layer->SelfMeasure(initial).crossings;
                        feedback[0].selfAfter+=layer->SelfMeasure(positions).crossings;
                        for(unsigned v:layer->vertices)feedback[0].correctionMM=max(feedback[0].correctionMM,1000.f*(positions[v]-initial[v]).GetLength());
                    }
                }
            }
            return;
        }
        const bool joinedSkin=std::any_of(fabric.begin(),fabric.end(),[](const Layer* layer){return layer->sewnToSkin;});

        // Refit without advancing history. The sequential pass already
        // advanced each collider once for this animation sample.
        auto refit=[&](const Points& p)
        {for(auto* layer:layers)layer->surface.Refit(p);};
        const Points sequential=positions;

        // Merge UV copies, paired shell particles and actual shared source
        // indices. Ordinary dressed characters retain the pinned skin. A
        // sewn material boundary instead has one set of shared particles;
        // give skin a smaller inverse mass only for these internal contacts.
        std::vector<unsigned> particles(positions.size());std::iota(particles.begin(),particles.end(),0u);
        auto root=[&](unsigned v)
        {while(particles[v]!=v){particles[v]=particles[particles[v]];v=particles[v];}return v;};
        for(auto* layer:layers)if(layer->role!=1 || joinedSkin)
            for(unsigned i=0;i<layer->vertices.size();++i)
            {
                const unsigned a=root(layer->vertices[i]),b=root(layer->vertices[layer->projectionWeld[i]]);
                particles[max(a,b)]=min(a,b);
            }
        for(unsigned i=0;i<particles.size();++i)particles[i]=root(i);
        // A continuous spatial fitting field may deform a thick shell while
        // maintaining separation. Use only actual sewn vertices for that
        // field; merging the front and back samples can produce a discontinuity
        // along an otherwise smooth field on fine tessellation.
        std::vector<unsigned> seams(positions.size());std::iota(seams.begin(),seams.end(),0u);
        auto seamRoot=[&](unsigned v)
        {while(seams[v]!=v){seams[v]=seams[seams[v]];v=seams[v];}return v;};
        for(auto* layer:layers)if(layer->role!=1 || joinedSkin)
            for(unsigned i=0;i<layer->vertices.size();++i)
            {
                const unsigned a=seamRoot(layer->vertices[i]),b=seamRoot(layer->vertices[layer->weld[i]]);
                seams[max(a,b)]=min(a,b);
            }
        for(unsigned i=0;i<seams.size();++i)seams[i]=seamRoot(i);
        std::vector<float> mass(positions.size(),0.f);
        for(auto* layer:fabric)for(unsigned v:layer->vertices)mass[particles[v]]=1.f;
        std::vector<unsigned char> skinVertex(positions.size(),0);
        for(auto* layer:layers)if(layer->role==1)for(unsigned v:layer->vertices)
        {
            skinVertex[v]=1;
            mass[particles[v]]=joinedSkin?.25f:0.f;
        }
        std::vector<float> vertexMass(positions.size(),0.f);
        for(auto* layer:layers)for(unsigned v:layer->vertices)vertexMass[v]=mass[particles[v]];
        std::vector<unsigned> movable;
        for(unsigned v=0;v<vertexMass.size();++v)if(vertexMass[v]>0.f && !skinVertex[v])movable.push_back(v);
        std::vector<Contacts::Edge> edges;
        std::vector<float> stretch;
        for(auto* layer:layers)if(layer->role!=1 || joinedSkin)for(const auto& e:layer->fabricEdges)
        {
            const unsigned a=layer->vertices[e[0]],b=layer->vertices[e[1]];
            if(particles[a]!=particles[b])
            {edges.push_back({a,b});stretch.push_back(layer->role==1?1.28f:1.5f);}
        }
        std::vector<float> lengths;
        lengths.reserve(edges.size());
        for(const auto& e:edges)lengths.push_back((sequential[e[1]]-sequential[e[0]]).GetLength());
        const auto triangle=[](const Points& p,const Contacts::Face& f)
        {return Contacts::Triangle{p[f[0]],p[f[1]],p[f[2]]};};

        auto measureSelf=[&](const Points& p,Measure& result)
        {
            if(joinedSkin)for(auto* layer:layers)if(layer->role==1)
            {
                const auto own=layer->SelfMeasure(p);
                result.skinSelf.crossings+=own.crossings;
                result.skinSelf.depth=max(result.skinSelf.depth,own.depth);
                result.skinSelf.depthSum+=own.depthSum;
            }
            for(auto* layer:fabric)
            {
                const auto own=layer->SelfMeasure(p);
                result.self.push_back(own);
                result.selfTotal+=own.crossings;
                result.selfError+=own.depthSum;
            }
        };
        auto measure=[&](const Points& p,const Measure* raw)
        {
            struct FaceError {unsigned count=0;double depth=0.;};
            Measure result;
            for(unsigned i=0;i<pairs.size();++i)
            {
                const auto& pair=pairs[i];
                std::vector<FaceError> work(pair.outer->faces.size());
                ContactBatches()(work.size(),[&](size_t begin,size_t end)
                {
                    for(size_t j=begin;j<end;++j)
                    {
                        const auto& f=pair.outer->faces[j];
                        const Vec3 test[3]={p[f[0]],p[f[1]],p[f[2]]};
                        pair.inner->surface.VisitCrossings(test,&f,[&](const Contacts::Contact& hit)
                        {
                            ++work[j].count;
                            Vec3 direction;float depth;
                            const auto a=triangle(p,f),b=triangle(p,hit.face);
                            if(Contacts::TriangleSeparation(a,b,direction,depth))
                                work[j].depth+=double(max(0.f,depth))*max(0.f,depth);
                            const float length=FindContour(a,b).length;
                            work[j].depth+=double(length)*length;
                        });
                    }
                });
                unsigned count=0;double error=0.;
                for(const auto& f:work){count+=f.count;error+=f.depth;}
                result.pairError.push_back(error);result.crossingError+=error;
                result.crossing.push_back(count);result.total+=count;
                if(raw && count>raw->crossing[i])result.introduced+=count-raw->crossing[i];
                if(raw && !raw->crossing[i])result.newClear+=count;
            }
            return result;
        };
        // A lower crossing count is insufficient if the solver has pushed a
        // panel through the closed part of the skin. Check signed inward
        // depth independently, including panel vertices away from a cut.
        auto bodyError=[&](const Points& p,std::vector<float>* vertexDepth=nullptr)
        {
            std::vector<double> error(movable.size(),0.);
            if(vertexDepth)vertexDepth->assign(movable.size(),0.f);
            for(auto* body:layers)if(body->role==1)
                ContactBatches()(movable.size(),[&](size_t begin,size_t end)
                {
                    for(size_t i=begin;i<end;++i)
                    {
                        Contacts::Contact hit;
                        if(!body->surface.Closest(p[movable[i]],.09f,hit))continue;
                        const float depth=max(0.f,-(p[movable[i]]-hit.point).Dot(hit.normal)-gap);
                        error[i]+=double(depth)*depth;
                        if(vertexDepth)(*vertexDepth)[i]=max((*vertexDepth)[i],depth);
                    }
                });
            return std::accumulate(error.begin(),error.end(),0.);
        };
        auto depths=[&](const Points& p,const Measure& result)
        {
            std::vector<float> values;
            for(unsigned i=0;i<fabric.size();++i)
            {
                std::vector<Layer*> inner;
                for(const auto& pair:pairs)if(pair.outer==fabric[i])inner.push_back(pair.inner);
                values.push_back(max(result.self[i].depth,fabric[i]->CrossDepth(p,inner,vertexMass,gap,.045f)));
            }
            return values;
        };
        refit(initial);
        Measure raw=measure(initial,nullptr);measureSelf(initial,raw);
        std::vector<IncidentSide> incident;
        if(!preview)for(unsigned i=0;i<pairs.size();++i)
        {
            const auto& pair=pairs[i];
            if(pair.inner->role==1 || raw.crossing[i])continue;
            CaptureIncidentSides(pair.inner->surface,initial,pair.outer->vertices,.09f,true,incident);
            CaptureIncidentSides(pair.outer->surface,initial,pair.inner->vertices,.09f,true,incident);
        }
        const auto reversedSides=[&](const Points& p)
        {
            return unsigned(std::count_if(incident.begin(),incident.end(),[&](const IncidentSide& side)
            {return ReversedIncidentSide(side,p,gap);}));
        };
        const auto rawDepth=feedback?depths(initial,raw):std::vector<float>();
        refit(positions);
        Measure current=measure(positions,&raw);measureSelf(positions,current);
        current.reversed=reversedSides(positions);
        const unsigned sequentialTotal=current.total;
        if(current.total || current.selfTotal)current.bodyError=bodyError(positions);
        const double bodyTolerance=max(1.e-9,current.bodyError*.001);
        std::vector<unsigned> selfBudget(raw.self.size());
        for(unsigned i=0;i<selfBudget.size();++i)selfBudget[i]=max(raw.self[i].crossings,current.self[i].crossings);

        auto publishFeedback=[&]()
        {
            if(!feedback)return;
            if(joinedSkin)
            {
                feedback[0].selfBefore=raw.skinSelf.crossings;
                feedback[0].selfAfter=current.skinSelf.crossings;
                feedback[0].beforeMM=max(feedback[0].beforeMM,raw.skinSelf.depth*1000.f);
                feedback[0].afterMM=current.skinSelf.depth*1000.f;
                for(auto* layer:layers)if(layer->role==1)for(unsigned v:layer->vertices)
                    feedback[0].correctionMM=max(feedback[0].correctionMM,1000.f*(positions[v]-initial[v]).GetLength());
            }
            // Publish against the genuine input pose, including the native
            // simulation path and the imported render-mesh compatibility path.
            for(unsigned slot:{1u,2u})
            {
                feedback[slot].crossingsBefore=feedback[slot].crossingsAfter=0;
                feedback[slot].selfBefore=feedback[slot].selfAfter=0;
                feedback[slot].beforeMM=feedback[slot].afterMM=feedback[slot].correctionMM=0.f;
            }
            for(unsigned i=0;i<pairs.size();++i)
            {
                auto& report=feedback[pairs[i].outer->role==2?2:1];
                report.crossingsBefore+=raw.crossing[i];report.crossingsAfter+=current.crossing[i];
            }
            const auto finalDepth=depths(positions,current);
            for(unsigned i=0;i<fabric.size();++i)
            {
                auto& report=feedback[fabric[i]->role==2?2:1];
                report.selfBefore+=raw.self[i].crossings;report.selfAfter+=current.self[i].crossings;
                report.beforeMM=max(report.beforeMM,rawDepth[i]*1000.f);
                report.afterMM=max(report.afterMM,finalDepth[i]*1000.f);
                for(unsigned v:fabric[i]->vertices)report.correctionMM=max(report.correctionMM,
                    1000.f*(positions[v]-initial[v]).GetLength());
            }
        };

        // A feasible physical simulation mesh may be mapped to a render asset
        // that contains pre-existing intersections. Preserve the independently
        // measured render quality before publishing the simulated deformation.
        bool physicalAdvanced=false;
        Points physicalHint;
        auto tryPhysical=[&](bool requireClear)
        {
            physicalAdvanced=true;
            Points proposal;
            const bool solved=m_physicalCloth.Advance(positions,gap,preview,timeStep,colliders,proposal);
            bool accepted=false;
            unsigned strainRejected=0,topologyRejected=0,bodyRejected=0;
            float acceptedFraction=0.f;
            const unsigned beforeCross=current.total,beforeSelf=current.selfTotal;
            if(solved && proposal.size()==positions.size())
            {
                std::vector<float> priorDepth,posteriorDepth;
                const double priorBody=bodyError(positions,&priorDepth);
                const Points requested=proposal;
                // Even a collision-free reconstructed support can introduce
                // new render contacts through the source binding. Apply the
                // same source-aware and swept-contact guard to both types of
                // physical surface before accepting the high-resolution result.
                auto guarded=m_layeredCloth.ConstrainProposal(proposal,positions,1.5f,motionStart,ContactBatches());
                const Points mapped=proposal;
                for(float fraction:{1.f,.5f,.25f,.125f})
                {
                    if(fraction<1.f)
                    {
                        for(size_t i=0;i<proposal.size();++i)proposal[i]=positions[i]+(mapped[i]-positions[i])*fraction;
                        // A smaller blend can cross a different contact even
                        // when the full mapped endpoint has already passed.
                        guarded=m_layeredCloth.ConstrainProposal(proposal,positions,1.5f,motionStart,ContactBatches());
                    }
                    if(!m_layeredCloth.PreservesStrain(initial,positions,proposal)){++strainRejected;continue;}
                    refit(proposal);
                    auto candidate=measure(proposal,&raw);
                    measureSelf(proposal,candidate);
                    candidate.reversed=reversedSides(proposal);
                    bool valid=candidate.newClear<=current.newClear && candidate.reversed<=current.reversed &&
                        candidate.skinSelf.crossings<=current.skinSelf.crossings &&
                        (!requireClear || (!candidate.total && !candidate.selfTotal));
                    for(unsigned i=0;i<pairs.size();++i)valid &= candidate.crossing[i]<=current.crossing[i];
                    for(unsigned i=0;i<fabric.size();++i)valid &= candidate.self[i].crossings<=current.self[i].crossings;
                    if(!valid)++topologyRejected;
                    if(valid)
                    {
                        candidate.bodyError=bodyError(proposal,&posteriorDepth);
                        valid=candidate.bodyError<=priorBody+1.e-10;
                        for(size_t i=0;i<priorDepth.size() && valid;++i)
                            valid=posteriorDepth[i]<=max(gap,priorDepth[i]+.0001f);
                        if(!valid)++bodyRejected;
                    }
                    if(valid)
                    {
                        current=std::move(candidate);positions=std::move(proposal);accepted=true;acceptedFraction=fraction;break;
                    }
                    refit(positions);
                }
                if(!accepted || guarded.clippedParticles)physicalHint=requested;
                if(trace)CryLogAlways("[CryClothSourceGuard] seq=%u retained=%u clipped=%u passes=%u correctionNew=%u unrelated=%u",
                    seq,unsigned(guarded.retained),guarded.clippedParticles,guarded.passes,
                    guarded.audit.correctionIntroduced.Total(),guarded.audit.unrelatedCorrection.Total());
            }
            if(trace && m_physicalCloth.Attempted())
            {
                const auto& stats=m_physicalCloth.Stats();
                CryLogAlways("[CryClothIPC] seq=%u status=%u renderAccepted=%u renderFraction=%.3f strainRejected=%u topologyRejected=%u bodyRejected=%u physicalVertices=%u physicalFaces=%u strain=%.6f substeps=%u iterations=%u xpbdSteps=%u ccdLimits=%u strainLimits=%u cross=%u->%u self=%u->%u",
                    seq,stats.solver.status,unsigned(accepted),acceptedFraction,strainRejected,topologyRejected,bodyRejected,stats.physicalVertices,stats.physicalFaces,stats.solver.maxStretch,
                    stats.solver.substeps,stats.solver.iterations,stats.solver.xpbdSteps,stats.solver.ccdLimits,stats.solver.strainLimits,beforeCross,current.total,beforeSelf,current.selfTotal);
            }
            return accepted;
        };

        // Clean authored assets use the persistent physical solver directly.
        // Reconstructed render assets keep the fitted animation target and
        // pass the same triangle-level quality check at the end of this update.
        if(m_physicalCloth.Attempted() && !m_physicalCloth.Stats().reconstructed && tryPhysical(true))
        {
            if(trace)CryLogAlways("[StudioClothQA] seq=%u vertices=%u raw=%u sequential=%u final=%u newClear=%u reversed=%u self=%u->%u",
                seq,unsigned(positions.size()),raw.total,sequentialTotal,current.total,current.newClear,current.reversed,raw.selfTotal,current.selfTotal);
            publishFeedback();return;
        }

        // Minimize the length of actual intersection contours. For a known
        // layer incident side project the descent into its allowed half-space;
        // for a folded panel there is no globally valid outward direction.
        auto appendContour=[&](const Contacts::Triangle& a,const Contacts::Triangle& b,
                               const Contacts::Face& f,const Contacts::Face& g,const Vec3& direction,
                               const std::vector<unsigned>& mapping,bool fixedSecond,std::vector<Impulse>& impulses)
        {
            const auto contour=FindContour(a,b);
            if(contour.length<1.e-6f)return;
            Vec3 gradients[2][3]={{Vec3(ZERO),Vec3(ZERO),Vec3(ZERO)},
                {Vec3(ZERO),Vec3(ZERO),Vec3(ZERO)}};
            for(unsigned e=0;e<2;++e)
            {
                const auto& end=contour.ends[e];
                const unsigned side=end.side,next=(end.edge+1)%3;
                const auto& edge=side?b:a;
                const auto& face=side?a:b;
                const Vec3 tangent=(contour.ends[1-e].hit.point-end.hit.point)/contour.length;
                const Vec3 axis=(edge[next]-edge[end.edge]).GetNormalizedSafe();
                const float denominator=axis.Dot(end.hit.normal);
                if(fabsf(denominator)<.025f)continue;
                const Vec3 faceMove=end.hit.normal*clamp_tpl(tangent.Dot(axis)/denominator,-8.f,8.f);
                const Vec3 edgeMove=tangent-faceMove;
                const auto bary=Contacts::TriangleWeights(face,end.hit.point);
                gradients[side][end.edge]+=edgeMove*(1.f-end.hit.time);
                gradients[side][next]+=edgeMove*end.hit.time;
                for(unsigned k=0;k<3;++k)gradients[1-side][k]+=faceMove*bary[k];
            }
            float greatest=1.f;
            for(unsigned side=0;side<2;++side)
                for(unsigned k=0;k<3;++k)
                {
                    Vec3& move=gradients[side][k];
                    const Vec3 outward=side?-direction:direction;
                    move-=outward*min(0.f,move.Dot(outward));
                    move*=side && fixedSecond?0.f:vertexMass[mapping[(side?g:f)[k]]];
                    greatest=max(greatest,move.GetLength());
                }
            const float step=max(gap,min(.012f,contour.length*.5f))/greatest;
            for(unsigned k=0;k<3;++k)
            {
                if(gradients[0][k].GetLengthSquared()>1.e-14f)
                    impulses.push_back({mapping[f[k]],gradients[0][k]*step});
                if(gradients[1][k].GetLengthSquared()>1.e-14f)
                    impulses.push_back({mapping[g[k]],gradients[1][k]*step});
            }
        };

        auto gather=[&](const Points& source,unsigned only,bool untangle=false,
                        std::vector<std::vector<unsigned>>* islands=nullptr)
        {
            Points delta(source.size(),Vec3(ZERO));
            std::vector<float> weights(source.size(),0.f);
            std::vector<unsigned> connected;
            if(islands)connected.assign(source.size(),~0u);
            auto findIsland=[&](unsigned v)
            {
                while(connected[v]!=v){connected[v]=connected[connected[v]];v=connected[v];}
                return v;
            };
            for(unsigned i=0;i<pairs.size();++i)
            {
                if((only!=~0u && only!=i) || !current.crossing[i])continue;
                const auto& pair=pairs[i];
                std::vector<std::vector<Impulse>> impulses(pair.outer->faces.size());
                using ContactParticles=std::array<unsigned,6>;
                std::vector<std::vector<ContactParticles>> connections;
                if(islands)connections.resize(pair.outer->faces.size());
                ContactBatches()(pair.outer->faces.size(),[&](size_t begin,size_t end)
                {
                    for(size_t j=begin;j<end;++j)
                    {
                        const auto& f=pair.outer->faces[j];
                        const Vec3 test[3]={source[f[0]],source[f[1]],source[f[2]]};
                        pair.inner->surface.VisitCrossings(test,&f,[&](const Contacts::Contact& hit)
                        {
                            const auto& g=hit.face;
                            const bool fixedSkin=pair.inner->role==1 && !pair.outer->sewnToSkin;
                            if(islands)connections[j].push_back({particles[f[0]],particles[f[1]],particles[f[2]],
                                particles[g[0]],particles[g[1]],particles[g[2]]});
                            const auto a=triangle(source,f),b=triangle(source,g);
                            Vec3 direction;float depth;
                            if(!Contacts::TriangleSeparation(a,b,direction,depth))return;
                            if(pair.inner->role==1)
                            {
                                // Skin defines the exterior half space.
                                if(direction.Dot(hit.normal)<.25f)direction=hit.normal;
                            }
                            else
                            {
                                // If these panels were separate in the posed
                                // input, transport them back to that side.
                                // Nearest points after an intersection cannot
                                // distinguish the incident and exit sides.
                                const auto beforeA=triangle(initial,f),beforeB=triangle(initial,g);
                                if(!Contacts::TrianglesCross(beforeA,beforeB))
                                {
                                    const auto closest=Contacts::ClosestTrianglePair(beforeA,beforeB,.09f*.09f);
                                    if(closest.difference.GetLengthSquared()>1.e-10f)
                                    {
                                        const Vec3 incident=closest.difference.GetNormalizedSafe();
                                        const float alignment=incident.Dot(direction);
                                        if(alignment<.5f)direction=alignment<-.5f?-direction:incident;
                                    }
                                }
                            }
                            if(untangle)
                            {
                                // Intersection contour minimization (Volino &
                                // Magnenat-Thalmann 2006; oriented extension
                                // Ye & Zhao 2012). Differentiate the actual cut
                                // endpoints rather than repeatedly moving all
                                // vertices to the smallest separating plane.
                                const bool joined=pair.inner->role==1 && pair.outer->sewnToSkin;
                                appendContour(a,b,f,g,joined?Vec3(ZERO):direction,particles,fixedSkin,impulses[j]);
                                return;
                            }
                            const Vec3 origin=a[0];
                            float outerMin=0.f,innerMax=-1.e10f,outerMass=0.f,innerMass=0.f;
                            float lower=-1.e10f,upper=1.e10f;
                            for(unsigned k=0;k<3;++k)
                            {
                                const float x=(a[k]-origin).Dot(direction),y=(b[k]-origin).Dot(direction);
                                outerMin=min(outerMin,x);innerMax=max(innerMax,y);
                                const float wa=mass[particles[f[k]]],wb=fixedSkin?0.f:mass[particles[g[k]]];
                                outerMass+=wa;innerMass+=wb;
                                if(wa<=0.f)upper=min(upper,x);
                                if(wb<=0.f)lower=max(lower,y+gap);
                            }
                            const float total=outerMass+innerMass;
                            if(total<=0.f)return;
                            depth=innerMax-outerMin+gap;
                            if(depth<=0.f)return;
                            float plane=outerMin+depth*outerMass/total;
                            if(lower<=upper)plane=clamp_tpl(plane,lower,upper);
                            for(unsigned k=0;k<3;++k)
                            {
                                const unsigned pa=particles[f[k]],pb=particles[g[k]];
                                const float da=plane-(a[k]-origin).Dot(direction),db=(b[k]-origin).Dot(direction)-plane+gap;
                                if(mass[pa]>0.f && da>0.f)impulses[j].push_back({pa,direction*da});
                                if(!fixedSkin && mass[pb]>0.f && db>0.f)impulses[j].push_back({pb,-direction*db});
                            }
                        });
                    }
                });
                for(const auto& list:impulses)for(const auto& impulse:list)
                {
                    const float weight=impulse.delta.GetLengthSquared()+1.e-12f;
                    delta[impulse.particle]+=impulse.delta*weight;weights[impulse.particle]+=weight;
                }
                // Connected intersection regions, inspired by XRTailor's
                // global intersection analysis. Fixed skin vertices never
                // join unrelated regions of mobile cloth.
                if(islands)for(const auto& list:connections)for(const auto& contact:list)
                {
                    unsigned first=~0u;
                    for(unsigned p:contact)if(mass[p]>0.f)
                    {
                        if(connected[p]==~0u)connected[p]=p;
                        if(first==~0u){first=p;continue;}
                        const unsigned a=findIsland(first),b=findIsland(p);
                        connected[max(a,b)]=min(a,b);
                    }
                }
            }
            for(unsigned i=0;i<delta.size();++i)if(weights[i]>0.f)delta[i]/=weights[i];
            if(islands)
            {
                std::map<unsigned,std::vector<unsigned>> groups;
                for(unsigned i=0;i<connected.size();++i)if(connected[i]!=~0u)groups[findIsland(i)].push_back(i);
                islands->clear();
                for(auto& group:groups)islands->push_back(std::move(group.second));
                std::stable_sort(islands->begin(),islands->end(),[](const auto& a,const auto& b){return a.size()>b.size();});
            }
            return delta;
        };

        struct ContactPlane
        {
            Contacts::Face first,second;
            Vec3 normal;
            bool fixedSecond=false;
        };
        // Coupled unilateral constraints on the current supporting vertices.
        // Unlike averaging independent triangle impulses, each constraint sees
        // the displacement left by the previous contacts in the impact region.
        auto solvePlanes=[&](const Points& source,const std::vector<ContactPlane>& constraints,
                             const std::vector<unsigned>& mapping,const std::vector<float>& inverseMass)
        {
            Points move(source.size(),Vec3(ZERO));
            for(unsigned pass=0;pass<10;++pass)
            {
                for(unsigned c=0;c<constraints.size();++c)
                {
                    const auto& contact=constraints[pass%2?constraints.size()-1-c:c];
                    unsigned a=0,b=0;
                    float low=1.e10f,high=-1.e10f;
                    const Vec3 origin=source[contact.first[0]];
                    for(unsigned k=0;k<3;++k)
                    {
                        const unsigned v=contact.first[k],w=contact.second[k];
                        const float x=(source[v]-origin+move[mapping[v]]).Dot(contact.normal);
                        const float y=(source[w]-origin+move[mapping[w]]).Dot(contact.normal);
                        if(x<low){low=x;a=mapping[v];}
                        if(y>high){high=y;b=mapping[w];}
                    }
                    const float depth=gap+high-low;
                    const float wa=inverseMass[a],wb=contact.fixedSecond?0.f:inverseMass[b];
                    const float weight=wa+wb;
                    if(a==b || depth<=0.f || weight<=0.f)continue;
                    const Vec3 correction=contact.normal*(depth*.8f/weight);
                    move[a]+=correction*wa;move[b]-=correction*wb;
                    move[a].ClampLength(.018f);move[b].ClampLength(.018f);
                }
                for(unsigned i=0;i<edges.size();++i)
                {
                    const auto& edge=edges[i];
                    const unsigned a=mapping[edge[0]],b=mapping[edge[1]];
                    const float wa=inverseMass[a],wb=inverseMass[b],weight=wa+wb;
                    if(a==b || weight<=0.f)continue;
                    const Vec3 relative=source[edge[1]]-source[edge[0]]+move[b]-move[a];
                    const float length=relative.GetLength();
                    if(length<1.e-7f || lengths[i]<1.e-7f)continue;
                    const float target=clamp_tpl(length,lengths[i]/stretch[i],lengths[i]*stretch[i]);
                    const Vec3 correction=relative*((length-target)/(length*weight));
                    move[a]+=correction*wa;move[b]-=correction*wb;
                }
            }
            return move;
        };
        auto contactPlanes=[&](const Points& source,unsigned only)
        {
            std::vector<ContactPlane> result;
            for(unsigned i=0;i<pairs.size();++i)
            {
                if((only!=~0u && only!=i) || !current.crossing[i])continue;
                const auto& pair=pairs[i];
                const bool joined=pair.inner->role==1 && pair.outer->sewnToSkin;
                const bool fixedSkin=pair.inner->role==1 && !joined;
                std::vector<std::vector<ContactPlane>> work(pair.outer->faces.size());
                ContactBatches()(work.size(),[&](size_t begin,size_t end)
                {
                    for(size_t j=begin;j<end;++j)
                    {
                        const auto& f=pair.outer->faces[j];
                        const Vec3 test[3]={source[f[0]],source[f[1]],source[f[2]]};
                        pair.inner->surface.VisitCrossings(test,&f,[&](const Contacts::Contact& hit)
                        {
                            const auto& g=hit.face;
                            for(unsigned v:f)for(unsigned w:g)if(particles[v]==particles[w])return;
                            const auto a=triangle(source,f),b=triangle(source,g);
                            Vec3 normal;float depth;
                            if(!Contacts::TriangleSeparation(a,b,normal,depth))return;
                            if(fixedSkin)normal=hit.normal;
                            else
                            {
                                const auto beforeA=triangle(initial,f),beforeB=triangle(initial,g);
                                if(!Contacts::TrianglesCross(beforeA,beforeB))
                                {
                                    const auto closest=Contacts::ClosestTrianglePair(beforeA,beforeB,.09f*.09f);
                                    if(closest.difference.GetLengthSquared()>1.e-10f)
                                    {
                                        const Vec3 incident=closest.difference.GetNormalizedSafe();
                                        if(incident.Dot(normal)<0.f)normal=-normal;
                                    }
                                }
                            }
                            work[j].push_back({f,g,normal,fixedSkin});
                        });
                    }
                });
                for(const auto& contacts:work)result.insert(result.end(),contacts.begin(),contacts.end());
            }
            return result;
        };
        auto selfPlanes=[&](const Points& source,Layer& layer)
        {
            const auto& faces=layer.surface.Faces();
            std::vector<std::vector<ContactPlane>> work(faces.size());
            ContactBatches()(faces.size(),[&](size_t begin,size_t end)
            {
                for(size_t i=begin;i<end;++i)
                {
                    const auto& f=faces[i];const auto a=triangle(source,f);
                    layer.surface.VisitSelfCandidates(unsigned(i),0.f,false,[&](unsigned j)
                    {
                        const auto& g=faces[j];
                        for(unsigned v:f)for(unsigned w:g)if(seams[v]==seams[w])return;
                        const auto b=triangle(source,g);
                        if(!Contacts::TrianglesCross(a,b))return;
                        Vec3 normal;float depth;
                        if(Contacts::TriangleSeparation(a,b,normal,depth))work[i].push_back({f,g,normal});
                    });
                }
            });
            std::vector<ContactPlane> result;
            for(const auto& contacts:work)result.insert(result.end(),contacts.begin(),contacts.end());
            return result;
        };

        auto gatherSelfContour=[&](const Points& source,Layer& layer,std::vector<std::vector<unsigned>>* regions=nullptr)
        {
            const auto& faces=layer.surface.Faces();
            std::vector<unsigned> welded(source.size(),~0u);
            for(unsigned i=0;i<layer.vertices.size();++i)
                welded[layer.vertices[i]]=layer.vertices[layer.weld[i]];
            std::vector<std::vector<Impulse>> work(faces.size());
            std::vector<std::vector<std::array<unsigned,6>>> connections;
            if(regions)connections.resize(faces.size());
            ContactBatches()(faces.size(),[&](size_t begin,size_t end)
            {
                for(size_t i=begin;i<end;++i)
                {
                    const auto& f=faces[i];
                    const auto a=triangle(source,f);
                    layer.surface.VisitSelfCandidates(unsigned(i),0.f,false,[&](unsigned j)
                    {
                        const auto& g=faces[j];
                        for(unsigned v:f)for(unsigned w:g)if(welded[v]==welded[w])return;
                        const auto b=triangle(source,g);
                        if(!Contacts::TrianglesCross(a,b))return;
                        appendContour(a,b,f,g,Vec3(ZERO),seams,false,work[i]);
                        if(regions)connections[i].push_back({seams[f[0]],seams[f[1]],seams[f[2]],seams[g[0]],seams[g[1]],seams[g[2]]});
                    });
                }
            });
            Points delta(source.size(),Vec3(ZERO));
            std::vector<float> weights(source.size(),0.f);
            for(const auto& list:work)for(const auto& impulse:list)
            {
                // Weight the contributions by contact displacement, as in
                // the cross-surface solver, so a deep fold can drive motion.
                const float weight=impulse.delta.GetLengthSquared()+1.e-12f;
                delta[impulse.particle]+=impulse.delta*weight;
                weights[impulse.particle]+=weight;
            }
            for(unsigned i=0;i<delta.size();++i)if(weights[i]>0.f)delta[i]/=weights[i];
            if(regions)
            {
                std::vector<unsigned> connected(source.size(),~0u);
                auto root=[&](unsigned v)
                {while(connected[v]!=v){connected[v]=connected[connected[v]];v=connected[v];}return v;};
                for(const auto& face:connections)for(const auto& contact:face)
                {
                    unsigned first=~0u;
                    for(unsigned p:contact)if(vertexMass[p]>0.f)
                    {
                        if(connected[p]==~0u)connected[p]=p;
                        if(first==~0u){first=p;continue;}
                        const unsigned a=root(first),b=root(p);
                        connected[max(a,b)]=min(a,b);
                    }
                }
                std::map<unsigned,std::vector<unsigned>> groups;
                for(unsigned i=0;i<connected.size();++i)if(connected[i]!=~0u)groups[root(i)].push_back(i);
                regions->clear();
                for(auto& group:groups)regions->push_back(std::move(group.second));
                std::stable_sort(regions->begin(),regions->end(),[](const auto& a,const auto& b){return a.size()>b.size();});
            }
            return delta;
        };

        auto project=[&](const Points& source,const Points& delta,float scale,bool spread,bool selfProjection=false)
        {
            const auto& mapping=selfProjection?seams:particles;
            const auto& inverseMass=selfProjection?vertexMass:mass;
            Points neighbour(delta.size(),Vec3(ZERO));
            std::vector<unsigned> degree(delta.size(),0);
            for(const auto& e:edges)
            {
                const unsigned a=mapping[e[0]],b=mapping[e[1]];
                neighbour[a]+=delta[b];neighbour[b]+=delta[a];++degree[a];++degree[b];
            }
            Points move(delta.size(),Vec3(ZERO));
            for(unsigned i=0;i<move.size();++i)if(inverseMass[i]>0.f)
            {
                move[i]=(delta[i]+(spread && degree[i]?neighbour[i]*(.35f/float(degree[i])):Vec3(ZERO)))*scale;
                move[i].ClampLength(.018f);
            }
            // Bound fabric edge strain without disconnecting sewn particles.
            for(unsigned iteration=0;iteration<3;++iteration)
                for(unsigned i=0;i<edges.size();++i)
                {
                    const auto e=edges[i];const unsigned a=mapping[e[0]],b=mapping[e[1]];
                    const float w=inverseMass[a]+inverseMass[b];
                    const Vec3 edge=source[e[1]]+move[b]-source[e[0]]-move[a];
                    const float length=edge.GetLength(),restLength=lengths[i];
                    if(w<=0.f || min(length,restLength)<1.e-7f)continue;
                    const Vec3 correction=edge*((length-clamp_tpl(length,restLength/stretch[i],restLength*stretch[i]))/(length*w));
                    move[a]+=correction*inverseMass[a];move[b]-=correction*inverseMass[b];
                }
            // The coupled inner-side movement must not bury a panel in skin.
            for(auto* body:layers)if(body->role==1)
                for(auto* layer:fabric)for(unsigned v:layer->vertices)
                {
                    const unsigned p=mapping[v];
                    if(inverseMass[p]<=0.f || move[p].GetLengthSquared()<1.e-14f)continue;
                    Contacts::Contact hit;
                    if(!body->surface.Closest(source[v],move[p].GetLength()+gap,hit))continue;
                    const float side=(source[v]-hit.point).Dot(hit.normal);
                    const float required=min(side,gap)-side-move[p].Dot(hit.normal);
                    if(required>0.f)move[p]+=hit.normal*required;
                }
            const auto limitDisplacement=[&]()
            {
                // The displacement budget belongs to the particle, including
                // all of its sewn copies.
                std::vector<float> factors(move.size(),1.f);
                for(auto* layer:layers)for(unsigned v:layer->vertices)
                {
                    const unsigned p=mapping[v];const Vec3& d=move[p];
                    const float d2=d.GetLengthSquared();if(d2<1.e-14f)continue;
                    const Vec3 old=source[v]-initial[v];
                    const float cap=layer->role==1?.018f:.045f;
                    const float cap2=max(cap*cap,old.GetLengthSquared());
                    if((old+d).GetLengthSquared()<=cap2)continue;
                    const float along=old.Dot(d);
                    const float t=(-along+sqrtf(max(0.f,along*along+d2*(cap2-old.GetLengthSquared()))))/d2;
                    factors[p]=min(factors[p],clamp_tpl(t,0.f,1.f));
                }
                for(unsigned i=0;i<move.size();++i)move[i]*=factors[i];
            };
            limitDisplacement();
            if(selfProjection)
            {
                // Weld-only self repair can slide paired shell faces. Preserve
                // their incident separation instead of forcing their motion
                // to be identical (which can cancel the internal constraint).
                for(auto* layer:fabric)for(unsigned i=0;i<layer->vertices.size();++i)
                {
                    if(layer->weld[i]!=i || layer->projectionWeld[i]==i)continue;
                    const unsigned v=layer->vertices[i],w=layer->vertices[layer->projectionWeld[i]];
                    const unsigned a=mapping[v],b=mapping[w];
                    const float weight=inverseMass[a]+inverseMass[b];
                    const Vec3 previous=source[v]-source[w];
                    const float length=previous.GetLength();
                    if(weight<=0.f || length<1.e-7f)continue;
                    const Vec3 direction=previous/length;
                    const float deficit=-length*.2f-(move[a]-move[b]).Dot(direction);
                    if(deficit<=0.f)continue;
                    const Vec3 shift=direction*(deficit/weight);
                    move[a]+=shift*inverseMass[a];move[b]-=shift*inverseMass[b];
                }
                limitDisplacement();
            }
            positions=source;
            for(auto* layer:layers)for(unsigned v:layer->vertices)
                positions[v]=source[v]+move[mapping[v]];
        };

        auto evaluate=[&](bool selfOnly,unsigned focus)
        {
            auto candidate=measure(positions,&raw);
            if(candidate.total>current.total || candidate.introduced>current.introduced || candidate.newClear>current.newClear)return false;
            if(focus!=~0u && (candidate.crossing[focus]>current.crossing[focus] ||
                (candidate.crossing[focus]==current.crossing[focus] && candidate.pairError[focus]+1.e-10>=current.pairError[focus])))return false;
            candidate.reversed=reversedSides(positions);
            if(candidate.reversed>current.reversed)return false;
            if(!selfOnly && candidate.total==current.total && candidate.introduced==current.introduced &&
                candidate.newClear==current.newClear && candidate.reversed==current.reversed &&
                candidate.crossingError+1.e-10>=current.crossingError)return false;
            if(selfOnly && candidate.total==current.total && candidate.crossingError>current.crossingError+1.e-10)return false;
            // Preserve cleared pairs, and avoid transferring a newly
            // introduced contact to another garment pair.
            for(unsigned i=0;i<pairs.size();++i)
                if((!current.crossing[i] && candidate.crossing[i]) ||
                   candidate.crossing[i]>(focus!=~0u?current.crossing[i]:max(raw.crossing[i],current.crossing[i])))return false;
            candidate.bodyError=bodyError(positions);
            if(candidate.bodyError>current.bodyError+bodyTolerance)return false;
            measureSelf(positions,candidate);
            if(candidate.skinSelf.crossings>current.skinSelf.crossings)return false;
            if(candidate.selfTotal+candidate.total>current.selfTotal+current.total)return false;
            for(unsigned i=0;i<candidate.self.size();++i)
                if(candidate.self[i].crossings>(selfOnly?current.self[i].crossings:selfBudget[i]))return false;
            if(selfOnly && (candidate.selfTotal>current.selfTotal || (candidate.selfTotal==current.selfTotal &&
                candidate.selfError+1.e-10>=current.selfError)))return false;
            current=std::move(candidate);return true;
        };
        auto accept=[&](const Points& source,const Points& delta,bool selfOnly=false,bool spread=true,bool selfProjection=false,unsigned focus=~0u)
        {
            for(float scale:{1.f,.5f,.25f,.125f})
            {
                if(preview && scale<.5f)break;
                project(source,delta,scale,spread,selfProjection);
                refit(positions);
                if(evaluate(selfOnly,focus))return true;
            }
            positions=source;refit(positions);return false;
        };
        auto smooth=[&](const Points& source,const Points& delta,unsigned resolution=0)
        {
            Points result(delta.size(),Vec3(ZERO));
            std::vector<unsigned> counts(delta.size(),0);
            Points proposal=source;
            for(auto* layer:fabric)
            {
                for(unsigned v:layer->vertices)proposal[v]=source[v]+delta[particles[v]];
                layer->SmoothFit(proposal,source,vertexMass,resolution,true);
                for(unsigned v:layer->vertices)if(vertexMass[v]>0.f)
                {
                    const unsigned p=particles[v];
                    result[p]+=proposal[v]-source[v];++counts[p];
                }
            }
            for(unsigned i=0;i<result.size();++i)if(counts[i])
                result[i]=(result[i]/float(counts[i])+delta[i])*.5f;
            return result;
        };
        auto selfDelta=[&](const Points& source,Layer& layer,Points& delta)
        {
            Points proposal=source;
            const auto stats=layer.SolveSelf(proposal,vertexMass,nullptr,gap,.012f,4);
            delta.assign(source.size(),Vec3(ZERO));
            if(stats.maxCorrection<1.e-7f)return false;
            std::vector<unsigned> counts(source.size(),0);
            for(unsigned v:layer.vertices)if(vertexMass[v]>0.f)
            {
                const unsigned p=seams[v];
                delta[p]+=proposal[v]-source[v];++counts[p];
            }
            for(unsigned p=0;p<delta.size();++p)if(counts[p])delta[p]/=float(counts[p]);
            return true;
        };
        auto incidentDelta=[&](const Points& source)
        {
            Points delta(source.size(),Vec3(ZERO));
            for(unsigned pass=0;pass<5;++pass)for(const auto& contact:incident)
            {
                const unsigned p=particles[contact.vertex];
                const auto& f=contact.face;
                const Contacts::Face ids={particles[f[0]],particles[f[1]],particles[f[2]]};
                if(p==ids[0] || p==ids[1] || p==ids[2])continue;
                const Contacts::Triangle a={source[f[0]]+delta[ids[0]],source[f[1]]+delta[ids[1]],source[f[2]]+delta[ids[2]]};
                Vec3 normal;
                if(!Contacts::TriangleNormal(a[0],a[1],a[2],normal))continue;
                const Vec3 point=source[contact.vertex]+delta[p];
                const float distance=(point-a[0]).Dot(normal);
                if(distance*contact.orientation>=-gap*.05f)continue;
                const Vec3 closest=point-normal*distance;
                if(!Contacts::InsideTriangle(closest,a[0],a[1],a[2],normal))continue;
                auto bary=Contacts::TriangleWeights(a,closest);
                for(unsigned i=1;i<3;++i)for(unsigned j=0;j<i;++j)if(ids[i]==ids[j])
                {bary[j]+=bary[i];bary[i]=0.f;break;}
                float weight=mass[p];
                for(unsigned i=0;i<3;++i)weight+=mass[ids[i]]*bary[i]*bary[i];
                if(weight<=0.f)continue;
                const Vec3 correction=normal*((gap*.25f-distance*contact.orientation)*contact.orientation/weight);
                delta[p]+=correction*mass[p];delta[p].ClampLength(.012f);
                for(unsigned i=0;i<3;++i)
                {delta[ids[i]]-=correction*(mass[ids[i]]*bary[i]);delta[ids[i]].ClampLength(.012f);}
            }
            return delta;
        };
        unsigned triedContour=0,acceptedContour=0,triedIslands=0,acceptedIslands=0;
        unsigned triedPlanes=0,acceptedPlanes=0,triedIncident=0,acceptedIncident=0;
        for(unsigned pass=0;pass<(preview?1u:10u) && (current.total || current.reversed);++pass)
        {
            const Points source=positions;
            if(current.reversed)
            {
                ++triedIncident;
                if(accept(source,incidentDelta(source),false,false)){++acceptedIncident;continue;}
            }
            if(!current.total)break;
            Points delta=gather(source,~0u);
            if(accept(source,delta))continue;
            if(preview)break;
            Points coherent=smooth(source,delta);
            if(accept(source,coherent))continue;
            ++triedPlanes;
            delta=solvePlanes(source,contactPlanes(source,~0u),particles,mass);
            if(accept(source,delta,false,false))
            {++acceptedPlanes;continue;}
            delta=gather(source,~0u,true);
            ++triedContour;
            if(accept(source,delta)){++acceptedContour;continue;}
            // Competing contact directions may cancel. Resolve the largest
            // induced pairs as blocks, measured against the complete system.
            std::vector<unsigned> order;
            for(unsigned i=0;i<pairs.size();++i)if(current.crossing[i])order.push_back(i);
            const auto priority=[&](unsigned i)
            {
                const unsigned count=current.crossing[i];
                return count+(count>raw.crossing[i]?count-raw.crossing[i]:0u);
            };
            std::stable_sort(order.begin(),order.end(),[&](unsigned a,unsigned b){return priority(a)>priority(b);});
            bool improved=false;
            for(unsigned i:order)
            {
                delta=gather(source,i);
                if(accept(source,delta)){improved=true;break;}
            }
            if(!improved)
            {
                std::vector<std::vector<unsigned>> islands;
                delta=gather(source,~0u,true,&islands);
                if(islands.size()>1)
                {
                    const unsigned attempts=min(8u,unsigned(islands.size()));
                    for(unsigned i=0;i<attempts;++i)
                    {
                        Points local(delta.size(),Vec3(ZERO));
                        for(unsigned p:islands[i])local[p]=delta[p];
                        ++triedIslands;
                        if(accept(source,local)){++acceptedIslands;improved=true;break;}
                    }
                }
            }
            if(!improved)break;
        }

        // The remaining contacts in an already intersecting cloth pair can
        // form a coherent impact region with opposing local gradients. Fit
        // the whole patch along a common separating direction and transfer
        // the displacement through the surrounding fabric before validation.
        // This works on layers which were already intersecting in the posed
        // input, as well as on initially separate layers.
        unsigned triedRegions=0,acceptedRegions=0;
        for(unsigned pass=0;!preview && pass<4;++pass)
        {
            bool improved=false;
            for(unsigned i=0;i<pairs.size();++i)
            {
                const auto& pair=pairs[i];
                if(pair.inner->role==1 || !current.crossing[i])continue;
                const Points source=positions;
                const auto constraints=contactPlanes(source,i);
                std::vector<std::vector<unsigned>> regions;
                const Points impulses=gather(source,i,false,&regions);
                std::vector<unsigned char> outer(source.size(),0),inRegion(source.size(),0);
                for(unsigned v:pair.outer->vertices)outer[particles[v]]=1;
                bool accepted=false;
                for(unsigned k=0;k<min(8u,unsigned(regions.size())) && !accepted;++k)
                {
                    const auto& region=regions[k];
                    Vec3 mean=ZERO,center=ZERO,dominant=ZERO;
                    unsigned count=0;
                    for(unsigned p:region)
                    {
                        const Vec3 move=outer[p]?impulses[p]:-impulses[p];
                        mean+=move;
                        if(move.GetLengthSquared()>dominant.GetLengthSquared())dominant=move;
                        if(outer[p]){center+=source[p];++count;}
                    }
                    if(!count || dominant.GetLengthSquared()<1.e-14f)continue;
                    center/=float(count);
                    for(unsigned p:region)inRegion[p]=1;
                    const Vec3 contactNormal=mean.GetNormalizedSafe(dominant.GetNormalizedSafe());
                    Vec3 bodyNormal=contactNormal;
                    for(const auto* body:layers)if(body->role==1)
                    {
                        Contacts::Contact hit;
                        if(body->surface.Closest(center,.12f,hit)){bodyNormal=hit.normal;break;}
                    }
                    for(unsigned direction=0;direction<2 && !accepted;++direction)
                    {
                        if(direction && contactNormal.Dot(bodyNormal)>.98f)continue;
                        const Vec3 axis=direction?bodyNormal:contactNormal;
                        float depth=0.f;
                        for(const auto& contact:constraints)
                        {
                            bool active=false;
                            for(unsigned v:contact.first)if(inRegion[particles[v]]){active=true;break;}
                            if(!active)continue;
                            float low=1.e10f,high=-1.e10f;
                            for(unsigned v:contact.first)low=min(low,(source[v]-center).Dot(axis));
                            for(unsigned v:contact.second)high=max(high,(source[v]-center).Dot(axis));
                            depth=max(depth,gap+high-low);
                        }
                        if(depth<=0.f)continue;
                        const Vec3 displacement=axis*min(.018f,depth);
                        for(unsigned variant=0;variant<2 && !accepted;++variant)
                        {
                            Points delta(source.size(),Vec3(ZERO));
                            for(unsigned p:region)
                                delta[p]=outer[p]?displacement*(variant?.6f:1.f):variant?-displacement*.4f:Vec3(ZERO);
                            ++triedRegions;
                            if(accept(source,smooth(source,delta,1),false,false,false,i))
                            {++acceptedRegions;accepted=improved=true;}
                        }
                    }
                    for(unsigned p:region)inRegion[p]=0;
                }
            }
            if(!improved)break;
        }

        // Collision constraints can recreate a fold in a panel which already
        // finished its own fitting pass. As in a cloth solver's post-step
        // self-intersection pass, resolve such folds against the final set of
        // neighbouring surfaces. This path also runs when cross-layer contact
        // is already zero, without letting the correction trade self contacts
        // for penetration into any other surface.
        const unsigned selfBeforePost=current.selfTotal;
        unsigned triedSelf=0,acceptedSelf=0;
        for(unsigned pass=0;!preview && pass<6 && current.selfTotal;++pass)
        {
            bool improved=false;
            std::vector<unsigned> order;
            for(unsigned i=0;i<fabric.size();++i)if(current.self[i].crossings)order.push_back(i);
            std::stable_sort(order.begin(),order.end(),[&](unsigned a,unsigned b)
            {return current.self[a].crossings>current.self[b].crossings;});
            for(unsigned i:order)
            {
                const Points source=positions;
                Points delta;
                ++triedSelf;
                delta=solvePlanes(source,selfPlanes(source,*fabric[i]),seams,vertexMass);
                bool accepted=accept(source,delta,true,false,true);
                if(!accepted)accepted=selfDelta(source,*fabric[i],delta) &&
                    (accept(source,delta,true,false,true) || accept(source,delta,true,true,true));
                if(!accepted)
                {
                    std::vector<std::vector<unsigned>> regions;
                    delta=gatherSelfContour(source,*fabric[i],&regions);
                    accepted=accept(source,delta,true,false,true) || accept(source,delta,true,true,true);
                    if(!accepted)
                        for(unsigned island=0;island<min(8u,unsigned(regions.size())) && !accepted;++island)
                        {
                            Points region(delta.size(),Vec3(ZERO));
                            for(unsigned p:regions[island])region[p]=delta[p];
                            accepted=accept(source,region,true,true,true);
                        }
                }
                if(accepted){++acceptedSelf;improved=true;}
            }
            if(!improved)break;
        }

        // A local separating plane cannot classify a whole trapped panel.
        // Use signed constraints from the topological cut and the relative
        // gradient of complete open contours after the ordinary contact pass.
        // Intermediate corrections still use the same exact acceptance test.
        unsigned triedCut=0,acceptedCut=0,triedGlobal=0,acceptedGlobal=0,triedClip=0,acceptedClip=0;
        if(!preview)
        {
            bool allowClipping=false;
            // If a uniform step is rejected by a different surface, retain
            // the valid part of the correction and taper it around that
            // secondary contact. Re-evaluate the complete system before
            // publishing any locally shortened step.
            auto acceptRegion=[&](const Points& source,const Points& delta,bool selfOnly,bool spread,bool selfProjection,unsigned focus)
            {
                if(accept(source,delta,selfOnly,spread,selfProjection,focus))return true;
                if(!allowClipping || triedClip>=48)return false;
                ++triedClip;
                const auto& mapping=selfProjection?seams:particles;
                const auto& inverseMass=selfProjection?vertexMass:mass;
                std::vector<float> fraction(delta.size(),1.f);
                for(unsigned iteration=0;iteration<5;++iteration)
                {
                    Points clipped(delta.size(),Vec3(ZERO));
                    for(unsigned p=0;p<delta.size();++p)clipped[p]=delta[p]*fraction[p];
                    project(source,clipped,1.f,spread,selfProjection);
                    refit(positions);
                    if(evaluate(selfOnly,focus)){++acceptedClip;return true;}
                    const Measure trial=measure(positions,&raw);
                    std::vector<unsigned char> blocked(delta.size(),0);
                    bool changed=false;
                    auto block=[&](unsigned v)
                    {
                        const unsigned p=mapping[v];
                        if(inverseMass[p]>0.f && fraction[p]>0.f && (positions[v]-source[v]).GetLengthSquared()>1.e-14f)
                        {blocked[p]=1;changed=true;}
                    };
                    for(unsigned i=0;i<pairs.size();++i)
                    {
                        if(i==focus || (trial.crossing[i]<=current.crossing[i] &&
                           (!selfOnly || trial.pairError[i]<=current.pairError[i]+1.e-10)))continue;
                        const auto& pair=pairs[i];
                        for(const auto& f:pair.outer->surface.Faces())
                        {
                            const auto a=triangle(positions,f);
                            const Vec3 test[3]={a[0],a[1],a[2]};
                            pair.inner->surface.VisitCrossings(test,&f,[&](const Contacts::Contact& hit)
                            {
                                const auto b=triangle(positions,hit.face);
                                const auto fromA=triangle(source,f),fromB=triangle(source,hit.face);
                                bool worsened=!Contacts::TrianglesCross(fromA,fromB);
                                if(!worsened && selfOnly && trial.pairError[i]>current.pairError[i]+1.e-10)
                                    worsened=FindContour(a,b).length>FindContour(fromA,fromB).length+1.e-6f;
                                if(!worsened)return;
                                for(unsigned v:f)block(v);
                                for(unsigned v:hit.face)block(v);
                            });
                        }
                    }
                    if(!changed)break;
                    for(unsigned p=0;p<fraction.size();++p)if(blocked[p])fraction[p]=0.f;
                    for(unsigned sweep=0;sweep<5;++sweep)for(const auto& edge:edges)
                    {
                        const unsigned a=mapping[edge[0]],b=mapping[edge[1]];
                        if(a==b)continue;
                        const float displacement=max(delta[a].GetLength(),delta[b].GetLength());
                        const float length=(source[edge[1]]-source[edge[0]]).GetLength();
                        const float increment=clamp_tpl(length/max(gap,displacement)*.65f,.03f,.5f);
                        fraction[a]=min(fraction[a],fraction[b]+increment);
                        fraction[b]=min(fraction[b],fraction[a]+increment);
                    }
                }
                positions=source;
                refit(positions);
                return false;
            };

            auto solveSigned=[&](const Points& source,const std::vector<SignedClothContact>& contacts,
                                 const std::vector<unsigned>& mapping,const std::vector<float>& inverseMass)
            {
                struct SkinLimit {Vec3 normal=ZERO;float side=0.f;bool valid=false;};
                struct Constraint
                {
                    std::array<unsigned,4> particles{};
                    std::array<float,4> coefficients{};
                    Vec3 normal;
                    float deficit;
                    unsigned count=0;
                };
                Points move(source.size(),Vec3(ZERO));
                std::vector<SkinLimit> limits(source.size());
                std::vector<unsigned char> needed(source.size(),0);
                std::vector<Constraint> active;
                auto append=[&](const SignedClothContact& contact)
                {
                    Constraint constraint;
                    constraint.normal=contact.normal;
                    const auto face=triangle(source,contact.face);
                    const Vec3 closest=Contacts::InterpolateTriangle(face,contact.bary);
                    constraint.deficit=contact.clearance-(source[contact.point]-closest).Dot(contact.normal);
                    auto add=[&](unsigned v,float coefficient)
                    {
                        const unsigned p=mapping[v];
                        for(unsigned k=0;k<constraint.count;++k)if(constraint.particles[k]==p)
                        {constraint.coefficients[k]+=coefficient;return;}
                        constraint.particles[constraint.count]=p;
                        constraint.coefficients[constraint.count++]=coefficient;
                    };
                    add(contact.point,1.f);
                    for(unsigned k=0;k<3;++k)add(contact.face[k],-contact.bary[k]);
                    for(unsigned k=0;k<constraint.count;++k)needed[constraint.particles[k]]=1;
                    active.push_back(constraint);
                };
                for(const auto& contact:contacts)append(contact);

                // Preserve reliable incident sides of initially separate
                // layers within the active region while repairing the cut.
                const auto affected=needed;
                for(const auto& ref:incident)
                {
                    bool touches=affected[mapping[ref.vertex]]!=0;
                    for(unsigned v:ref.face)touches|=affected[mapping[v]]!=0;
                    if(!touches)continue;
                    const auto face=triangle(source,ref.face);
                    Vec3 normal;
                    if(!Contacts::TriangleNormal(face[0],face[1],face[2],normal))continue;
                    const float side=(source[ref.vertex]-face[0]).Dot(normal);
                    const float distance=side*ref.orientation;
                    if(distance>.025f || distance<0.f)continue;
                    const Vec3 closest=source[ref.vertex]-normal*side;
                    if(!Contacts::InsideTriangle(closest,face[0],face[1],face[2],normal))continue;
                    append({ref.vertex,ref.face,Contacts::TriangleWeights(face,closest),normal*ref.orientation,min(gap,distance)});
                }
                for(auto* body:layers)if(body->role==1)
                    ContactBatches()(needed.size(),[&](size_t begin,size_t end)
                    {
                        for(size_t p=begin;p<end;++p)if(needed[p] && inverseMass[p]>0.f && !skinVertex[p])
                        {
                            Contacts::Contact hit;
                            if(body->surface.Closest(source[p],.055f,hit))
                                limits[p]={hit.normal,(source[p]-hit.point).Dot(hit.normal),true};
                        }
                    });

                // Remove only the inadmissible component of the contact
                // response. A particle against skin can still slide along
                // it, or let the other side of a constraint carry the load.
                const auto response=[&](unsigned p,const Vec3& direction,float depth)
                {
                    Vec3 feasible=direction;
                    const auto& limit=limits[p];
                    if(limit.valid)
                    {
                        const float into=-feasible.Dot(limit.normal);
                        if(into>0.f)
                        {
                            const float room=max(0.f,limit.side+move[p].Dot(limit.normal)-gap);
                            feasible+=limit.normal*(into*(1.f-clamp_tpl(room/max(gap,depth*into),0.f,1.f)));
                        }
                    }
                    const Vec3 previous=source[p]-initial[p]+move[p];
                    const float length=previous.GetLength(),cap=skinVertex[p]?.018f:.045f;
                    if(length>cap*.8f)
                    {
                        const Vec3 radial=previous/length;
                        const float outward=feasible.Dot(radial);
                        if(outward>0.f)
                            feasible-=radial*(outward*(1.f-clamp_tpl(max(0.f,cap-length)/max(gap,depth*outward),0.f,1.f)));
                    }
                    return feasible*inverseMass[p];
                };
                for(unsigned pass=0;pass<12;++pass)
                {
                    for(unsigned i=0;i<active.size();++i)
                    {
                        const auto& contact=active[pass%2?active.size()-1-i:i];
                        float depth=contact.deficit;
                        for(unsigned k=0;k<contact.count;++k)
                            depth-=move[contact.particles[k]].Dot(contact.normal)*contact.coefficients[k];
                        if(depth<=0.f)continue;
                        float weight=0.f;
                        Vec3 gradients[4];
                        for(unsigned k=0;k<contact.count;++k)
                        {
                            const Vec3 direction=contact.normal*contact.coefficients[k];
                            gradients[k]=response(contact.particles[k],direction,depth);
                            weight+=gradients[k].Dot(direction);
                        }
                        if(weight<1.e-8f)continue;
                        const float lambda=depth*.85f/weight;
                        for(unsigned k=0;k<contact.count;++k)
                        {
                            Vec3& offset=move[contact.particles[k]];
                            offset+=gradients[k]*lambda;
                            offset.ClampLength(.018f);
                        }
                    }
                    for(unsigned i=0;i<edges.size();++i)
                    {
                        const auto& e=edges[i];
                        const unsigned a=mapping[e[0]],b=mapping[e[1]];
                        const float wa=inverseMass[a],wb=inverseMass[b],weight=wa+wb;
                        if(a==b || weight<=0.f)continue;
                        const Vec3 relative=source[e[1]]-source[e[0]]+move[b]-move[a];
                        const float length=relative.GetLength();
                        if(length<1.e-7f || lengths[i]<1.e-7f)continue;
                        const float target=clamp_tpl(length,lengths[i]/stretch[i],lengths[i]*stretch[i]);
                        const Vec3 correction=relative*((length-target)/(length*weight));
                        move[a]+=correction*wa;
                        move[b]-=correction*wb;
                    }
                }
                return move;
            };

            // For a deeply trapped region, solve the same signed contacts
            // directly on the existing continuous garment fit field. This
            // shares load across the tessellated panel before projection,
            // instead of smoothing a collection of independent impulses.
            auto solvePatchGrid=[&](const Points& source,const std::vector<SignedClothContact>& contacts,unsigned resolution)
            {
                struct Sample
                {
                    std::array<unsigned,8> nodes{};
                    std::array<float,8> weights{};
                    bool valid=false;
                };
                struct Constraint
                {
                    std::vector<std::pair<unsigned,float>> coefficients;
                    Vec3 normal;
                    float deficit;
                };
                std::vector<Sample> samples(source.size());
                std::vector<float> nodeMass;
                for(auto* layer:fabric)
                {
                    const auto& grid=layer->fitGrid[resolution];
                    const unsigned offset=unsigned(nodeMass.size());
                    nodeMass.resize(offset+grid.nodes,layer->sewnToSkin?.15f:1.f);
                    for(unsigned i=0;i<layer->vertices.size();++i)
                    {
                        const unsigned p=particles[layer->vertices[i]];
                        if(samples[p].valid || mass[p]<=0.f || skinVertex[p])continue;
                        auto& sample=samples[p];
                        sample.valid=true;
                        const auto& stencil=grid.stencils[layer->weld[i]];
                        for(unsigned k=0;k<8;++k)
                        {
                            sample.nodes[k]=offset+stencil.node[k];
                            sample.weights[k]=stencil.weight[k];
                        }
                    }
                }
                std::vector<Constraint> active;
                auto add=[&](std::map<unsigned,float>& coefficients,unsigned vertex,float factor)
                {
                    const auto& sample=samples[particles[vertex]];
                    if(!sample.valid)return;
                    for(unsigned k=0;k<8;++k)if(sample.weights[k]>1.e-5f)
                        coefficients[sample.nodes[k]]+=factor*sample.weights[k];
                };
                auto append=[&](const std::map<unsigned,float>& coefficients,const Vec3& normal,float deficit)
                {
                    Constraint constraint;
                    constraint.normal=normal;
                    constraint.deficit=deficit;
                    for(const auto& entry:coefficients)if(fabsf(entry.second)>1.e-6f)
                        constraint.coefficients.push_back(entry);
                    if(!constraint.coefficients.empty())active.push_back(std::move(constraint));
                };
                for(const auto& contact:contacts)
                {
                    std::map<unsigned,float> coefficients;
                    add(coefficients,contact.point,1.f);
                    for(unsigned k=0;k<3;++k)add(coefficients,contact.face[k],-contact.bary[k]);
                    const Vec3 closest=Contacts::InterpolateTriangle(triangle(source,contact.face),contact.bary);
                    append(coefficients,contact.normal,contact.clearance-(source[contact.point]-closest).Dot(contact.normal));
                }
                std::vector<unsigned char> needed(nodeMass.size(),0);
                for(const auto& contact:active)for(const auto& weight:contact.coefficients)needed[weight.first]=1;
                for(auto* layer:fabric)for(unsigned v:layer->vertices)
                {
                    const unsigned p=particles[v];
                    const auto& sample=samples[p];
                    if(!sample.valid || p!=v)continue;
                    bool affected=false;
                    for(unsigned k=0;k<8;++k)if(sample.weights[k]>1.e-5f && needed[sample.nodes[k]])affected=true;
                    if(!affected)continue;
                    for(auto* body:layers)if(body->role==1)
                    {
                        Contacts::Contact hit;
                        if(!body->surface.Closest(source[v],.035f,hit))continue;
                        const float side=(source[v]-hit.point).Dot(hit.normal);
                        std::map<unsigned,float> coefficients;
                        add(coefficients,v,1.f);
                        append(coefficients,hit.normal,min(gap,side)-side);
                    }
                }
                Points nodes(nodeMass.size(),Vec3(ZERO));
                for(unsigned pass=0;pass<30;++pass)
                {
                    for(unsigned i=0;i<active.size();++i)
                    {
                        const auto& contact=active[pass%2?active.size()-1-i:i];
                        float deficit=contact.deficit,denominator=0.f;
                        for(const auto& weight:contact.coefficients)
                        {
                            deficit-=weight.second*nodes[weight.first].Dot(contact.normal);
                            denominator+=weight.second*weight.second*nodeMass[weight.first];
                        }
                        if(deficit<=0.f || denominator<1.e-8f)continue;
                        const float lambda=deficit*.75f/denominator;
                        for(const auto& weight:contact.coefficients)
                        {
                            Vec3& offset=nodes[weight.first];
                            offset+=contact.normal*(lambda*weight.second*nodeMass[weight.first]);
                            offset.ClampLength(.025f);
                        }
                    }
                    for(auto& offset:nodes)offset*=.995f;
                }
                Points delta(source.size(),Vec3(ZERO));
                for(unsigned p=0;p<samples.size();++p)if(samples[p].valid)
                    for(unsigned k=0;k<8;++k)delta[p]+=nodes[samples[p].nodes[k]]*samples[p].weights[k];
                return delta;
            };

            auto tryCut=[&](const Points& source,Layer& first,Layer& second,
                            const std::vector<ClothIntersection>& intersections,unsigned focus,bool self)
            {
                const auto& mapping=self?seams:particles;
                const auto& inverseMass=self?vertexMass:mass;
                const auto groups=ClothCutConstraints(source,first,second,intersections,seams,mapping,gap);
                if(groups.empty())return false;
                std::vector<SignedClothContact> combined;
                for(const auto& group:groups)combined.insert(combined.end(),group.begin(),group.end());
                ++triedCut;
                auto apply=[&](const std::vector<SignedClothContact>& constraints,const std::vector<float>& weights)
                {
                    const Points delta=solveSigned(source,constraints,mapping,weights);
                    return acceptRegion(source,delta,self,false,self,focus) ||
                        (!self && acceptRegion(source,smooth(source,delta,0),false,false,false,focus));
                };
                if(!self)
                {
                    for(unsigned resolution=0;resolution<2;++resolution)
                    {
                        if(acceptRegion(source,solvePatchGrid(source,combined,resolution),false,false,false,focus))
                        {++acceptedCut;return true;}
                        for(unsigned i=0;i<min(6u,unsigned(groups.size()));++i)
                            if(acceptRegion(source,solvePatchGrid(source,groups[i],resolution),false,false,false,focus))
                            {++acceptedCut;return true;}
                    }
                }
                if(!self && second.sewnToSkin)
                {
                    // Sewn inner material should preferentially retain its
                    // body attachment when there is room in the outer layer.
                    auto weights=inverseMass;
                    for(unsigned v:second.vertices)if(mapping[v]==v)weights[v]*=.05f;
                    if(apply(combined,weights)){++acceptedCut;return true;}
                }
                if(apply(combined,inverseMass)){++acceptedCut;return true;}
                for(unsigned i=0;i<min(8u,unsigned(groups.size()));++i)
                    if(apply(groups[i],inverseMass)){++acceptedCut;return true;}
                return false;
            };

            auto tryContour=[&](const Points& source,const std::vector<ClothIntersection>& intersections,unsigned focus,bool self)
            {
                const auto& mapping=self?seams:particles;
                const auto& inverseMass=self?vertexMass:mass;
                ++triedGlobal;
                for(bool local:{false,true})
                {
                    const auto correction=ClothContourDirections(source,intersections,seams,mapping,inverseMass,gap,local);
                    if(correction.groups.empty())continue;
                    if(acceptRegion(source,correction.combined,self,true,self,focus) ||
                       acceptRegion(source,correction.combined,self,false,self,focus))
                    {++acceptedGlobal;return true;}
                    for(unsigned i=0;i<min(8u,unsigned(correction.groups.size()));++i)
                    {
                        Points delta(source.size(),Vec3(ZERO));
                        for(const auto& impulse:correction.groups[i].impulses)delta[impulse.particle]=impulse.delta;
                        if(acceptRegion(source,delta,self,true,self,focus)){++acceptedGlobal;return true;}
                    }
                }
                return false;
            };

            auto resolveResidual=[&](unsigned crossPasses,unsigned selfPasses,unsigned segmentBudget)
            {
                // Complete inter-layer cuts before the last self-contact pass.
                // A candidate for one pair is measured against every other pair,
                // including the body and formerly disjoint layers.
                for(unsigned pass=0;pass<crossPasses;++pass)
                {
                    bool improved=false;
                    for(unsigned i=0;i<pairs.size();++i)
                    {
                        const auto& pair=pairs[i];
                        if(pair.inner->role==1 || !current.crossing[i])continue;
                        const Points source=positions;
                        const auto intersections=CollectClothIntersections(source,*pair.outer,*pair.inner,seams);
                        if(intersections.empty())continue;
                        if(tryCut(source,*pair.outer,*pair.inner,intersections,i,false) ||
                           tryContour(source,intersections,i,false))improved=true;
                    }
                    if(!improved)break;
                }

                // Budget by processed intersection segments, so the high-quality
                // path can persist with a small tangled patch without unbounded
                // retries on a highly intersecting imported mesh.
                for(unsigned i=0;i<fabric.size();++i)
                {
                    unsigned processed=0;
                    for(unsigned pass=0;pass<selfPasses && processed<segmentBudget && current.self[i].crossings;++pass)
                    {
                        const Points source=positions;
                        const auto intersections=CollectClothIntersections(source,*fabric[i],*fabric[i],seams);
                        if(intersections.empty())break;
                        processed+=unsigned(intersections.size());
                        bool repaired=false;
                        if(pass%8==0)repaired=tryCut(source,*fabric[i],*fabric[i],intersections,~0u,true);
                        if(!repaired)repaired=tryContour(source,intersections,~0u,true);
                        if(!repaired && pass%8!=0)
                            repaired=tryCut(source,*fabric[i],*fabric[i],intersections,~0u,true);
                        if(!repaired)break;
                    }
                }
            };
            resolveResidual(12,40,24000);
            allowClipping=true;
            resolveResidual(4,8,12000);
        }

        if(!physicalAdvanced)tryPhysical(false);

        // The authored-asset fitter also handles existing source defects.
        // Preserve that result as the runtime solver's acceptance baseline.
        // Its raw-vs-fitted contact differences remain visible in the audit.
        Points fittedEntry;

        // The shared engine solver performs simultaneous local contact
        // correction on the visible triangles, including safe portions of
        // a mapped physical proposal. Pass it the imported layer topology,
        // with the existing compatibility path's acceptance criteria.
        if(current.total || current.selfTotal || motionStart)
        {
            Points beforeLayered=positions;
            const unsigned beforeCross=current.total,beforeSelf=current.selfTotal;
            std::vector<float> priorDepth,posteriorDepth;
            double priorBody=0.;
            bool priorBodyMeasured=false;
            Contacts::LayeredClothSettings settings;
            settings.clearance=gap;
            settings.passes=preview?1u:4u;
            settings.maxPatches=preview?12u:0u;
            // The compatibility fitter and the render refinement have their
            // own histories. Only consecutive animated poses can reuse a
            // previous refinement as a warm start, in the same local space.
            if(physicalHint.empty() && timeStep>0.f && m_previous.size()==positions.size() &&
               m_fittingPrevious.size()==positions.size() && ConsecutiveSurfaceMotion(m_fittingPrevious,positions))
            {
                physicalHint=positions;
                for(unsigned v:movable)physicalHint[v]+=m_previous[v]-m_fittingPrevious[v];
            }
            unsigned externalStrain=0,externalIncident=0,externalLayers=0,externalSelf=0,externalBody=0;
            const auto accept=[&](const Points& before,const Points& proposal)
            {
                const float quantileFloor=settings.prioritizeAnimationContacts?1.03f:1.f;
                if(!m_layeredCloth.PreservesStrain(initial,before,proposal,1.5f,quantileFloor)){++externalStrain;return false;}
                if(!priorBodyMeasured)
                {
                    refit(beforeLayered);
                    priorBody=bodyError(beforeLayered,&priorDepth);
                    priorBodyMeasured=true;
                }
                refit(proposal);
                auto candidate=measure(proposal,&raw);measureSelf(proposal,candidate);
                candidate.reversed=reversedSides(proposal);
                if(candidate.newClear>current.newClear || candidate.reversed>current.reversed){++externalIncident;return false;}
                if(candidate.skinSelf.crossings>current.skinSelf.crossings){++externalSelf;return false;}
                for(unsigned i=0;i<pairs.size();++i)if(candidate.crossing[i]>current.crossing[i]){++externalLayers;return false;}
                for(unsigned i=0;i<fabric.size();++i)if(candidate.self[i].crossings>current.self[i].crossings){++externalSelf;return false;}
                candidate.bodyError=bodyError(proposal,&posteriorDepth);
                if(candidate.bodyError>priorBody+1.e-10){++externalBody;return false;}
                for(size_t i=0;i<priorDepth.size();++i)if(posteriorDepth[i]>max(gap,priorDepth[i]+.0001f)){++externalBody;return false;}
                current=std::move(candidate);
                return true;
            };
            // Complete the original authored-drape refinement first. Its
            // result is the reference for the new runtime contact solver,
            // whose source-aware constraint must not undo existing fitting.
            const auto legacy=m_layeredCloth.Apply(positions,initial,vertexMass,settings,ContactBatches(),
                physicalHint.empty()?nullptr:&physicalHint,accept);
            if(legacy.accepted)fittingHistory=beforeLayered;
            if(trace)fittedEntry=positions;
            beforeLayered=positions;
            priorBodyMeasured=false;
            settings.prioritizeAnimationContacts=true;
            const auto stats=m_layeredCloth.Apply(positions,initial,vertexMass,settings,ContactBatches(),nullptr,accept,motionStart);
            refit(positions);
            if(trace)CryLogAlways("[CryLayeredCloth] seq=%u patches=%u/%u mapped=%u rolledBack=%u self=%u->%u layers=%u->%u skin=%u->%u cross=%u->%u renderSelf=%u->%u correctionMM=%.3f strainBlocked=%u bodyBlocked=%u topologyBlocked=%u tunnelBlocked=%u",
                seq,stats.accepted,stats.patches,stats.mappedAccepted,stats.rolledBack,stats.selfBefore,stats.selfAfter,
                stats.layersBefore,stats.layersAfter,stats.bodyBefore,stats.bodyAfter,
                beforeCross,current.total,beforeSelf,current.selfTotal,stats.maxCorrection*1000.f,
                stats.strainBlocked,stats.bodyBlocked,stats.topologyBlocked,stats.tunnelBlocked);
            if(trace && stats.rolledBack)CryLogAlways("[CryLayeredClothGuard] seq=%u strain=%u incident=%u layer=%u self=%u body=%u",
                seq,externalStrain,externalIncident,externalLayers,externalSelf,externalBody);
        }

        if(preview)
        {
            // Sequential fitting, body repair and layered projection are
            // proposals against the same skinned frame. Publish only a
            // jointly certified surface, including the skin correction.
            const Points requested=positions;
            GuardPreview(positions,initial,previewMotionStart,seq,trace);
            refit(positions);current=measure(positions,&raw);measureSelf(positions,current);
            current.reversed=reversedSides(positions);

            // Recover useful contact correction from the certified pose
            // with the engine's bounded, material-space patch solver. A
            // rejected refinement cannot undo an earlier admissible fix.
            if(m_previewValid && (current.total || current.selfTotal || previewMotionStart))
            {
                const Points accepted=positions;
                const Measure acceptedMeasure=current;
                Contacts::LayeredClothSettings recovery;
                recovery.clearance=gap;
                recovery.maxStretch=1.10f;
                recovery.maxStep=.003f;
                recovery.maxPatches=48u;
                recovery.passes=2u;
                recovery.prioritizeAnimationContacts=true;
                const auto repair=m_layeredCloth.Apply(positions,initial,vertexMass,recovery,ContactBatches(),&requested,
                    Contacts::AcceptClothContactCandidate{},previewMotionStart);
                bool retained=false;
                if(repair.accepted)
                {
                    const auto checked=GuardPreview(positions,initial,previewMotionStart,seq,trace);
                    refit(positions);
                    auto candidate=measure(positions,&raw);measureSelf(positions,candidate);
                    candidate.reversed=reversedSides(positions);
                    retained=checked.verified && candidate.reversed<=acceptedMeasure.reversed &&
                        candidate.skinSelf.crossings<=acceptedMeasure.skinSelf.crossings &&
                        candidate.crossingError+candidate.selfError<=acceptedMeasure.crossingError+acceptedMeasure.selfError+1.e-10;
                    for(unsigned i=0;i<pairs.size();++i)retained &= candidate.crossing[i]<=acceptedMeasure.crossing[i];
                    for(unsigned i=0;i<fabric.size();++i)retained &= candidate.self[i].crossings<=acceptedMeasure.self[i].crossings;
                    if(retained)current=std::move(candidate);
                    else {positions=accepted;refit(positions);m_previewValid=true;}
                }
                if(trace)CryLogAlways("[CryAdaptiveClothRecovery] seq=%u patches=%u/%u retained=%u crossings=%u->%u self=%u->%u",
                    seq,repair.accepted,repair.patches,unsigned(retained),acceptedMeasure.total,current.total,acceptedMeasure.selfTotal,current.selfTotal);
            }
            fittingHistory=positions;
            if(feedback && !joinedSkin)
            {
                feedback[0].selfBefore=feedback[0].selfAfter=0;
                feedback[0].correctionMM=0.f;
                for(auto* layer:layers)if(layer->role==1)
                {
                    feedback[0].selfBefore+=layer->SelfMeasure(initial).crossings;
                    feedback[0].selfAfter+=layer->SelfMeasure(positions).crossings;
                    for(unsigned v:layer->vertices)feedback[0].correctionMM=max(feedback[0].correctionMM,1000.f*(positions[v]-initial[v]).GetLength());
                }
            }
        }

        if(trace)
        {
            if(fittedEntry.empty())fittedEntry=positions;
            const auto rawContacts=m_layeredCloth.Audit(initial,nullptr,motionStart,ContactBatches());
            const auto fittedContacts=m_layeredCloth.Audit(fittedEntry,&initial,motionStart,ContactBatches());
            const auto finalContacts=m_layeredCloth.Audit(positions,&fittedEntry,motionStart,ContactBatches());
            CryLogAlways("[CryClothSourceAudit] seq=%u authored=%u/%u/%u animationNew=%u/%u/%u fittedNew=%u/%u/%u finalNew=%u/%u/%u aggravated=%u->%u swept=%u->%u fitNew=%u fitUnrelated=%u solverNew=%u adjacentSource=%u solverUnrelated=%u",
                seq,rawContacts.authored.self,rawContacts.authored.layers,rawContacts.authored.body,
                rawContacts.introduced.self,rawContacts.introduced.layers,rawContacts.introduced.body,
                fittedContacts.introduced.self,fittedContacts.introduced.layers,fittedContacts.introduced.body,
                finalContacts.introduced.self,finalContacts.introduced.layers,finalContacts.introduced.body,
                rawContacts.aggravated.Total(),finalContacts.aggravated.Total(),rawContacts.swept.Total(),finalContacts.swept.Total(),
                fittedContacts.correctionIntroduced.Total(),fittedContacts.unrelatedCorrection.Total(),
                finalContacts.correctionIntroduced.Total(),finalContacts.adjacentSource.Total(),finalContacts.unrelatedCorrection.Total());
        }

        if(trace)CryLogAlways("[StudioClothQA] seq=%u vertices=%u raw=%u sequential=%u final=%u newClear=%u reversed=%u incident=%u/%u planes=%u/%u contour=%u/%u islands=%u/%u regions=%u/%u postSelf=%u/%u self=%u->%u",
            seq,unsigned(positions.size()),raw.total,sequentialTotal,current.total,current.newClear,current.reversed,
            acceptedIncident,triedIncident,acceptedPlanes,triedPlanes,acceptedContour,triedContour,acceptedIslands,triedIslands,acceptedRegions,triedRegions,acceptedSelf,triedSelf,selfBeforePost,current.selfTotal);
        if(trace && !preview)CryLogAlways("[StudioClothRegions] seq=%u cut=%u/%u connectedContour=%u/%u clipped=%u/%u",
            seq,acceptedCut,triedCut,acceptedGlobal,triedGlobal,acceptedClip,triedClip);

        publishFeedback();
    }
public:
    void ResetHistory(){m_previous.clear();m_fittingPrevious.clear();ResetPreview();m_physicalCloth.ResetHistory();}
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
        chunk.uv.reserve(indices.size()/3);
        for(unsigned k=0;k<indices.size();k+=3)
        {
            chunk.faces.push_back({corners[indices[k]].index,corners[indices[k+1]].index,corners[indices[k+2]].index});
            std::array<Vec2,3> uv;
            for(unsigned i=0;i<3;++i)uv[i]=Vec2(corners[indices[k+i]].u,corners[indices[k+i]].v);
            chunk.uv.push_back(uv);
        }
        layer.chunks.push_back(std::move(chunk));
    }

    static void BuildCharts(Layer& layer,const std::vector<std::array<Vec2,3>>& uv,
                            const std::vector<uint32_t>& slots,uint32_t& nextChart)
    {
        // A renderer may split a material into several draw pages, or
        // duplicate corners for its vertex format. Use source indices and
        // UV coordinates to retain the same chart across those boundaries.
        std::vector<uint32_t> roots(layer.faces.size());std::iota(roots.begin(),roots.end(),0u);
        const auto find=[&](uint32_t face)
        {
            while(roots[face]!=face){roots[face]=roots[roots[face]];face=roots[face];}
            return face;
        };
        std::map<std::tuple<uint32_t,uint32_t,double,double,int>,uint32_t> corners;
        std::map<Contacts::Edge,uint32_t> edgeFaces;
        for(uint32_t face=0;face<layer.faces.size();++face)
        {
            const auto& t=uv[face];
            const double area=(double(t[1].x)-t[0].x)*(double(t[2].y)-t[0].y)-(double(t[1].y)-t[0].y)*(double(t[2].x)-t[0].x);
            const int parity=(area>0.)-(area<0.);
            uint32_t ids[3];
            for(unsigned k=0;k<3;++k)
            {
                auto entry=corners.emplace(std::make_tuple(slots[face],layer.faces[face][k],
                    std::round(double(t[k].x)*1.e7),std::round(double(t[k].y)*1.e7),parity),uint32_t(corners.size()));
                ids[k]=entry.first->second;
            }
            for(unsigned k=0;k<3;++k)
            {
                const auto a=ids[k],b=ids[(k+1)%3];
                auto entry=edgeFaces.emplace(Contacts::Edge{min(a,b),max(a,b)},face);
                if(!entry.second)
                {
                    const auto x=find(face),y=find(entry.first->second);
                    roots[max(x,y)]=min(x,y);
                }
            }
        }
        std::map<uint32_t,uint32_t> chartIds;
        for(uint32_t face=0;face<layer.faces.size();++face)
        {
            auto entry=chartIds.emplace(find(face),nextChart);
            if(entry.second)++nextChart;
            layer.charts.push_back(entry.first->second);
        }
    }

    template<class Vertex>
    bool RestBodySurface(const std::vector<Vertex>& rest,Contacts::TriangleSurface& body) const
    {
        std::vector<Contacts::Face> faces;
        for(const auto& item:m_layers)if(item.second.role==1)
            for(const auto& chunk:item.second.chunks)faces.insert(faces.end(),chunk.faces.begin(),chunk.faces.end());
        Points points(rest.size());
        for(size_t i=0;i<rest.size();++i)points[i]=rest[i].p;
        return body.SetTopology(unsigned(points.size()),faces) && body.Refit(points);
    }

    template<class Material,class Vertex>
    bool Prepare(const std::vector<Material>& materials,const std::vector<Vertex>& rest,
                 const ClothColliderGeometry& colliders=ClothColliderGeometry{})
    {
        std::vector<unsigned char> visible(materials.size());
        for(unsigned i=0;i<materials.size();++i)visible[i]=materials[i].show>.5f;
        if(m_ready && visible==m_visible && colliders.Valid()==m_explicitClothBody)return false;
        m_visible=visible;m_ready=true;m_explicitClothBody=colliders.Valid();
        m_previous.clear();m_fittingPrevious.clear();ResetPreview();
        uint32_t nextChart=1;
        for(auto& kv:m_layers)
        {
            auto& layer=kv.second;
            layer.sewnToSkin=false;
            layer.faces.clear();
            layer.charts.clear();
            std::vector<std::array<Vec2,3>> texcoords;
            std::vector<uint32_t> chartSlots;
            for(const auto& chunk:layer.chunks)
            {
                // The physical body may have an authored Nodraw region.
                // Visibility of a garment or hair group is respected.
                if(layer.role!=1 && !visible[chunk.slot])continue;
                layer.faces.insert(layer.faces.end(),chunk.faces.begin(),chunk.faces.end());
                if(layer.role>=2 && layer.role<=4)
                {
                    texcoords.insert(texcoords.end(),chunk.uv.begin(),chunk.uv.end());
                    chartSlots.insert(chartSlots.end(),chunk.faces.size(),chunk.slot);
                }
            }
            if(layer.role>=2 && layer.role<=4)BuildCharts(layer,texcoords,chartSlots,nextChart);
            else layer.charts.assign(layer.faces.size(),0);
            layer.surface.SetTopology(unsigned(rest.size()),layer.faces);
            if(layer.role>=2 && layer.role<=4)layer.fittingSurface.SetTopology(unsigned(rest.size()),layer.faces);
            layer.vertices.clear();
            for(const auto& f:layer.faces)
                for(unsigned v:f)layer.vertices.push_back(v);
            std::sort(layer.vertices.begin(),layer.vertices.end());
            layer.vertices.erase(std::unique(layer.vertices.begin(),layer.vertices.end()),layer.vertices.end());
            if(layer.role!=5)layer.PrepareSelf(rest);
        }
        // A material boundary may be a seam of the *same* surface. Detect
        // this from shared topological edges, not material names or proximity.
        // A sewn material boundary can participate in the coupled correction
        // with bounded skin movement, including the shared vertices. Keep the
        // ordinary one-sided fitting and pinned skin for separate garments.
        std::vector<Contacts::Edge> skinEdges;
        for(const auto& kv:m_layers)if(kv.second.role==1)
            for(const auto& face:kv.second.faces)for(unsigned i=0;i<3;++i)
                skinEdges.push_back({min(face[i],face[(i+1)%3]),max(face[i],face[(i+1)%3])});
        std::sort(skinEdges.begin(),skinEdges.end());
        skinEdges.erase(std::unique(skinEdges.begin(),skinEdges.end()),skinEdges.end());
        for(auto& kv:m_layers)
        {
            auto& layer=kv.second;
            if(layer.role<2 || layer.role>4)continue;
            layer.sewnToSkin=std::any_of(layer.faces.begin(),layer.faces.end(),[&](const auto& face)
            {
                for(unsigned i=0;i<3;++i)
                    if(std::binary_search(skinEdges.begin(),skinEdges.end(),
                        Contacts::Edge{min(face[i],face[(i+1)%3]),max(face[i],face[(i+1)%3])}))return true;
                return false;
            });
        }
        Points bind(rest.size());
        for(unsigned i=0;i<rest.size();++i)bind[i]=rest[i].p;
        std::vector<Contacts::Face> clothFaces;
        std::vector<uint32_t> clothGroups;
        std::vector<uint32_t> previewGroups;
        std::vector<uint32_t> clothCharts;
        std::vector<uint32> seams(bind.size());std::iota(seams.begin(),seams.end(),0u);
        const auto seamRoot=[&](uint32 v)
        {
            while(seams[v]!=v){seams[v]=seams[seams[v]];v=seams[v];}
            return v;
        };
        for(const auto& kv:m_layers)
        {
            const auto& layer=kv.second;
            if(layer.role<1 || layer.role>4)continue;
            clothFaces.insert(clothFaces.end(),layer.faces.begin(),layer.faces.end());
            clothGroups.insert(clothGroups.end(),layer.faces.size(),layer.role==1?0u:kv.first);
            previewGroups.insert(previewGroups.end(),layer.faces.size(),kv.first);
            clothCharts.insert(clothCharts.end(),layer.charts.begin(),layer.charts.end());
            for(unsigned i=0;i<layer.vertices.size();++i)
            {
                const uint32 a=seamRoot(layer.vertices[i]),b=seamRoot(layer.vertices[layer.weld[i]]);
                seams[max(a,b)]=min(a,b);
            }
        }
        for(uint32 i=0;i<seams.size();++i)seams[i]=seamRoot(i);
        // The adaptive publication guard owns the actual visible material
        // groups, including skin/skin contacts and skin edges. Its linked
        // particles conserve authored backing separation during rollback.
        auto linked=seams;
        const auto linkedRoot=[&](uint32 v)
        {
            while(linked[v]!=v){linked[v]=linked[linked[v]];v=linked[v];}
            return v;
        };
        for(const auto& item:m_layers)
        {
            const auto& layer=item.second;
            if(layer.role<2 || layer.role>4)continue;
            for(unsigned i=0;i<layer.vertices.size();++i)
            {
                const uint32 a=linkedRoot(layer.vertices[i]),b=linkedRoot(layer.vertices[layer.projectionWeld[i]]);
                linked[max(a,b)]=min(a,b);
            }
        }
        for(uint32 i=0;i<linked.size();++i)linked[i]=linkedRoot(i);
        m_layeredCloth.SetTopology(bind,clothFaces,clothGroups,seams);
        m_adaptiveGuard.SetTopology(bind,clothFaces,previewGroups,seams,linked);
        m_physicalCloth.SetTopology(bind,clothFaces,clothGroups,clothCharts,colliders);
        return true;
    }

    template<class Vertex,class Material>
    void Apply(std::vector<Vertex>& deformed,const std::vector<Vertex>& rest,
               const std::vector<Material>& materials,unsigned seq,float clearance,
               bool enabled,bool reset,bool auditOnly,bool preview,ContactTelemetry* feedback,
               const Points& authoredFit,bool trace,float timeStep=0.f,const ClothColliderGeometry& physicalColliders=ClothColliderGeometry{})
    {
        if(feedback)for(unsigned i=0;i<4;++i)feedback[i]={};
        if(!enabled || m_layers.empty())
        {
            if(!m_previous.empty())m_physicalCloth.ResetHistory();
            m_previous.clear();m_fittingPrevious.clear();ResetPreview();
            return;
        }
        reset |= Prepare(materials,rest,physicalColliders);
        if(reset)
        {
            if(!m_previous.empty())m_physicalCloth.ResetHistory();
            m_previous.clear();m_fittingPrevious.clear();ResetPreview();
        }
        Points positions(deformed.size());
        for(unsigned i=0;i<positions.size();++i)positions[i]=deformed[i].p;
        const Points initial=positions;
        if(!preview || auditOnly)ResetPreview();
        // Adaptive fitting is a geometric correction of the current
        // skinned target. An identical target can reuse its certified
        // body/fabric pose; the hair simulation keeps advancing normally.
        const bool reusePreview=preview && !auditOnly && m_previewValid && m_previous.size()==positions.size() &&
            clearance==m_previewClearance && m_previewInput==initial && m_previewFit==authoredFit &&
            (!feedback || m_previewFeedbackValid);
        if(reusePreview)
        {
            if(feedback)for(unsigned slot=0;slot<3;++slot){feedback[slot]=m_previewFeedback[slot];feedback[slot].seq=seq;}
            if(trace)CryLogAlways("[CryAdaptiveClothGuard] seq=%u verified=1 reused=1",seq);
        }
        std::vector<float> mass(positions.size(),0.f);
        std::vector<unsigned char> fixed(positions.size(),0);
        std::vector<Layer*> colliders;
        const bool continuous=m_previous.size()==positions.size();
        Points fittingHistory;
        bool coupled=reusePreview;
        unsigned protectedPairs=0,rejectedFitting=0,clippedFitting=0;
        for(auto& kv:m_layers)
        {
            auto& layer=kv.second;
            if(layer.faces.empty())continue;
            const unsigned role=layer.role;
            if(reusePreview && role>=1 && role<=4)
            {
                for(unsigned v:layer.vertices){positions[v]=m_previous[v];fixed[v]=1;}
                layer.propagatedFit.clear();
                if(layer.surface.Refit(positions,continuous,reset))colliders.push_back(&layer);
                continue;
            }
            if(role==5 && !coupled && !auditOnly)
            {
                RefineClothing(positions,initial,.00015f+.00045f*clearance,preview,feedback,seq,trace,timeStep,physicalColliders,fittingHistory);
                coupled=true;
            }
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
            if(continuous && role!=5 && m_fittingPrevious.size()==positions.size())previous=&m_fittingPrevious;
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
                // The inner-to-outer fitting order is only an initial guess
                // for the coupled cloth solve. In particular, a body contact
                // must not push an inner panel through an outer one that has
                // yet to be fitted. Keep the posed contact budget of those
                // surfaces too, without overwriting their animation history.
                struct FutureContact { const Layer* layer; unsigned limit; };
                std::vector<FutureContact> future;
                std::vector<IncidentSide> incident;
                if(fabric && !auditOnly)
                {
                    layer.fittingSurface.Refit(beforeLayer);
                    for(unsigned i=0;i<tested.size();++i)
                        if(tested[i]->role!=1 && !crossLimits[i])
                        {
                            CaptureIncidentSides(tested[i]->surface,beforeLayer,layer.vertices,maximum+gap,true,incident);
                            CaptureIncidentSides(layer.fittingSurface,beforeLayer,tested[i]->vertices,maximum+gap,false,incident);
                        }
                    for(auto next=m_layers.upper_bound(kv.first);next!=m_layers.end();++next)
                    {
                        auto& outer=next->second;
                        if(outer.role==5 || outer.faces.empty())continue;
                        AABB outerBounds(AABB::RESET);
                        for(unsigned v:outer.vertices)outerBounds.Add(beforeLayer[v]);
                        if(!layer.fittingSurface.Overlaps(outerBounds,2.f*maximum+gap))continue;
                        const unsigned count=Contacts::Repair::CountCrossings(layer.fittingSurface,
                            beforeLayer,outer.faces,{},true,ContactBatches());
                        future.push_back({&outer,count});
                        if(!count)
                        {
                            ++protectedPairs;
                            outer.fittingSurface.Refit(beforeLayer);
                            CaptureIncidentSides(outer.fittingSurface,beforeLayer,layer.vertices,maximum+gap,true,incident);
                            CaptureIncidentSides(layer.fittingSurface,beforeLayer,outer.vertices,maximum+gap,false,incident);
                        }
                    }
                }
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
                auto checkFuture=[&](const Points& points,std::vector<unsigned char>* blocked)
                {
                    bool valid=true;
                    for(const auto& side:incident)if(ReversedIncidentSide(side,points,gap))
                    {
                        valid=false;
                        if(!blocked)return false;
                        if(side.movingVertex)
                        {
                            if(projectionMass[side.vertex]>0.f)(*blocked)[particles[side.vertex]]=1;
                        }
                        else for(unsigned v:side.face)if(projectionMass[v]>0.f)(*blocked)[particles[v]]=1;
                    }
                    if(future.empty())return valid;
                    layer.fittingSurface.Refit(points);
                    for(const auto& contact:future)
                    {
                        if(!blocked)
                        {
                            std::atomic<unsigned> count{0};
                            ContactBatches()(contact.layer->faces.size(),[&](size_t begin,size_t end)
                            {
                                for(size_t i=begin;i<end && count.load(std::memory_order_relaxed)<=contact.limit;++i)
                                {
                                    const auto& f=contact.layer->faces[i];
                                    const Vec3 tri[3]={points[f[0]],points[f[1]],points[f[2]]};
                                    layer.fittingSurface.VisitCrossings(tri,&f,[&](const Contacts::Contact&)
                                    {count.fetch_add(1,std::memory_order_relaxed);});
                                }
                            });
                            if(count.load(std::memory_order_relaxed)>contact.limit)return false;
                            continue;
                        }
                        std::vector<std::vector<Contacts::Face>> hits(contact.layer->faces.size());
                        ContactBatches()(hits.size(),[&](size_t begin,size_t end)
                        {
                            for(size_t i=begin;i<end;++i)
                            {
                                const auto& f=contact.layer->faces[i];
                                const Vec3 tri[3]={points[f[0]],points[f[1]],points[f[2]]};
                                layer.fittingSurface.VisitCrossings(tri,&f,[&](const Contacts::Contact& hit)
                                {hits[i].push_back(hit.face);});
                            }
                        });
                        unsigned count=0;
                        for(const auto& list:hits)count+=unsigned(list.size());
                        if(count<=contact.limit)continue;
                        valid=false;
                        for(const auto& list:hits)for(const auto& face:list)for(unsigned v:face)
                            if(projectionMass[v]>0.f)(*blocked)[particles[v]]=1;
                    }
                    return valid;
                };
                auto preserveFuture=[&]()
                {
                    if(checkFuture(positions,nullptr))return true;
                    ++rejectedFitting;
                    const Points proposed=positions;
                    std::vector<float> fraction(positions.size(),1.f);
                    // A failed global step can contain a large valid region.
                    // Limit the step only in the crossing impact zone, then
                    // propagate a taper across sewn fabric edges. Each round
                    // rechecks the actual triangle geometry under the same
                    // outer-surface contact budget.
                    for(unsigned iteration=0;iteration<(preview?2u:6u);++iteration)
                    {
                        std::vector<unsigned char> blocked(positions.size(),0);
                        if(checkFuture(positions,&blocked)){++clippedFitting;return true;}
                        bool changed=false;
                        for(unsigned v:layer.vertices)
                        {
                            const unsigned p=particles[v];
                            if(blocked[p] && fraction[p]>0.f){fraction[p]=0.f;changed=true;}
                        }
                        if(!changed)break;
                        for(unsigned sweep=0;sweep<5;++sweep)
                            for(const auto& edge:layer.fabricEdges)
                            {
                                const unsigned v=layer.vertices[edge[0]],w=layer.vertices[edge[1]];
                                const unsigned a=particles[v],b=particles[w];
                                if(a==b)continue;
                                const float displacement=max((proposed[v]-best[v]).GetLength(),(proposed[w]-best[w]).GetLength());
                                const float length=(best[v]-best[w]).GetLength();
                                const float increment=clamp_tpl(length/max(gap,displacement)*.65f,.03f,.5f);
                                fraction[a]=min(fraction[a],fraction[b]+increment);
                                fraction[b]=min(fraction[b],fraction[a]+increment);
                            }
                        for(unsigned v:layer.vertices)
                            positions[v]=best[v]+(proposed[v]-best[v])*fraction[particles[v]];
                    }
                    if(checkFuture(positions,nullptr)){++clippedFitting;return true;}
                    positions=proposed;return false;
                };
                auto accept=[&](bool allowEqual)
                {
                    clampDisplacement();
                    if(!preserveFuture())return false;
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
                        // Swept contact is valuable during continuous
                        // animation, but a timeline edit may carry a contact
                        // from an entirely different elbow or sleeve pose.
                        // Compare the discrete candidate from the same fit
                        // against the swept candidate using the same budgets.
                        if(previous && !preview && bestCross)
                        {
                            positions=initialFit;
                            crossPass(false,false);
                            acceptExternal(initialFit);
                            positions=best;
                        }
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
        if(!coupled && !auditOnly)
            RefineClothing(positions,initial,.00015f+.00045f*clearance,preview,feedback,seq,trace,timeStep,physicalColliders,fittingHistory);
        if(preview && !auditOnly && m_previewValid)
        {
            m_previewInput=initial;m_previewFit=authoredFit;m_previewClearance=clearance;
            m_previewFeedbackValid=feedback!=nullptr;
            if(feedback)for(unsigned slot=0;slot<3;++slot)m_previewFeedback[slot]=feedback[slot];
            if(reusePreview)fittingHistory=positions;
        }
        if(trace && !auditOnly && protectedPairs)
            CryLogAlways("[StudioClothQA] seq=%u protectedFuture=%u rejectedFitting=%u clippedFitting=%u",seq,protectedPairs,rejectedFitting,clippedFitting);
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
        // Hair sees the final refined cloth in this frame; the legacy cloth
        // fit's swept tests in the next frame start from its own last fit.
        // Feeding the later render-only edits back into that initial guess
        // can change the accepted contacts of an unrelated extreme pose.
        m_fittingPrevious=std::move(fittingHistory);
        if(!m_fittingPrevious.empty())
            for(auto& item:m_layers)
                if(item.second.role!=5 && !item.second.faces.empty())item.second.surface.Refit(m_fittingPrevious);
        m_previous=std::move(positions);
    }
};
}
