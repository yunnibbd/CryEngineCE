// Win64 scene objects have persistent IDs. Only the project may resolve an
// import ID to a path. A scene file never supplies a native asset path.
    #include "MeshPlayback.inl"
    struct SceneEntity
    {
        EntityId id=0;
        unsigned kind=0;
        string name;
        std::shared_ptr<MeshPlayback> motion;
    };
    std::unordered_map<unsigned,SceneEntity> m_objects;

    void RemoveActor(size_t i)
    {
        auto& a=m_actors[i];
        if(auto entry=DetailEntry())for(int k=0;k<4;++k)
            entry(StudioMesh::Version,unsigned(4*i+k),nullptr,nullptr,nullptr,0,nullptr,nullptr);
        if(a.id)
        {
            if(auto e=gEnv->pEntitySystem->GetEntity(a.id))
                if(auto ch=e->GetCharacter(0))ch->FinishAnimationComputations();
            gEnv->pEntitySystem->RemoveEntity(a.id);
        }
        a=Actor();
        m_link.result(int(i))=Link::Result();
    }
    bool CreateActor(int i)
    {
        auto es=gEnv->pEntitySystem;
        SEntitySpawnParams p;
        p.pClass=es->GetClassRegistry()->GetDefaultClass();
        stack_string name;
        name.Format("Studio %c",i<26?'A'+i:'X');
        if(i>=26)name.Format("Studio %d",i+1);
        p.sName=name.c_str();
        p.vPosition=m_center+Vec3(i?.89f:-.89f,0,0);
        auto* entity=es->SpawnEntity(p);
        auto& a=m_actors[i];
        a.index=i;
        a.current.jumper=!m_capture && i==1;
        if(!entity||!Bind(*entity,a.current))
        {
            if(entity)es->RemoveEntity(entity->GetId());
            return false;
        }
        a.id=entity->GetId();
        if(m_pose)CryCreateClassInstanceForInterface(cryiidof<IAnimationOperatorQueue>(),a.faceQueue);
        return true;
    }
    void SyncScene()
    {
        auto* page=m_link.page;
        auto es=gEnv->pEntitySystem;
        page->liveProps=page->liveLights=page->liveMeshes=page->liveActors=0;
        std::unordered_map<unsigned,SceneEntity> next;
        for(auto& src:m_link.data.objects)
        {
            if(src.kind==0)continue;
            auto& node=next[src.id];
            stack_string file;
            if(src.kind==5)file.Format("objects/studio/imports/%.32s.cgf",src.asset);
            else if(src.kind!=6)
            {
                const char* paths[]={"","chair","sedan","block","ball"};
                file.Format("objects/studio/%s.cgf",paths[src.kind]);
            }
            auto found=m_objects.find(src.id);
            if(found!=m_objects.end() && found->second.kind==src.kind && found->second.name==file.c_str() &&
               bool(found->second.motion)==bool(src.flags&16))
            {
                node=found->second;
                m_objects.erase(found);
            }
            Vec3 center=m_center+Vec3(src.pos[0],src.pos[1],src.pos[2]);
            IEntity* obj=es->GetEntity(node.id);
            if(!obj)
            {
                SEntitySpawnParams p;
                p.pClass=es->GetClassRegistry()->GetDefaultClass();
                p.vPosition=center;
                p.sName="Studio object";
                obj=es->SpawnEntity(p);
                if(!obj){page->errors|=4;continue;}
                node.id=obj->GetId();node.kind=src.kind;node.name=file.c_str();
                // Playback needs a resident source on the first update so the clone
                // and lookup table exist even if the camera cannot see the node yet.
                int slot=0;
                if(src.kind==5 && (src.flags&16))
                {
                    auto* mesh=gEnv->p3DEngine->LoadStatObj(file.c_str(),nullptr,nullptr,false);
                    slot=mesh?obj->SetStatObj(mesh,0,false):-1;
                }
                else if(src.kind!=6)slot=obj->LoadGeometry(0,file.c_str());
                if(slot<0)
                {
                    page->errors|=4;
                    es->RemoveEntity(node.id);node.id=0;
                    continue;
                }
                if(src.kind==6)
                {
                    SRenderLight lamp;
                    lamp.m_Flags=DLF_DEFERRED_LIGHT|DLF_POINT;
                    lamp.SetRadius(max(.05f,src.radius),.25f);
                    lamp.SetLightColor(ColorF(1,1,1,1));
                    obj->LoadLight(0,&lamp);
                }
            }
            if(src.kind==5 && (src.flags&16))
            {
                if(!node.motion)
                {
                    auto data=std::make_shared<MeshPlayback>();
                    if(data->Open(*obj,src.asset))node.motion=data;
                }
                if(!node.motion || !node.motion->Update(src.power))page->errors|=128;
            }
            obj->Hide(!(src.flags&1));
            Quat q(src.rot[0],src.rot[1],src.rot[2],src.rot[3]);
            q.NormalizeSafe();
            obj->SetPosRotScale(center,q,Vec3(src.scale[0],src.scale[1],src.scale[2]));
            if(src.kind==6)
            {
                SEntitySlotInfo info;
                if(obj->GetSlotInfo(0,info)&&info.pLight)
                {
                    SRenderLight lamp=info.pLight->GetLightProperties();
                    lamp.SetLightColor(ColorF(src.rgb[0]*src.power,src.rgb[1]*src.power,src.rgb[2]*src.power,1.f));
                    lamp.SetRadius(max(.05f,src.radius),.25f);
                    info.pLight->SetLightProperties(lamp);
                    if(src.flags&1)++page->liveLights;
                }
                else page->errors|=8;
            }
            else if(src.flags&1)
            {
                ++page->liveProps;
                if(src.kind==5 && obj->GetStatObj(0))++page->liveMeshes;
            }
        }
        for(const auto& old:m_objects)if(old.second.id)es->RemoveEntity(old.second.id);
        m_objects.swap(next);
        for(auto& p:m_link.data.actors)if(p.visible>.5f)++page->liveActors;
        for(auto& l:m_link.data.lights)if(l.enabled>.5f)++page->liveLights;
    }

    void DrawHandles()
    {
        auto* aux=gEnv->pRenderer->GetIRenderAuxGeom();
        if(!aux)return;
        for(const auto& node:m_link.data.objects)if(node.flags&2)
        {
            const Vec3 start=m_center+Vec3(node.pos[0],node.pos[1],node.pos[2]);
            const ColorB colors[]={ColorB(240,76,72,255),ColorB(56,205,105,255),ColorB(80,155,245,255)};
            Quat rot(node.rot[0],node.rot[1],node.rot[2],node.rot[3]);
            for(int k=0;k<3;k++)
            {
                Vec3 d=ZERO;d[k]=.36f;
                if(node.flags&4)d=rot*d;
                aux->DrawLine(start,colors[k],start+d,colors[k],3.f);
                aux->DrawSphere(start+d,.02f,colors[k]);
            }
        }
    }
