// Per-instance playback of sampled, fixed-topology meshes. RC can split the
// same source vertex at material, UV and tangent boundaries, or reorder it.
    struct MeshPlayback
    {
        struct Sample { Vec3 pos,normal; };
        static_assert(sizeof(Sample)==24,"VSA sample");
        std::vector<Sample> samples;
        std::vector<unsigned> remap;
        std::vector<SPipTangents> rest;
        unsigned vertices=0,frames=0;
        float last=-1.f;
        _smart_ptr<IStatObj> copy;

        bool Open(IEntity& entity,const char* key)
        {
            stack_string path;
            path.Format("objects/studio/imports/%.32s.vsa",key);
            auto* fs=gEnv->pCryPak;
            FILE* f=fs->FOpen(path.c_str(),"rb");
            auto fail=[&](const char* message){CryLogAlways("[Studio] VSA %.32s %s",key,message);return false;};
            if(!f)return fail("not found");
            unsigned header[3]={};
            size_t size=fs->FGetSize(f);
            bool ok=size>=12 && size<=256*1024*1024+12 && fs->FReadRaw(header,1,12,f)==12;
            vertices=header[1];frames=header[2];
            if(ok && header[0]==0x31415356 && vertices>0 && frames>1 &&
               size_t(vertices)*frames==(size-12)/24 && (size-12)%24==0)
            {
                samples.resize((size-12)/24);
                ok=fs->FReadRaw(samples.data(),1,size-12,f)==size-12;
            }
            else ok=false;
            fs->FClose(f);
            if(!ok)return fail("bad header or incomplete cache");
            auto* src=entity.GetStatObj(0);
            if(!src||!src->GetRenderMesh())return fail("no render mesh");
            copy=src->Clone(true,true,false);
            if(!copy||!copy->GetRenderMesh()||copy->GetRenderMesh()==src->GetRenderMesh())return fail("mesh not independent");

            AABB bounds;
            bounds.Reset();
            for(const auto& v:samples)
            {
                if(!v.pos.IsValid() || !v.normal.IsValid() || v.pos.GetLengthSquared()>1e8f)return false;
                bounds.Add(v.pos);
            }
            copy->SetBBoxMin(bounds.min);
            copy->SetBBoxMax(bounds.max);
            float cell=max(.0001f,src->GetAABB().GetSize().GetLength()*.001f);
            auto hash=[&](Vec3 p){
                unsigned u=unsigned(int(floorf(p.x/cell)));
                unsigned v=unsigned(int(floorf(p.y/cell)));
                unsigned w=unsigned(int(floorf(p.z/cell)));
                return u*73856093u ^ v*19349663u ^ w*83492791u;
            };
            std::unordered_multimap<unsigned,unsigned> grid;
            for(unsigned i=0;i<vertices;++i)grid.emplace(hash(samples[i].pos),i);
            auto* mesh=copy->GetRenderMesh();
            mesh->KeepSysMesh(true);
            {
                IRenderMesh::ThreadAccessLock lock(mesh);
                strided_pointer<Vec3> pos;
                pos.data=(Vec3*)mesh->GetPosPtr(pos.iStride,FSL_READ);
                if(!pos.data)return fail("positions not resident");
                strided_pointer<SPipTangents> tangents;
                tangents.data=(SPipTangents*)mesh->GetTangentPtr(tangents.iStride,FSL_READ);
                for(int i=0;i<mesh->GetVerticesCount();i++)
                {
                    const Vec3 point=pos[i];
                    float best=cell*cell;
                    unsigned index=vertices;
                    for(int z=-1;z<=1;z++)for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++)
                    {
                        auto range=grid.equal_range(hash(point+Vec3(float(x),float(y),float(z))*cell));
                        for(auto it=range.first;it!=range.second;++it)
                        {
                            float d=(point-samples[it->second].pos).GetLengthSquared();
                            if(d<best){best=d;index=it->second;}
                        }
                    }
                    if(index==vertices)
                    {
                        CryLogAlways("[Studio] VSA vertex mismatch %d at %.5f %.5f %.5f",i,point.x,point.y,point.z);
                        ok=false;
                        break;
                    }
                    remap.push_back(index);
                    if(tangents.data)rest.push_back(tangents[i]);
                }
                if(tangents.data)mesh->UnlockStream(VSF_TANGENTS);
                mesh->UnlockStream(VSF_GENERAL);
            }
            if(!ok || remap.empty())return fail("failed to map vertices");
            if(entity.SetStatObj(copy,0,false)<0)return fail("could not assign clone");
            CryLogAlways("[Studio] VSA %.32s vertices=%u samples=%u",key,vertices,frames);
            return true;
        }

        bool Update(float phase)
        {
            phase=clamp_tpl(phase,0.f,1.f);
            if(last==phase)return true;
            float cursor=phase*(frames-1);
            unsigned frame=min(unsigned(cursor),frames-2);
            float u=cursor-frame;
            auto* mesh=copy->GetRenderMesh();
            if(!mesh||mesh->GetVerticesCount()!=int(remap.size()))return false;
            IRenderMesh::ThreadAccessLock lock(mesh);
            strided_pointer<Vec3> pos;
            pos.data=(Vec3*)mesh->GetPosPtr(pos.iStride,FSL_SYSTEM_UPDATE);
            if(!pos.data)return false;
            strided_pointer<SPipTangents> tangents;
            tangents.data=rest.empty()?nullptr:(SPipTangents*)mesh->GetTangentPtr(tangents.iStride,FSL_SYSTEM_UPDATE);
            for(int i=0;i<mesh->GetVerticesCount();++i)
            {
                unsigned j=remap[i];
                auto& a=samples[frame*vertices+j];
                auto& b=samples[(frame+1)*vertices+j];
                pos[i]=a.pos+(b.pos-a.pos)*u;
                if(tangents.data)
                {
                    auto n=(a.normal+(b.normal-a.normal)*u).GetNormalizedSafe(Vec3(0,0,1));
                    Quat q=Quat::CreateRotationV0V1(samples[j].normal.GetNormalizedSafe(Vec3(0,0,1)),n);
                    SMeshTangents basis(rest[i]);
                    basis.RotateSafelyBy(Matrix33(q));
                    basis.ExportTo(tangents[i]);
                }
            }
            if(tangents.data)mesh->UnlockStream(VSF_TANGENTS);
            mesh->UnlockStream(VSF_GENERAL);
            last=phase;
            return true;
        }
    };
