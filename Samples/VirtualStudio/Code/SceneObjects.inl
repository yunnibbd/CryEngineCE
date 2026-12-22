// Win64 scene objects have persistent IDs. Only the project may resolve an
// import ID to a path. A scene file never supplies a native asset path.
    #include "MeshPlayback.inl"
    #include "LiveRig.inl"
    // Screen-space passes are viewport-wide. Preserve the host's exact values
    // across switching off, switching works and unloading a map.
    struct PortraitLighting
    {
        int skin=-1,shadow=-1;
        float length=0;
        void Apply(const Parameters* scene)
        {
            bool sss=false,contact=false;
            float feet=0;
            if(scene)for(size_t i=0;i<scene->live.size();++i)
            {
                const auto& p=scene->live[i].profile;
                if(!p.surface[0] || scene->actors[i].visible<.5f)continue;
                sss|=p.channels[22]>.5f;
                if(p.channels[23]>.5f){contact=true;feet=max(feet,p.channels[28]);}
            }
            auto assign=[](const char* key,int& saved,bool on)
            {
                if(!on && saved<0)return;
                if(auto* v=gEnv->pConsole->GetCVar(key))
                {
                    if(saved<0)saved=v->GetIVal();
                    int requested=on?max(saved,1):saved;
                    if(requested!=v->GetIVal())v->Set(requested);
                    if(!on)saved=-1;
                }
            };
            assign("r_DeferredShadingSSS",skin,sss);
            if(contact || shadow>=0)
                if(auto* v=gEnv->pConsole->GetCVar("r_ShadowsScreenSpaceLength"))
                {
                    if(shadow<0)length=v->GetFVal();
                    float wanted=contact?clamp_tpl(.036f*feet,0.f,.12f):length;
                    if(v->GetFVal()!=wanted)v->Set(wanted);
                }
            assign("r_ShadowsScreenSpace",shadow,contact);
        }
    } m_portraitLights;

    struct SceneEntity
    {
        EntityId id=0;
        unsigned kind=0;
        string name;
        std::shared_ptr<MeshPlayback> motion;
        float surface[6]={1,1,1,.6f,0,0};
        _smart_ptr<IMaterial> instance;
        int physicalKind=PE_NONE;
        bool collisionProxy=false;
        Vec3 physicsScale=Vec3(1.f),linear=Vec3(ZERO),angular=Vec3(ZERO);
        CryPhysics::SRuntimeGrabConstraint grab;
    };
    std::unordered_map<unsigned,SceneEntity> m_objects;

#include "NativeInteraction.inl"

    // Take a local snapshot only when the author opts into grading.
    struct StudioEnvironment
    {
        bool active=false;
        Vec3 sun,sky,fog;
        float bloom=0,post[3]={};
        int switches[4]={};
        void Apply(const float* v)
        {
            bool enable=v && v[0]>.5f;
            if(!enable && !active)return;
            const char* names[]={"e_Fog","r_HDRVignetting","r_SSReflections","e_Shadows"};
            const char* filters[]={"Global_User_Contrast","Global_User_Saturation","Global_User_Brightness"};
            const int idx[]={3,10,11,12};
            auto engine=gEnv->p3DEngine;
            if(!active)
            {
                sun=engine->GetSunColor();sky=engine->GetSkyColor();fog=engine->GetFogColor();
                bloom=engine->GetGlobalParameter(E3DPARAM_HDR_BLOOM_AMOUNT);
            }
            for(int i=0;i<4;i++)
                if(auto cvar=gEnv->pConsole->GetCVar(names[i]))
                {
                    if(!active)switches[i]=cvar->GetIVal();
                    int value=enable?(v[idx[i]]>.5f?max(switches[i],1):0):switches[i];
                    if(value!=cvar->GetIVal())cvar->Set(value);
                }
            for(int i=0;i<3;i++)
            {
                if(!active)engine->GetPostEffectParam(filters[i],post[i]);
                engine->SetPostEffectParam(filters[i],enable?v[7+i]:post[i],true);
            }
            float gain=enable?exp2f(clamp_tpl(v[17],-6.f,6.f)):1.f;
            engine->SetSunColor(enable?Vec3(v[13],v[14],v[15])*(v[1]*gain):sun);
            engine->SetSkyColor(enable?sky*(v[2]*gain):sky);
            engine->SetFogColor(enable?Vec3(v[4],v[5],v[6]):fog);
            engine->SetGlobalParameter(E3DPARAM_HDR_BLOOM_AMOUNT,enable?v[16]:bloom);
            active=enable;
        }
    } m_grade;

    float StudioGain() const
    {
        const auto* v=m_link.data.environment;
        return v[0]>.5f?exp2f(clamp_tpl(v[17],-6.f,6.f)):1.f;
    }

    void Surface(IEntity& e,SceneEntity& node,const float* v)
    {
        if(!memcmp(node.surface,v,sizeof(node.surface)))return;
        const float defaults[]={1,1,1,.6f,0,0};
        if(!memcmp(defaults,v,sizeof(defaults)))
        {
            e.SetSlotMaterial(0,nullptr);
            node.instance=nullptr;
        }
        else
        {
            if(!node.instance)
            {
                IMaterial* src=e.GetRenderMaterial(0);
                if(!src)return;
                auto mgr=gEnv->p3DEngine->GetMaterialManager();
                node.instance=src->GetSubMtlCount()?mgr->CloneMultiMaterial(src):mgr->CloneMaterial(src);
                if(!node.instance)return;
                e.SetSlotMaterial(0,node.instance);
            }
            auto set=[&](IMaterial* m){Paint(m,Vec3(v[0],v[1],v[2]),v[3],v[4],v[5]);};
            int count=node.instance->GetSubMtlCount();
            if(!count)set(node.instance);
            for(int i=0;i<count;++i)set(node.instance->GetSubMtl(i));
        }
        memcpy(node.surface,v,sizeof(node.surface));
    }

    void RemoveActor(size_t i)
    {
        auto& a=m_actors[i];
        for(auto& part:a.parts) part=DetailPart();
        auto entry=m_live.find(int(i));
        if(a.id)
        {
            if(auto e=gEnv->pEntitySystem->GetEntity(a.id))
            {
                if(auto ch=e->GetCharacter(0))ch->FinishAnimationComputations();
                if(entry!=m_live.end())
                {
                    if(entry->second.nativeSlot>=0)
                        if(auto* ch=e->GetCharacter(entry->second.nativeSlot))ch->FinishAnimationComputations();
                    entry->second.nativeModifiers.clear();
                }
            }
            gEnv->pEntitySystem->RemoveEntity(a.id);
        }
        if(entry!=m_live.end() && entry->second.fill)gEnv->pEntitySystem->RemoveEntity(entry->second.fill);
        m_live.erase(int(i));
        a=Actor();
        m_link.result(int(i))=Link::Result();
        if(auto* contact=m_link.contact(int(i)))for(int j=0;j<4;++j)contact[j]={};
        if(auto* joints=m_link.jointContact(int(i)))*joints={};
        if(auto* pose=m_link.nativePose(int(i)))*pose={};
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
        if(m_link.page && m_pose)
        {
            a.jointModifier=StudioMesh::NativeJointPoseModifier::CreateClassInstance();
            auto* character=entity->GetCharacter(0);
            auto* body=Skin(*character,"body");
            a.jointModifier->Prime(*character,body?body->GetISkin():nullptr);
        }
        return true;
    }
    void SyncScene()
    {
        auto* page=m_link.page;
        auto es=gEnv->pEntitySystem;
        page->liveProps=page->liveLights=page->liveMeshes=page->liveActors=0;
        std::unordered_map<unsigned,SceneEntity> next;
        for(size_t objectIndex=0;objectIndex<m_link.data.objects.size();++objectIndex)
        {
            const auto& src=m_link.data.objects[objectIndex];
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
            if(src.kind!=6)Surface(*obj,node,src.material);
            obj->Hide(!(src.flags&1));
            Quat q(src.rot[0],src.rot[1],src.rot[2],src.rot[3]);
            q.NormalizeSafe();
            const auto* physics=objectIndex<m_link.data.bodies.size()?&m_link.data.bodies[objectIndex]:nullptr;
            if(!SyncNativeBody(*obj,node,src,physics,center,q))page->errors|=2048;
            if(src.kind==6)
            {
                SEntitySlotInfo info;
                if(obj->GetSlotInfo(0,info)&&info.pLight)
                {
                    SRenderLight lamp=info.pLight->GetLightProperties();
                    float power=src.power*StudioGain();
                    lamp.SetLightColor(ColorF(src.rgb[0]*power,src.rgb[1]*power,src.rgb[2]*power,1.f));
                    if(src.flags&32)lamp.m_Flags|=DLF_CASTSHADOW_MAPS;
                    else lamp.m_Flags&=~DLF_CASTSHADOW_MAPS;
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
        for(auto& old:m_objects)if(old.second.id)
        {
            old.second.grab.Release();
            es->RemoveEntity(old.second.id);
        }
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
