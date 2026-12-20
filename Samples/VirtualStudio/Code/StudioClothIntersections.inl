    // Included in ImportedSurfaceContacts: reconstruct the actual cut graph
    // on the welded garment topology before choosing a detangling constraint.
    // The graph uses edge/face identities, not the proximity of two points in
    // a folded pose. Unrelated nearby folds must remain separate contours.
    struct ClothIntersection
    {
        std::array<Contacts::Face,2> faces;
        IntersectionContour contour;
    };

    static Contacts::Triangle ClothTriangle(const Points& points,const Contacts::Face& face)
    {
        return {points[face[0]],points[face[1]],points[face[2]]};
    }

    static std::vector<ClothIntersection> CollectClothIntersections(const Points& points,
        const Layer& first,const Layer& second,const std::vector<unsigned>& seams)
    {
        const bool self=&first==&second;
        const auto& faces=first.surface.Faces();
        std::vector<std::vector<ClothIntersection>> work(faces.size());
        ContactBatches()(faces.size(),[&](size_t begin,size_t end)
        {
            for(size_t i=begin;i<end;++i)
            {
                const auto& f=faces[i];
                const auto a=ClothTriangle(points,f);
                auto add=[&](const Contacts::Face& g)
                {
                    const auto b=ClothTriangle(points,g);
                    if(self)
                    {
                        for(unsigned v:f)for(unsigned w:g)if(seams[v]==seams[w])return;
                        if(!Contacts::TrianglesCross(a,b))return;
                    }
                    const auto contour=FindContour(a,b);
                    if(contour.length>1.e-7f)work[i].push_back({{f,g},contour});
                };
                if(self)
                    first.surface.VisitSelfCandidates(unsigned(i),0.f,false,[&](unsigned j){add(faces[j]);});
                else
                {
                    const Vec3 test[3]={a[0],a[1],a[2]};
                    second.surface.VisitCrossings(test,&f,[&](const Contacts::Contact& hit){add(hit.face);});
                }
            }
        });
        std::vector<ClothIntersection> result;
        for(const auto& list:work)result.insert(result.end(),list.begin(),list.end());
        return result;
    }

    struct ClothCutEdge
    {
        unsigned first,second;
        Contacts::Face opposingFace;
        Vec3 point;
    };

    struct ClothPatchSeed
    {
        unsigned vertex;
        Contacts::Face face;
        Vec3 normal,point;
    };

    struct ClothCutPatch
    {
        std::vector<unsigned> vertices;
        std::vector<ClothPatchSeed> seeds;
    };

    // Removing only crossed edges partitions the incident mesh into regions.
    // A cut that does not partition either sheet has no enclosed patch and is
    // left to intersection-contour minimization. Select the smaller region
    // at a partition, using the other region to establish the incident side.
    static std::vector<ClothCutPatch> FindClothCutPatches(const Points& points,const Layer& layer,
        const std::vector<ClothCutEdge>& cuts,const std::vector<unsigned>& seams)
    {
        if(cuts.empty())return {};
        std::vector<unsigned> parent(points.size(),~0u),size(points.size(),0);
        auto root=[&](unsigned v)
        {
            while(parent[v]!=v){parent[v]=parent[parent[v]];v=parent[v];}
            return v;
        };
        for(unsigned v:layer.vertices)parent[seams[v]]=seams[v];
        std::vector<Contacts::Edge> boundary;
        for(const auto& cut:cuts)
        {
            const unsigned a=seams[cut.first],b=seams[cut.second];
            if(a!=b)boundary.push_back({min(a,b),max(a,b)});
        }
        std::sort(boundary.begin(),boundary.end());
        boundary.erase(std::unique(boundary.begin(),boundary.end()),boundary.end());
        for(const auto& edge:layer.fabricEdges)
        {
            const unsigned a=seams[layer.vertices[edge[0]]],b=seams[layer.vertices[edge[1]]];
            const Contacts::Edge key={min(a,b),max(a,b)};
            if(a==b || std::binary_search(boundary.begin(),boundary.end(),key))continue;
            const unsigned u=root(a),v=root(b);
            parent[max(u,v)]=min(u,v);
        }
        for(unsigned v=0;v<parent.size();++v)if(parent[v]!=~0u)++size[root(v)];
        std::map<unsigned,ClothCutPatch> patches;
        for(const auto& cut:cuts)
        {
            const unsigned a=root(seams[cut.first]),b=root(seams[cut.second]);
            if(a==b)continue;
            const bool first=size[a]<size[b] || (size[a]==size[b] && a<b);
            const unsigned inside=first?cut.first:cut.second,outside=first?cut.second:cut.first;
            const auto face=ClothTriangle(points,cut.opposingFace);
            Vec3 normal;
            if(!Contacts::TriangleNormal(face[0],face[1],face[2],normal))continue;
            const float side=(points[outside]-face[0]).Dot(normal);
            if(fabsf(side)<1.e-7f)continue;
            patches[first?a:b].seeds.push_back({inside,cut.opposingFace,normal*(side<0.f?-1.f:1.f),cut.point});
        }
        for(unsigned v=0;v<parent.size();++v)if(parent[v]!=~0u)
        {
            const auto patch=patches.find(root(v));
            if(patch!=patches.end())patch->second.vertices.push_back(v);
        }
        std::vector<ClothCutPatch> result;
        for(auto& patch:patches)result.push_back(std::move(patch.second));
        return result;
    }

    struct SignedClothContact
    {
        unsigned point;
        Contacts::Face face;
        Contacts::Barycentric bary;
        Vec3 normal;
        float clearance;
    };

    static std::vector<SignedClothContact> ClothPatchContacts(const Points& points,const ClothCutPatch& patch,
        const Layer& opposite,bool self,const std::vector<unsigned>& seams,
        const std::vector<unsigned>& mapping,float gap)
    {
        std::vector<SignedClothContact> constraints;
        std::set<std::array<unsigned,4>> seen;
        auto add=[&](unsigned v,const Contacts::Face& face,Vec3 normal)
        {
            const unsigned p=mapping[v];
            const Contacts::Face ids={mapping[face[0]],mapping[face[1]],mapping[face[2]]};
            if(p==ids[0] || p==ids[1] || p==ids[2])return;
            const auto t=ClothTriangle(points,face);
            Vec3 faceNormal;
            if(!Contacts::TriangleNormal(t[0],t[1],t[2],faceNormal))return;
            const Vec3 closest=Contacts::ClosestOnTriangle(points[v],t[0],t[1],t[2],faceNormal);
            const auto bary=Contacts::TriangleWeights(t,closest);
            const float alignment=normal.Dot(faceNormal);
            if(fabsf(alignment)<.15f)return;
            normal=faceNormal*(alignment<0.f?-1.f:1.f);
            if((points[v]-closest).Dot(normal)>=gap)return;
            std::array<unsigned,4> key={v,face[0],face[1],face[2]};
            std::sort(key.begin()+1,key.end());
            if(!seen.insert(key).second)return;
            constraints.push_back({v,face,bary,normal,gap});
        };
        for(const auto& seed:patch.seeds)add(seed.vertex,seed.face,seed.normal);
        Contacts::TriangleSurface local;
        const Contacts::TriangleSurface* collider=&opposite.surface;
        if(self)
        {
            // The nearest face of a self-intersecting vertex is frequently
            // its own panel. Restrict the query to the other cut sheet.
            std::vector<unsigned char> member(points.size(),0),opposing(points.size(),0);
            for(unsigned v:patch.vertices)member[v]=1;
            for(const auto& seed:patch.seeds)for(unsigned v:seed.face)opposing[seams[v]]=1;
            std::vector<Contacts::Face> faces;
            for(const auto& f:opposite.faces)
            {
                bool adjacent=false,inside=false;
                for(unsigned v:f){adjacent|=opposing[seams[v]]!=0;inside|=member[seams[v]]!=0;}
                if(adjacent && !inside)faces.push_back(f);
            }
            if(!local.SetTopology(unsigned(points.size()),faces) || !local.Refit(points))return constraints;
            collider=&local;
        }
        for(unsigned v:patch.vertices)
        {
            Contacts::Contact hit;
            if(!collider->Closest(points[v],.075f,hit))continue;
            const ClothPatchSeed* nearest=nullptr;
            float distance=1.e10f;
            for(const auto& seed:patch.seeds)
            {
                const float d=(hit.point-seed.point).GetLengthSquared();
                if(d<distance){distance=d;nearest=&seed;}
            }
            if(nearest)add(v,hit.face,nearest->normal);
        }
        return constraints;
    }

    static std::vector<std::vector<SignedClothContact>> ClothCutConstraints(const Points& points,
        const Layer& first,const Layer& second,const std::vector<ClothIntersection>& intersections,
        const std::vector<unsigned>& seams,const std::vector<unsigned>& mapping,float gap)
    {
        const bool self=&first==&second;
        std::array<std::vector<ClothCutEdge>,2> cuts;
        for(const auto& crossing:intersections)for(const auto& endpoint:crossing.contour.ends)
        {
            const auto& edge=crossing.faces[endpoint.side];
            const auto& face=crossing.faces[1-endpoint.side];
            cuts[self?0:endpoint.side].push_back({edge[endpoint.edge],edge[(endpoint.edge+1)%3],face,endpoint.hit.point});
        }
        std::vector<std::vector<SignedClothContact>> groups;
        for(unsigned side=0;side<(self?1u:2u);++side)
        {
            const auto patches=FindClothCutPatches(points,side?second:first,cuts[side],seams);
            for(const auto& patch:patches)
            {
                auto contacts=ClothPatchContacts(points,patch,side?first:second,self,seams,mapping,gap);
                if(!contacts.empty())groups.push_back(std::move(contacts));
            }
        }
        std::stable_sort(groups.begin(),groups.end(),[](const auto& a,const auto& b){return a.size()>b.size();});
        return groups;
    }

    struct ClothContourImpulse {unsigned particle;Vec3 delta;};
    struct ClothContourGroup {double length;std::vector<ClothContourImpulse> impulses;};
    struct ClothContourCorrection
    {
        Points combined;
        std::vector<ClothContourGroup> groups;
    };

    // Assemble a consistent side along each contour before summing its
    // relative edge/face gradient. Closed contours use the region constraints
    // above; a local gradient also handles ambiguous or branching contours.
    static ClothContourCorrection ClothContourDirections(const Points& points,
        const std::vector<ClothIntersection>& intersections,const std::vector<unsigned>& seams,
        const std::vector<unsigned>& mapping,const std::vector<float>& inverseMass,float gap,bool local)
    {
        using Key=std::array<unsigned,5>;
        struct Link {unsigned segment,side;};
        std::map<Key,std::vector<Link>> nodes;
        std::vector<std::array<Key,2>> keys(intersections.size());
        for(unsigned i=0;i<intersections.size();++i)for(unsigned e=0;e<2;++e)
        {
            const auto& s=intersections[i];
            const auto& end=s.contour.ends[e];
            const auto& edge=s.faces[end.side];
            const auto& face=s.faces[1-end.side];
            auto& k=keys[i][e];
            k={seams[edge[end.edge]],seams[edge[(end.edge+1)%3]],seams[face[0]],seams[face[1]],seams[face[2]]};
            if(k[0]>k[1])std::swap(k[0],k[1]);
            std::sort(k.begin()+2,k.end());
            nodes[k].push_back({i,end.side});
        }
        ClothContourCorrection result;
        result.combined.assign(points.size(),Vec3(ZERO));
        std::vector<float> weights(points.size(),0.f);
        std::vector<int> signs(intersections.size(),0);
        for(unsigned head=0;head<intersections.size();++head)
        {
            if(signs[head])continue;
            std::vector<unsigned> queue={head};
            signs[head]=1;
            bool closed=true,consistent=true;
            for(size_t q=0;q<queue.size();++q)
            {
                const unsigned i=queue[q];
                for(unsigned e=0;e<2;++e)
                {
                    const auto& connections=nodes.at(keys[i][e]);
                    if(connections.size()!=2)closed=false;
                    const unsigned side=intersections[i].contour.ends[e].side;
                    for(const auto& link:connections)
                    {
                        const int wanted=signs[i]*(link.side==side?1:-1);
                        if(!signs[link.segment]){signs[link.segment]=wanted;queue.push_back(link.segment);}
                        else if(signs[link.segment]!=wanted)consistent=false;
                    }
                }
            }
            if(!local && (closed || !consistent))continue;
            Vec3 global=ZERO;
            double length=0.;
            std::map<unsigned,Vec3> gradients;
            std::map<unsigned,unsigned> incidence;
            std::map<unsigned,int> sideSign;
            for(unsigned i:queue)
            {
                const auto& s=intersections[i];
                length+=s.contour.length;
                for(unsigned side=0;side<2;++side)for(unsigned v:s.faces[side])
                {
                    const unsigned p=mapping[v];
                    const int orientation=signs[i]*(side?-1:1);
                    const auto item=sideSign.emplace(p,orientation);
                    if(!item.second && item.first->second!=orientation)item.first->second=0;
                    ++incidence[p];
                }
                for(unsigned e=0;e<2;++e)
                {
                    const auto& end=s.contour.ends[e];
                    const unsigned side=end.side,next=(end.edge+1)%3;
                    const auto& edge=s.faces[side];
                    const auto& face=s.faces[1-side];
                    const Vec3 tangent=(s.contour.ends[1-e].hit.point-end.hit.point)/s.contour.length;
                    const Vec3 axis=(points[edge[next]]-points[edge[end.edge]]).GetNormalizedSafe();
                    const float denominator=axis.Dot(end.hit.normal);
                    if(fabsf(denominator)<.015f)continue;
                    const Vec3 faceMove=end.hit.normal*clamp_tpl(tangent.Dot(axis)/denominator,-12.f,12.f);
                    const Vec3 edgeMove=tangent-faceMove;
                    global+=(edgeMove-faceMove)*float(signs[i]*(side?-1:1));
                    const auto bary=Contacts::TriangleWeights(ClothTriangle(points,face),end.hit.point);
                    auto add=[&](unsigned v,const Vec3& d)
                    {
                        const auto item=gradients.emplace(mapping[v],Vec3(ZERO));
                        item.first->second+=d;
                    };
                    add(edge[end.edge],edgeMove*(1.f-end.hit.time));
                    add(edge[next],edgeMove*end.hit.time);
                    for(unsigned k=0;k<3;++k)add(face[k],faceMove*bary[k]);
                }
            }
            const float step=clamp_tpl(float(length/queue.size())*.8f,gap,.006f);
            std::vector<ClothContourImpulse> impulses;
            if(local)
            {
                for(const auto& entry:gradients)
                {
                    const unsigned p=entry.first;
                    Vec3 delta=entry.second/float(max(1u,incidence[p]));
                    delta*=step*inverseMass[p]/sqrtf(1.f+delta.GetLengthSquared());
                    if(delta.GetLengthSquared()>1.e-14f)impulses.push_back({p,delta});
                }
            }
            else
            {
                global*=step/sqrtf(1.f+global.GetLengthSquared());
                for(const auto& entry:sideSign)
                {
                    const unsigned p=entry.first;
                    const Vec3 delta=global*float(entry.second)*inverseMass[p];
                    if(delta.GetLengthSquared()>1.e-14f)impulses.push_back({p,delta});
                }
            }
            if(!impulses.empty())result.groups.push_back({length,std::move(impulses)});
        }
        std::stable_sort(result.groups.begin(),result.groups.end(),[](const auto& a,const auto& b){return a.length>b.length;});
        for(const auto& group:result.groups)for(const auto& impulse:group.impulses)
        {
            const float weight=max(gap,float(group.length));
            result.combined[impulse.particle]+=impulse.delta*weight;
            weights[impulse.particle]+=weight;
        }
        for(unsigned p=0;p<result.combined.size();++p)if(weights[p]>0.f)result.combined[p]/=weights[p];
        return result;
    }
