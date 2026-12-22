// A studio-only, authoring-time CPU skin. One stream per material/UV batch,
// sharing the original influence table and sparse shapes across all seams.
    static void Paint(IMaterial* mat,Vec3 tint,float rough,float metal,float glow,float dielectric=.028f)
    {
        if(!mat)return;
        Vec3 spec=Vec3(dielectric)*(1.f-metal)+tint*metal;
        Vec3 emissive=tint*glow;
        float smooth=255.f*(1.f-rough);
        mat->SetGetMaterialParamVec3("diffuse",tint,false);
        mat->SetGetMaterialParamVec3("specular",spec,false);
        mat->SetGetMaterialParamFloat("smoothness",smooth,false);
        mat->SetGetMaterialParamVec3("emissive",emissive,false);
        mat->SetGetMaterialParamFloat("emissive_intensity",glow,false);
    }

    struct LiveRig
    {
        struct Vertex {Vec3 p,n;};
        struct Influence {float vertex,joint,value;};
        struct Delta {float vertex,shape;Vec3 d;};
        struct Corner {unsigned index;float u,v;};
        struct Page
        {
            unsigned slot;
            _smart_ptr<IStatObj> geometry;
            std::vector<Corner> corners;
            std::vector<unsigned> topology;
            std::vector<Vec3> du,dv;
        };
        struct Patch {unsigned garment,body[8];float factor[8];};
        static_assert(sizeof(Patch)==68,"Bind patch layout");
        std::vector<Patch> patches;
        std::vector<Vertex> rest,deformed;
        std::vector<Vertex> contactInput;
        StudioMesh::ClothColliderGeometry clothSnapshot;
        std::vector<Vec3> shaped;
        std::vector<Influence> weights;
        std::vector<Delta> deltas,correctives;
        std::vector<unsigned char> region;
        std::vector<Page> pages;
        std::vector<_smart_ptr<IMaterial>> materials;
        std::vector<Parameters::SkinMaterial> dyes;
        StudioMesh::ImportedSurfaceContacts surfaceContacts;
        StudioMesh::ImportedJointContacts jointContacts;
        float contactReset=-1.f;
        unsigned triangles=0,sample=0;
        EntityId fill=0;
        string assemblyKey;
        Parameters::Profile assemblyProfile;
        unsigned assemblyIdentity=0;
        struct PreparedFiles
        {
            std::vector<uint8> mesh,guides;
            bool valid=false;
        };
        static PreparedFiles PrepareFiles(ICryPak* fs,string key,string guides)
        {
            SCOPED_ALLOW_FILE_ACCESS_FROM_THIS_THREAD();
            PreparedFiles out;
            auto load=[&](const string& name,const char* extension,std::vector<uint8>& data)
            {
                stack_string path;
                path.Format("objects/studio/imports/%s.%s",name.c_str(),extension);
                FILE* file=fs->FOpen(path.c_str(),"rb");
                if(!file)return false;
                struct Close {ICryPak* fs;FILE* file;~Close(){fs->FClose(file);}} close{fs,file};
                const size_t bytes=fs->FGetSize(file);
                if(!bytes || bytes>512u*1024*1024)return false;
                data.resize(bytes);
                return fs->FReadRaw(data.data(),1,bytes,file)==bytes;
            };
            try {out.valid=load(key,"vsr",out.mesh) && (guides.empty() || load(guides,"v9g",out.guides));}
            catch (...) {out.valid=false;}
            return out;
        }
#include "NativeImportedRig.inl"
        static SMeshTangents FrameFor(Vec3 n)
        {
            n=n.GetNormalizedSafe(Vec3(0,0,1));
            Vec3 tangent=n.GetOrthogonal().GetNormalizedSafe(Vec3(1,0,0));
            return SMeshTangents(tangent,n.Cross(tangent),n);
        }
        bool Read(IEntity& e,const Parameters::Live& actor,const PreparedFiles& files)
        {
            auto* fs=gEnv->pCryPak;
            stack_string path;
            if(!files.valid)return false;
            const uint8* cursor=files.mesh.data();
            size_t left=files.mesh.size();
            auto read=[&](void* to,size_t bytes){
                if(bytes>left)return false;
                if(bytes)memcpy(to,cursor,bytes);
                cursor+=bytes;
                left-=bytes;
                return true;
            };
            auto load=[&](auto& v,unsigned count){
                size_t bytes=sizeof(v[0])*size_t(count);
                if(bytes>left)return false;
                v.resize(count);
                return read(v.data(),bytes);
            };
            unsigned h[8];
            if(!read(h,sizeof(h)) || h[0]!=0x38525356 || !h[1] || h[1]>2000000 || h[4]>512 ||
               h[5]!=actor.bones.size() || h[6]!=actor.morph.size() || h[7]!=actor.materials.size())return false;
            if(!load(rest,h[1])||!load(weights,h[2])||!load(deltas,h[3]))return false;
            for(auto& v:rest)if(!v.p.IsValid()||!v.n.IsValid()||v.p.GetLengthSquared()>1600.f)return false;
            for(auto& w:weights)
                if(!(w.vertex>=0 && w.vertex<h[1] && w.joint>=0 && w.joint<h[5] && w.value>=0 && w.value<=1.001f))return false;
            for(auto& d:deltas)
                if(!(d.vertex>=0 && d.vertex<h[1] && d.shape>=0 && d.shape<h[6]) || !d.d.IsValid())return false;
            auto* mgr=gEnv->p3DEngine->GetMaterialManager();
            for(unsigned i=0;i<h[7];i++)
            {
                path.Format("objects/studio/imports/%.32s_%u",actor.profile.surface[0]?actor.profile.surface:actor.key.c_str(),i);
                auto* source=mgr->LoadMaterial(path,false);
                if(!source)return false;
                materials.emplace_back(mgr->CloneMaterial(source));
                if(!materials.back())return false;
            }
            pages.resize(h[4]);
            surfaceContacts.Read(*fs,actor.key,h[7]);
            jointContacts.Read(*fs,actor.key,h[5]);
            shaped.resize(h[1]);
            deformed.resize(h[1]);
            for(unsigned i=0;i<h[4];i++)
            {
                auto& page=pages[i];
                unsigned p[3];
                std::vector<unsigned> indices;
                if(!read(p,sizeof(p))||p[0]>=materials.size()||p[1]>60000||!p[1]||!p[2]||p[2]>60000||p[2]%3||
                    !load(page.corners,p[1])||!load(indices,p[2]))return false;
                page.slot=p[0];
                triangles+=p[2]/3;
                page.geometry=gEnv->p3DEngine->CreateStatObj();
                auto* g=page.geometry.get();
                if(!g)return false;
                g->SetFlags(g->GetFlags()|STATIC_OBJECT_DYNAMIC);
                g->SetMaterial(materials[p[0]]);
                auto* idx=g->GetIndexedMesh(true);
                if(!idx)return false;
                idx->SetVertexCount(p[1]);idx->SetIndexCount(p[2]);
                idx->SetTexCoordCount(p[1]);idx->SetTangentCount(p[1]);
                idx->SetSubSetCount(1);
                idx->SetSubsetIndexVertexRanges(0,0,p[2],0,p[1]);
                idx->SetSubsetMaterialId(0,0);
                idx->SetSubsetBounds(0,Vec3(0,0,1),4.f);
                auto* mesh=idx->GetMesh();
                for(unsigned j=0;j<p[1];++j)
                {
                    const auto& c=page.corners[j];
                    if(c.index>=rest.size()||!std::isfinite(c.u)||!std::isfinite(c.v))return false;
                    auto& v=rest[c.index];
                    mesh->m_pPositions[j]=v.p;
                    mesh->m_pNorms[j]=SMeshNormal(v.n);
                    mesh->m_pTexCoord[j]=SMeshTexCoord(c.u,c.v);
                    mesh->m_pTangents[j]=FrameFor(v.n);
                }
                for(unsigned j=0;j<p[2];++j)
                {
                    if(indices[j]>=p[1])return false;
                    mesh->m_pIndices[j]=vtx_idx(indices[j]);
                }
                surfaceContacts.AddPage(page.slot,page.corners,indices);
                if(actor.profile.surface[0])
                {
                    page.du.resize(p[1]);page.dv.resize(p[1]);
                }
                page.topology.swap(indices);
                g->Invalidate(false);
                if(!g->GetRenderMesh()||g->GetRenderMesh()->GetVerticesCount()!=p[1])return false;
                g->SetBBoxMin(Vec3(-3,-3,-1));g->SetBBoxMax(Vec3(3,3,4));
                if(e.SetStatObj(g,int(i),false)<0)return false;
            }
            {
                StudioMesh::Contacts::TriangleSurface restBody;
                if(surfaceContacts.RestBodySurface(rest,restBody))jointContacts.FitClothColliders(restBody);
            }
            if(left)
            {
                unsigned count=0;
                if(!read(&count,4) || count>rest.size() || !load(patches,count))return false;
                for(const auto& p:patches)
                {
                    if(p.garment>=rest.size())return false;
                    float sum=0;
                    for(int j=0;j<8;++j)
                    {
                        if(p.body[j]>=rest.size() || !(p.factor[j]>=0))return false;
                        sum+=p.factor[j];
                    }
                    if(fabsf(sum-1.f)>.001f)return false;
                }
            }
            if(left)return false;
            if(actor.profile.guides[0])
            {
                cursor=files.guides.data();left=files.guides.size();
                unsigned header[3];
                if(!read(header,sizeof(header)) || header[0]!=0x39475356 || header[1]!=rest.size() ||
                   header[2]>16000000 || !load(region,header[1]) || !load(correctives,header[2]) || left)return false;
                for(auto id:region)if(id>5)return false;
                for(const auto& d:correctives)
                    if(!(d.vertex>=0 && d.vertex<h[1] && d.shape>=0 && d.shape<Parameters::Profile::CorrectiveCount) ||
                        !d.d.IsValid() || d.d.GetLengthSquared()>.04f)return false;
            }
            assemblyKey=actor.key;
            assemblyProfile=actor.profile;
            return true;
        }

        // Accumulate the current UV derivatives only within a seam and parity group.
        void Derivatives(Page& page,unsigned& degenerate)
        {
            std::fill(page.du.begin(),page.du.end(),Vec3(ZERO));
            std::fill(page.dv.begin(),page.dv.end(),Vec3(ZERO));
            for(size_t i=0;i<page.topology.size();i+=3)
            {
                auto* tri=&page.topology[i];
                const Corner& a=page.corners[tri[0]];
                const Corner& b=page.corners[tri[1]];
                const Corner& c=page.corners[tri[2]];
                Vec3 u=deformed[b.index].p-deformed[a.index].p;
                Vec3 v=deformed[c.index].p-deformed[a.index].p;
                float det=(b.u-a.u)*(c.v-a.v)-(b.v-a.v)*(c.u-a.u);
                if(fabsf(det)<1.e-10f){++degenerate;continue;}
                float factor=u.Cross(v).GetLength()/det;
                Vec3 t=(u*(c.v-a.v)-v*(b.v-a.v))*factor;
                Vec3 s=(v*(b.u-a.u)-u*(c.u-a.u))*factor;
                for(int j=0;j<3;++j){page.du[tri[j]]+=t;page.dv[tri[j]]+=s;}
            }
        }

        // Explicit QA capture. Raw skinned positions before UV duplication, in metres.
        static bool WriteSnapshot(const std::vector<Vertex>& vertices,const char* kind,int frame,int slot)
        {
            char temp[MAX_PATH];
            auto len=GetTempPathA(MAX_PATH,temp);
            if(!len || len>=MAX_PATH)return false;
            stack_string name;
            name.Format("%svs_%s_%lu_%d_%d.bin",temp,kind,GetCurrentProcessId(),frame,slot);
            HANDLE file=CreateFileA(name,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(file==INVALID_HANDLE_VALUE)return false;
            DWORD bytes=DWORD(vertices.size()*sizeof(Vertex)),written=0;
            bool ok=WriteFile(file,vertices.data(),bytes,&written,nullptr) && written==bytes;
            CloseHandle(file);
            return ok;
        }

        bool Snapshot(int frame,int slot) const
        {
            if(!WriteSnapshot(deformed,"skin",frame,slot) ||
                (!contactInput.empty() && !WriteSnapshot(contactInput,"contact_input",frame,slot)))return false;
            if(!clothSnapshot.Valid())return true;
            char temp[MAX_PATH];
            auto len=GetTempPathA(MAX_PATH,temp);
            if(!len || len>=MAX_PATH)return false;
            stack_string name;
            name.Format("%svs_cloth_colliders_%lu_%d_%d.bin",temp,GetCurrentProcessId(),frame,slot);
            HANDLE file=CreateFileA(name,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(file==INVALID_HANDLE_VALUE)return false;
            static_assert(sizeof(Vec3)==12 && sizeof(StudioMesh::Contacts::Face)==12 && sizeof(CryClothIPCCapsule)==28,"Cloth QA layout");
            const uint32 header[]={0x31434956,uint32(clothSnapshot.bind.size()),uint32(clothSnapshot.faces.size()),uint32(clothSnapshot.capsules.size())};
            const auto write=[&](const void* data,size_t size)
            {
                DWORD written=0;return WriteFile(file,data,DWORD(size),&written,nullptr) && written==size;
            };
            const bool ok=write(header,sizeof(header)) && write(clothSnapshot.bind.data(),clothSnapshot.bind.size()*sizeof(Vec3)) &&
                write(clothSnapshot.pose.data(),clothSnapshot.pose.size()*sizeof(Vec3)) &&
                write(clothSnapshot.faces.data(),clothSnapshot.faces.size()*sizeof(StudioMesh::Contacts::Face)) &&
                write(clothSnapshot.capsules.data(),clothSnapshot.capsules.size()*sizeof(CryClothIPCCapsule));
            CloseHandle(file);return ok;
        }

        bool Update(IEntity& entity,const Parameters::Live& actor,const Parameters::Details& controls,
                    const Parameters::Rig& rig,Link::Result& out,Vec3 center,StudioMesh::ContactTelemetry* contactFeedback,
                    StudioMesh::JointContactTelemetry* jointFeedback,StudioMesh::ContactTipModes tips,float reset,bool auditOnly,bool jointAuditOnly,bool preview,bool captureContacts,float timeStep,
                    const Parameters::Person& person,unsigned quality,const Parameters::Live* retargetDriver,const Globals& scene)
        {
            auto start=gEnv->pTimer->GetAsyncTime();
            for(size_t i=0;i<materials.size();i++)
            {
                const auto& m=actor.materials[i];
                if(i>=dyes.size()||memcmp(&m,&dyes[i],sizeof(m)))
                    Paint(materials[i],Vec3(m.r,m.g,m.b),m.roughness,m.metal,m.glow,m.spec);
            }
            dyes=actor.materials;
            for(size_t i=0;i<rest.size();++i)
            {
                shaped[i]=rest[i].p;
                deformed[i].p=deformed[i].n=ZERO;
            }
            for(auto& d:deltas)shaped[unsigned(d.vertex)]+=d.d*actor.morph[unsigned(d.shape)];
            const float* driver=actor.profile.channels;
            for(const auto& d:correctives)
                shaped[unsigned(d.vertex)]+=d.d*actor.profile.CorrectiveWeight(unsigned(d.shape));
            // Articulation is corrected before evaluating all skin weights and
            // authored fabric patches, so clothing follows the same skeleton.
            auto bones=actor.bones;
            if(!NativePose(entity,actor,person,rig,quality,retargetDriver,scene,bones,!auditOnly&&!captureContacts,controls.collisions>.5f))return false;
            StudioMesh::JointContactTelemetry jointResult;
            if(controls.collisions>.5f)jointResult=jointContacts.Apply(bones,actor.controls,rig,tips,sample+1,jointAuditOnly);
            if(jointFeedback)*jointFeedback=jointResult;
            StudioMesh::ClothColliderGeometry clothColliders;
            if(controls.collisions>.5f && (!auditOnly || captureContacts))jointContacts.ClothColliders(bones,clothColliders);
            for(auto& w:weights)
            {
                unsigned v=unsigned(w.vertex);
                auto& b=bones[unsigned(w.joint)];
                deformed[v].p+=b.Apply(shaped[v])*w.value;
                deformed[v].n+=b.Rotate(rest[v].n)*w.value;
            }
            // Apply the one-sided contact constraint after morphs AND skinning.
            // Surface normals follow the current pose, not the bind pose.
            unsigned contacts=0;
            float before=0,after=0;
            // On assets with surface topology, a legacy fit is a candidate
            // displacement. The contact solver must validate it against the
            // actual skin and other clothing before committing any changes.
            StudioMesh::Points authoredFit;
            const bool surfaceFit=surfaceContacts.HasLayers();
            if(controls.collisions>.5f)
            {
                if(surfaceFit && !patches.empty())authoredFit.resize(deformed.size(),Vec3(ZERO));
                const float gap=.001f+.014f*clamp_tpl(controls.clearance,0.f,1.f);
                for(const auto& p:patches)
                {
                    Vec3 anchor=ZERO,normal=ZERO,model=ZERO,baseNormal=ZERO;
                    for(int j=0;j<8;++j)
                    {
                        const Vertex& v=deformed[p.body[j]];
                        anchor+=v.p*p.factor[j];
                        normal+=v.n*p.factor[j];
                        model+=shaped[p.body[j]]*p.factor[j];
                        baseNormal+=rest[p.body[j]].n*p.factor[j];
                    }
                    normal.NormalizeSafe();
                    Vec3 x=deformed[p.garment].p;
                    baseNormal.NormalizeSafe();
                    // Limit shear across a joint. Pure normal correction cannot
                    // catch a sleeve that has slipped past its original patch.
                    Vec3 offset=shaped[p.garment]-model;
                    if(normal.GetLengthSquared()>.99f && baseNormal.GetLengthSquared()>.99f &&
                       offset.GetLengthSquared()<.012f*.012f)
                    {
                        Vec3 goal=anchor+Quat::CreateRotationV0V1(baseNormal,normal)*offset;
                        Vec3 drift=goal-x;
                        float length=drift.GetLength();
                        if(length>.002f)x+=drift*((length-.002f)/length);
                    }
                    if(!region.empty() && region[p.garment]==2)
                        x+=normal*(.0025f*driver[9]);
                    float depth=gap-(x-anchor).Dot(normal);
                    if(depth>0 && normal.GetLengthSquared()>=.5f)
                    {
                        float move=min(depth,.026f);
                        x+=normal*move;
                        ++contacts;
                        before=max(before,depth);
                        after=max(after,depth-move);
                    }
                    if(surfaceFit)authoredFit[p.garment]=x-deformed[p.garment].p;
                    else deformed[p.garment].p=x;
                }
            }
            float largest=0;
            for(size_t i=0;i<deformed.size();++i)
            {
                if(!region.empty() && region[i])
                    deformed[i].p+=deformed[i].n*clamp_tpl(driver[15+region[i]]*.001f,-.008f,.020f);
                if(!deformed[i].p.IsValid())return false;
            }
            // Inspect the morphed, skinned surfaces and validate the authored
            // fitting proposal together with the actual contact constraints.
            if(captureContacts)contactInput=deformed;
            surfaceContacts.Apply(deformed,rest,dyes,sample+1,controls.clearance,
                controls.collisions>.5f,contactReset!=reset,auditOnly,preview,contactFeedback,authoredFit,captureContacts,timeStep,clothColliders);
            if(captureContacts)clothSnapshot=std::move(clothColliders);
            else clothSnapshot={};
            contactReset=reset;
            for(size_t i=0;i<deformed.size();++i)
            {
                if(!deformed[i].p.IsValid() || !deformed[i].n.IsValid())return false;
                largest=max(largest,(deformed[i].p-rest[i].p).GetLengthSquared());
            }
            if(!PublishNative(entity,actor,bones))return false;
            unsigned visible=0,mirrored=0,fallback=0,degenerate=0;
            float ortho=0;
            for(unsigned slot=0;slot<pages.size();++slot)
            {
                auto& page=pages[slot];
                bool show=dyes[page.slot].show>.5f;
                uint32 flags=entity.GetSlotFlags(slot);
                bool showLegacy=show&&!nativeVisible;
                if(bool(flags&ENTITY_SLOT_RENDER)!=showLegacy)
                    entity.SetSlotFlags(slot,showLegacy?flags|ENTITY_SLOT_RENDER:flags&~ENTITY_SLOT_RENDER);
                if(!show)continue;
                if(nativeVisible){++visible;continue;}
                auto* mesh=page.geometry->GetRenderMesh();
                IRenderMesh::ThreadAccessLock lock(mesh);
                strided_pointer<Vec3> points;
                points.data=(Vec3*)mesh->GetPosPtr(points.iStride,FSL_SYSTEM_UPDATE);
                if(!points.data)return false;
                strided_pointer<SPipTangents> tangents;
                tangents.data=(SPipTangents*)mesh->GetTangentPtr(tangents.iStride,FSL_SYSTEM_UPDATE);
                if(!page.du.empty())Derivatives(page,degenerate);
                for(size_t j=0;j<page.corners.size();j++)
                {
                    const Vertex& src=deformed[page.corners[j].index];
                    points[j]=src.p;
                    if(!tangents.data)continue;
                    if(!page.du.empty())
                    {
                        Vec3 n=src.n.GetNormalizedSafe(Vec3(0,0,1));
                        Vec3 t=page.du[j]-n*n.Dot(page.du[j]);
                        float l=t.GetLengthSquared();
                        if(l>1.e-26f && t.IsValid())
                        {
                            t/=sqrtf(l);
                            Vec3 b=n.Cross(t);
                            if(b.Dot(page.dv[j])<0.f){b=-b;++mirrored;}
                            ortho=max(ortho,fabsf(n.Dot(t)));
                            SMeshTangents(t,b,n).ExportTo(tangents[j]);
                            continue;
                        }
                        ++fallback;
                    }
                    FrameFor(src.n).ExportTo(tangents[j]);
                }
                if(tangents.data)mesh->UnlockStream(VSF_TANGENTS);
                mesh->UnlockStream(VSF_GENERAL);
                ++visible;
            }
            for(int j=0;j<32;j++)
            {
                const auto& bone=bones[actor.controls[j]];
                if(j<22)
                {
                    Vec3 pt=entity.GetWorldTM().TransformPoint(Vec3(bone.point[0],bone.point[1],bone.point[2]))-center;
                    memcpy(j<15?out.joints[j]:out.extra[j-15],&pt.x,12);
                    static const int index[]={0,3,5,7,8,9,11,12,13,14,15,16,18,19,20,1,2,4,6,10,17,21};
                    memcpy(out.rotation[index[j]],bone.rotation,16);
                }
                else memcpy(out.fingers[j-22],bone.rotation,16);
            }
            auto& stats=out.mesh[0];
            auto& uvStats=out.mesh[1];
            uvStats.inverted=float(mirrored);uvStats.contacts=float(fallback);
            uvStats.pairs=float(degenerate);uvStats.peak=ortho;
            stats.seq=float(++sample);stats.vertices=float(rest.size());stats.triangles=float(triangles);
            if(surfaceFit && contactFeedback)
            {
                unsigned pairs=0,residual=0;
                stats.before=stats.after=0.f;
                for(unsigned i=0;i<4;++i)
                {
                    const auto& layer=contactFeedback[i];
                    pairs+=layer.crossingsBefore+layer.selfBefore;
                    residual+=layer.crossingsAfter+layer.selfAfter;
                    stats.before=max(stats.before,layer.beforeMM);
                    stats.after=max(stats.after,layer.afterMM);
                }
                stats.contacts=float(pairs-min(pairs,residual));stats.pairs=float(pairs);
            }
            else
            {
                stats.contacts=float(contacts);stats.pairs=float(patches.size());
                stats.before=before*1000.f;stats.after=after*1000.f;
            }
            stats.written=float(visible);stats.peak=sqrtf(largest);stats.elements=float(actor.bones.size());
            stats.us=float((gEnv->pTimer->GetAsyncTime()-start).GetSeconds()*1e6);
            return true;
        }
    };
    std::unordered_map<int,LiveRig> m_live;
    struct PendingRig
    {
        string key;
        Parameters::Profile profile;
        unsigned identity=0;
        std::future<LiveRig::PreparedFiles> files;
        bool Matches(const Parameters::Live& src,unsigned id) const
        {return identity==id && key==src.key && profile.SameFiles(src.profile);}
    };
    std::unordered_map<int,PendingRig> m_pendingRigs;
    std::unordered_map<int,LONG> m_failedRig;
    bool m_assemblyPending=false;

    void PollAbandonedRigs()
    {
        const auto& data=m_link.data;
        for(auto it=m_pendingRigs.begin();it!=m_pendingRigs.end();)
        {
            const int i=it->first;
            if((size_t(i)>=data.live.size() || !it->second.Matches(data.live[i],data.identity[i])) &&
                it->second.files.wait_for(std::chrono::seconds(0))==std::future_status::ready)
                it=m_pendingRigs.erase(it);
            else ++it;
        }
    }

    void UpdatePortraitFill(int i,IEntity& entity,LiveRig& live)
    {
        auto& src=m_link.data.live[i];
        const auto& p=m_link.data.actors[i];
        auto* es=gEnv->pEntitySystem;
        EntityId& fill=live.fill;
        const bool enabled=p.visible>.5f && src.profile.channels[24]>.5f;
        if(enabled && !fill)
        {
            SEntitySpawnParams lightParams;
            lightParams.pClass=es->GetClassRegistry()->GetDefaultClass();
            lightParams.sName="Portrait bounce card";
            if(auto* lamp=es->SpawnEntity(lightParams))
            {
                SRenderLight light;
                light.m_Flags=DLF_DEFERRED_LIGHT|DLF_POINT;
                light.SetLightColor(ColorF(.54f,.49f,.44f,1.f));
                light.SetRadius(2.25f,.46f);
                lamp->LoadLight(-1,&light);
                fill=lamp->GetId();
            }
        }
        if(fill)if(auto* lamp=es->GetEntity(fill))
        {
            lamp->Hide(!enabled);
            if(enabled)lamp->SetPos(entity.GetWorldTM().TransformPoint(Vec3(-.44f,-.97f,1.64f)));
        }
    }

    bool PoseLiveRig(int i,IEntity& entity,LiveRig& live,Link::Result& result,
                     StudioMesh::ContactTelemetry* contacts,StudioMesh::JointContactTelemetry* joints)
    {
        const auto& src=m_link.data.live[i];
        const auto& p=m_link.data.actors[i];
        entity.SetPosRotScale(m_center+Vec3(p.x,p.y,m_link.data.rigs[i].z),
            Quat::CreateRotationZ(DEG2RAD(p.angle)),Vec3(p.size));
        if(p.visible<.5f)
        {
            live.surfaceContacts.ResetHistory();
            if(contacts)for(int j=0;j<4;++j)contacts[j]={};
            if(joints)*joints={};
            return true;
        }
        const unsigned quality=unsigned(m_link.data.quality[i]);
        const unsigned driverIndex=quality>>12;
        const Parameters::Live* driver=driverIndex&&driverIndex<=m_link.data.live.size()&&driverIndex!=unsigned(i+1)?&m_link.data.live[driverIndex-1]:nullptr;
        if(driver&&driver->key.empty())driver=nullptr;
        return live.Update(entity,src,m_link.data.extra[i],m_link.data.rigs[i],result,m_center,
            contacts,joints,StudioMesh::ContactTips(p,m_link.data.rigs[i]),m_link.data.reserved[1],
            m_contactAuditOnly||m_clothAuditOnly,m_jointAuditOnly||m_contactAuditOnly,
            (quality&32) && m_link.data.outputStep<=0.f && !m_fixed,m_contactSnapshot,m_link.data.outputStep,p,quality,driver,m_link.data);
    }

    bool UpdateLive(int i,bool changed)
    {
        const auto& src=m_link.data.live[i];
        auto& actor=m_actors[i];
        const auto id=m_link.data.identity[i];
        auto* es=gEnv->pEntitySystem;
        const auto found=m_live.find(i);
        if(found!=m_live.end() && found->second.assemblyIdentity==id && found->second.assemblyKey==src.key &&
            found->second.assemblyProfile.SameFiles(src.profile))
        {
            auto* entity=es->GetEntity(actor.id);
            if(!entity)return false;
            if(!changed)return true;
            if(!PoseLiveRig(i,*entity,found->second,m_link.result(i),m_link.contact(i),m_link.jointContact(i)))return false;
            entity->Hide(m_link.data.actors[i].visible<.5f);
            UpdatePortraitFill(i,*entity,found->second);
            return true;
        }
        if(m_failedRig[i]==m_link.seen)return false;
        auto pending=m_pendingRigs.find(i);
        if(pending==m_pendingRigs.end())
        {
            if(m_pendingRigs.size()<4)
            {
                try
                {
                    PendingRig request;
                    request.key=src.key;request.profile=src.profile;request.identity=id;
                    const string guides(src.profile.guides,src.profile.guides[0]?32:0);
                    request.files=std::async(std::launch::async,&LiveRig::PrepareFiles,gEnv->pCryPak,src.key,guides);
                    m_pendingRigs.emplace(i,std::move(request));
                    CryLogAlways("[Studio] Assembly queued %u %s",id,src.key.c_str());
                }
                catch (...) {m_failedRig[i]=m_link.seen;return false;}
            }
            m_assemblyPending=true;
            return true;
        }
        if(!pending->second.Matches(src,id) || pending->second.files.wait_for(std::chrono::seconds(0))!=std::future_status::ready)
        {
            m_assemblyPending=true;
            return true;
        }
        LiveRig::PreparedFiles files;
        try {files=pending->second.files.get();} catch (...) {}
        m_pendingRigs.erase(pending);

        // Build and pose a hidden candidate before releasing the previous
        // character, including its native attachments and contact bindings.
        SEntitySpawnParams params;
        params.pClass=es->GetClassRegistry()->GetDefaultClass();
        params.sName="Studio rig";
        params.vPosition=m_center;
        auto* next=es->SpawnEntity(params);
        LiveRig candidate;
        Link::Result result{};
        StudioMesh::ContactTelemetry contacts[4]{};
        StudioMesh::JointContactTelemetry joints{};
        bool ready=false;
        if(next)
        {
            next->Hide(true);
            ready=candidate.Read(*next,src,files) && PoseLiveRig(i,*next,candidate,result,contacts,&joints);
        }
        if(!ready)
        {
            if(next){candidate.nativeModifiers.clear();es->RemoveEntity(next->GetId());}
            m_failedRig[i]=m_link.seen;
            CryLogAlways("[Studio] Assembly rejected %u %s; previous character retained",id,src.key.c_str());
            return false;
        }
        const auto nextId=next->GetId();
        RemoveActor(i);
        actor.id=nextId;actor.index=i;
        candidate.assemblyIdentity=id;
        auto& mounted=m_live.emplace(i,std::move(candidate)).first->second;
        m_link.result(i)=result;
        if(auto* out=m_link.contact(i))std::copy_n(contacts,4,out);
        if(auto* out=m_link.jointContact(i))*out=joints;
        next->Hide(m_link.data.actors[i].visible<.5f);
        UpdatePortraitFill(i,*next,mounted);
        m_failedRig.erase(i);
        if(m_nativeTraceMode)RefreshNativeTrace();
        CryLogAlways("[Studio] Assembly committed %u %s, native slot %d, parts %u",id,src.key.c_str(),mounted.nativeSlot,unsigned(mounted.pages.size()));
        return true;
    }
