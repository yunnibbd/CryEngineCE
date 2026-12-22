    // Native scene bodies use the same entity and CryPhysics lifetime as
    // imported props. No physics state is created without the studio opt-in.
    struct SpatialHand
    {
        Link::HandFeedback feedback{};
        Vec3 world=Vec3(ZERO),offset=Vec3(ZERO);
        Quat rotation=Quat(IDENTITY),relative=Quat(IDENTITY);
        bool pressed=false,selected=false;
    } m_spatialHands[2];
    struct CharacterProxy
    {
        IPhysicalEntity* body=nullptr;
        unsigned identity=0;
        float size=0.f;
    };
    std::unordered_map<int,CharacterProxy> m_characterProxies;
    unsigned m_runtimeActor=0,m_requestedActor=~0u;
    inline static CStudio* s_nativeInteractionOwner=nullptr;
    std::unordered_map<uint64,int> m_nativeContacts;

    unsigned PhysicsSceneIdentity(const IPhysicalEntity* physical) const
    {
        if(!physical)return 0;
        for(const auto& entry:m_objects)
            if(auto* entity=gEnv->pEntitySystem->GetEntity(entry.second.id))
                if(entity->GetPhysics()==physical)return entry.first;
        for(const auto& entry:m_characterProxies)if(entry.second.body==physical)return entry.second.identity;
        return 0;
    }

    static int OnNativeCollision(const EventPhys* event)
    {
        auto* owner=s_nativeInteractionOwner;
        if(!owner)return 1;
        const auto& collision=*static_cast<const EventPhysCollision*>(event);
        const unsigned a=owner->PhysicsSceneIdentity(collision.pEntity[0]);
        const unsigned b=owner->PhysicsSceneIdentity(collision.pEntity[1]);
        if(a&&b&&a!=b && owner->m_nativeContacts.size()<2048)
            owner->m_nativeContacts[(uint64(min(a,b))<<32)|max(a,b)]=owner->m_frame;
        return 1;
    }

    void EnableNativeContacts(bool enabled)
    {
        if(enabled && s_nativeInteractionOwner!=this)
        {
            s_nativeInteractionOwner=this;
            gEnv->pPhysicalWorld->AddEventClient(EventPhysCollision::id,&OnNativeCollision,1);
        }
        else if(!enabled && s_nativeInteractionOwner==this)
        {
            if(gEnv->pPhysicalWorld)gEnv->pPhysicalWorld->RemoveEventClient(EventPhysCollision::id,&OnNativeCollision,1);
            s_nativeInteractionOwner=nullptr;m_nativeContacts.clear();
        }
    }

    void ClearSpatialInput()
    {
        for(auto& hand:m_spatialHands)hand=SpatialHand();
    }

    void ClearCharacterProxies()
    {
        if(gEnv->pPhysicalWorld)
            for(auto& entry:m_characterProxies)
                if(entry.second.body)gEnv->pPhysicalWorld->DestroyPhysicalEntity(entry.second.body);
        m_characterProxies.clear();
    }

    void ClearNativeInteraction()
    {
        EnableNativeContacts(false);
        ClearSpatialInput();
        ClearCharacterProxies();
        if(gEnv->pEntitySystem)
            for(auto& entry:m_objects)
                if(auto* entity=gEnv->pEntitySystem->GetEntity(entry.second.id))
                    if(entity->GetPhysics())entry.second.grab.Release();
    }

    bool SyncNativeBody(IEntity& entity,SceneEntity& node,const Parameters::Object& src,
                        const Parameters::BodyRequest* request,const Vec3& center,const Quat& rotation)
    {
        const auto flags=m_link.data.runtime.flags;
        const bool enabled=request && (flags&Parameters::RuntimeOptions::Physics) && src.kind!=6 && (src.flags&1);
        const bool dynamic=enabled && (request->flags&Parameters::BodyRequest::Dynamic);
        const bool moving=dynamic && ((flags&Parameters::RuntimeOptions::Running) || (flags&Parameters::RuntimeOptions::SpatialVR));
        const int desired=enabled && ((src.flags&8) || dynamic)?(moving?PE_RIGID:PE_STATIC):PE_NONE;
        const Vec3 scale(src.scale[0],src.scale[1],src.scale[2]);
        const bool teleport=!enabled || (request->flags&Parameters::BodyRequest::Teleport);
        const bool scaleChanged=(node.physicsScale-scale).GetLengthSquared()>1.e-8f;
        if(node.physicalKind!=desired || (desired!=PE_NONE && scaleChanged))
        {
            if(auto* body=entity.GetPhysics())
            {
                node.grab.Release();
                if(body->GetType()==PE_RIGID)
                {
                    pe_status_dynamics state;
                    if(body->GetStatus(&state)){node.linear=state.v;node.angular=state.w;}
                }
            }
            // Recreate the physics representation on scale/type changes only.
            // A running body's simulated transform stays authoritative.
            if(teleport || node.physicalKind==PE_NONE)entity.SetPosRotScale(center,rotation,scale);
            else entity.SetPosRotScale(entity.GetWorldPos(),entity.GetWorldRotation(),scale);
            SEntityPhysicalizeParams params;
            params.type=desired;params.nSlot=0;
            if(desired==PE_RIGID){params.mass=request->mass;params.nFlagsOR=pef_log_collisions;}
            entity.Physicalize(params);
            node.physicalKind=desired;node.physicsScale=scale;node.collisionProxy=false;
            if(desired!=PE_NONE)
            {
                auto* body=entity.GetPhysics();
                if(!body)return false;
                auto* stat=entity.GetStatObj(0);
                if(!stat || !stat->IsPhysicsExist())
                {
                    AABB bounds;entity.GetLocalBounds(bounds);
                    if(bounds.IsReset())return false;
                    pe_geomparams geometry;
                    geometry.mass=desired==PE_RIGID?request->mass:0.f;
                    if(auto* mat=entity.GetRenderMaterial(0))geometry.surface_idx=mat->GetSurfaceTypeId();
                    primitives::box box;
                    box.Basis.SetIdentity();box.bOriented=0;
                    box.center=Vec3(bounds.GetCenter().x*scale.x,bounds.GetCenter().y*scale.y,bounds.GetCenter().z*scale.z);
                    const Vec3 size=bounds.GetSize()*.5f;
                    box.size=Vec3(max(.005f,size.x*scale.x),max(.005f,size.y*scale.y),max(.005f,size.z*scale.z));
                    bool ok=false;
                    if(src.kind==4 && fabsf(box.size.x-box.size.y)<.001f && fabsf(box.size.x-box.size.z)<.001f)
                    {
                        primitives::sphere sphere;sphere.center=box.center;sphere.r=box.size.x;
                        ok=CryPhysics::AddRuntimePrimitive(*gEnv->pPhysicalWorld,*body,primitives::sphere::type,sphere,geometry);
                    }
                    else ok=CryPhysics::AddRuntimePrimitive(*gEnv->pPhysicalWorld,*body,primitives::box::type,box,geometry);
                    if(!ok)return false;
                    node.collisionProxy=true;
                }
                if(desired==PE_RIGID && !teleport)
                {
                    pe_action_set_velocity velocity;velocity.v=node.linear;velocity.w=node.angular;
                    body->Action(&velocity);
                }
            }
        }
        else if(teleport || desired==PE_NONE)
        {
            node.grab.Release();
            entity.SetPosRotScale(center,rotation,scale);
        }
        if(desired==PE_RIGID)
        {
            auto* body=entity.GetPhysics();
            if(!body)return false;
            pe_simulation_params simulation;
            simulation.mass=request->mass;simulation.maxFriction=request->friction;
            simulation.damping=.10f;simulation.maxTimeStep=1.f/120.f;
            simulation.maxLoggedCollisions=16;
            body->SetParams(&simulation);
            if(teleport)
            {
                pe_action_set_velocity velocity;velocity.v=velocity.w=ZERO;
                body->Action(&velocity);node.linear=node.angular=ZERO;
            }
        }
        return true;
    }

    void DriveNativeBodies()
    {
        auto& data=m_link.data;
        EnableNativeContacts((data.runtime.flags&Parameters::RuntimeOptions::Physics)!=0);
        if(!(data.runtime.flags&Parameters::RuntimeOptions::SpatialVR))ClearSpatialInput();
        if(m_requestedActor!=data.runtime.actor)
        {
            m_requestedActor=data.runtime.actor;m_runtimeActor=m_requestedActor;
        }
        for(size_t i=0;i<data.bodies.size();++i)
        {
            const auto& src=data.objects[i];const auto& request=data.bodies[i];
            auto found=m_objects.find(src.id);
            if(found==m_objects.end())continue;
            auto& node=found->second;
            auto* entity=gEnv->pEntitySystem->GetEntity(node.id);
            auto* body=entity?entity->GetPhysics():nullptr;
            if(!body||node.physicalKind!=PE_RIGID)continue;
            bool grabbed=(request.flags&Parameters::BodyRequest::Grab)!=0;
            Vec3 goal=m_center+Vec3(request.target[0],request.target[1],request.target[2]);
            Quat rotation=Quat::CreateRotationZ(DEG2RAD(request.yaw));
            for(const auto& hand:m_spatialHands)if(hand.feedback.object==src.id && (hand.feedback.flags&1))
            {
                goal=hand.world+hand.rotation*hand.offset;rotation=hand.rotation*hand.relative;
                grabbed=true;break;
            }
            if(grabbed)
                node.grab.Drive(*body,entity->GetWorldPos(),entity->GetWorldRotation(),goal,rotation,
                    request.mass,request.stiffness,request.damping,request.spin,request.angularDamping,gEnv->pTimer->GetFrameTime());
            else node.grab.Release();
        }
    }

    void UpdateCharacterProxies()
    {
        const auto& data=m_link.data;
        if(!(data.runtime.flags&Parameters::RuntimeOptions::Physics))
        {
            ClearCharacterProxies();return;
        }
        auto* world=gEnv->pPhysicalWorld;
        for(auto it=m_characterProxies.begin();it!=m_characterProxies.end();)
        {
            const unsigned i=unsigned(it->first);
            const bool keep=i<data.actors.size() && data.actors[i].visible>.5f && (unsigned(data.quality[i])&512) &&
                data.identity[i]==it->second.identity && fabsf(data.actors[i].size-it->second.size)<.001f;
            if(keep)++it;
            else {world->DestroyPhysicalEntity(it->second.body);it=m_characterProxies.erase(it);}
        }
        const unsigned jointIds[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,14};
        const float radius[]={.145f,.155f,.087f,.065f,.046f,.033f,.065f,.046f,.033f,.08f,.058f,.045f,.08f,.058f,.045f};
        for(unsigned i=0;i<data.actors.size();++i)
        {
            const auto& actor=data.actors[i];
            if(actor.visible<.5f || !(unsigned(data.quality[i])&512))continue;
            if(m_live.find(int(i))==m_live.end() && !data.live[i].key.empty())continue;
            const auto& joints=m_link.result(i).joints;
            Vec3 hip(joints[0][0],joints[0][1],joints[0][2]);
            Vec3 head(joints[2][0],joints[2][1],joints[2][2]);
            if((head-hip).GetLengthSquared()<.04f)continue;
            auto found=m_characterProxies.find(int(i));
            if(found==m_characterProxies.end())
            {
                pe_params_pos transform;transform.pos=m_center;transform.q.SetIdentity();
                auto* body=world->CreatePhysicalEntity(PE_STATIC,&transform,nullptr,PHYS_FOREIGN_ID_USER);
                if(!body)continue;
                bool valid=true;
                for(unsigned j:jointIds)
                {
                    primitives::sphere shape;shape.center=ZERO;shape.r=radius[j]*actor.size;
                    pe_geomparams params;params.pos=Vec3(joints[j][0],joints[j][1],joints[j][2]);
                    valid&=CryPhysics::AddRuntimePrimitive(*world,*body,primitives::sphere::type,shape,params,int(j));
                }
                if(!valid){world->DestroyPhysicalEntity(body);continue;}
                found=m_characterProxies.emplace(int(i),CharacterProxy{body,data.identity[i],actor.size}).first;
            }
            for(unsigned j:jointIds)
            {
                pe_params_part part;part.partid=int(j);
                part.pos=Vec3(joints[j][0],joints[j][1],joints[j][2]);
                part.bRecalcBBox=j==14;
                found->second.body->SetParams(&part);
            }
        }
    }

    void PublishNativeInteraction()
    {
        auto& output=m_link.runtimeFeedback();
        InterlockedIncrement(&output.stamp);
        MemoryBarrier();
        output.version=1;output.serial=unsigned(m_link.seen);output.count=0;output.actor=m_runtimeActor;
        output.contactCount=0;
        for(unsigned i=0;i<2;++i)output.hands[i]=m_spatialHands[i].feedback;
        for(const auto& entry:m_objects)
        {
            if(output.count>=512)break;
            const auto& node=entry.second;
            auto* entity=gEnv->pEntitySystem->GetEntity(node.id);
            auto* body=entity?entity->GetPhysics():nullptr;
            if(!body||node.physicalKind==PE_NONE)continue;
            auto& result=output.bodies[output.count++];
            result={};result.id=entry.first;result.flags=8|(node.physicalKind==PE_RIGID?1:0)|(node.collisionProxy?2:0)|(node.grab.active?4:0);
            const Vec3 pos=entity->GetWorldPos()-m_center;
            const Quat rot=entity->GetWorldRotation();
            memcpy(result.position,&pos.x,sizeof(result.position));
            result.rotation[0]=rot.w;memcpy(result.rotation+1,&rot.v.x,3*sizeof(float));
            pe_status_dynamics dynamics;
            if(body->GetStatus(&dynamics))
            {
                result.contacts=max(0,dynamics.nContacts);
                memcpy(result.velocity,&dynamics.v.x,sizeof(result.velocity));
            }
        }
        for(auto it=m_nativeContacts.begin();it!=m_nativeContacts.end();)
        {
            if(m_frame-it->second>6)it=m_nativeContacts.erase(it);
            else
            {
                if(output.contactCount<512)
                {
                    auto& pair=output.contacts[output.contactCount++];
                    pair[0]=unsigned(it->first>>32);pair[1]=unsigned(it->first);
                }
                ++it;
            }
        }
        MemoryBarrier();InterlockedIncrement(&output.stamp);
    }

    void UpdateSpatialInteraction(CryVR::IOpenXRDevice& device,const Quat& origin,const Vec3& translation)
    {
        if(!m_link.page || !(m_link.data.runtime.flags&Parameters::RuntimeOptions::SpatialVR)) {ClearSpatialInput();return;}
        auto* controller=device.GetController();
        auto* aux=gEnv->pRenderer->GetIRenderAuxGeom();
        const auto& head=device.GetLocalTrackingState();
        const Vec3 headOffset=head.CheckStatusFlags(eHmdStatus_PositionTracked)?head.pose.position:Vec3(0,0,1.6f);
        const Vec3 panel=translation+origin*(headOffset+Vec3(0.f,1.35f,-.36f));
        const Vec3 axis=origin*Vec3(1,0,0);
        const char* labels[]={"Previous actor","Next actor","Release"};
        AABB buttons[3];
        for(unsigned i=0;i<3;++i)
        {
            const Vec3 p=panel+axis*(float(i)-1.f)*.29f;
            buttons[i]=AABB(p-Vec3(.12f,.055f,.075f),p+Vec3(.12f,.055f,.075f));
            if(aux){aux->DrawAABB(buttons[i],true,ColorB(46,118,153,255),eBBD_Faceted);IRenderAuxText::DrawLabel(p,.8f,labels[i]);}
        }
        for(unsigned i=0;i<2;++i)
        {
            const auto id=EHmdController(i);auto& hand=m_spatialHands[i];
            const auto aim=device.GetAimTrackingState(id);
            const auto tracking=controller?controller->GetLocalTrackingState(id):HmdTrackingState();
            CryVR::SOpenXRHandJoint joints[CryVR::OpenXRHandJointCount];
            const bool fingers=device.GetHandJoints(id,joints,CryVR::OpenXRHandJointCount);
            const auto valid=eHmdStatus_OrientationTracked|eHmdStatus_PositionTracked;
            const bool tracked=tracking.CheckStatusFlags(valid);
            if(!tracked && !fingers){hand=SpatialHand();continue;}
            const QuatT pose=tracked?QuatT(tracking.pose.orientation,tracking.pose.position):joints[1].pose;
            hand.world=translation+origin*pose.t;hand.rotation=origin*pose.q;
            auto& feedback=hand.feedback;feedback.flags=1|(aim.CheckStatusFlags(valid)?2:0)|(fingers?4:0);
            const Vec3 local=hand.world-m_center;
            memcpy(feedback.position,&local.x,3*sizeof(float));
            feedback.rotation[0]=hand.rotation.w;memcpy(feedback.rotation+1,&hand.rotation.v.x,3*sizeof(float));
            feedback.grip=tracked&&controller?controller->GetTriggerValue(id,eKI_Motion_OpenVR_Grip):0.f;
            feedback.trigger=tracked&&controller?controller->GetTriggerValue(id,eKI_Motion_OpenVR_TriggerBtn):0.f;
            for(float& curl:feedback.curl)curl=feedback.grip;
            if(fingers)
            {
                for(unsigned finger=0;finger<5;++finger)
                {
                    const unsigned tip=5+finger*5;
                    const Vec3 a=(joints[tip-1].pose.t-joints[tip-2].pose.t).GetNormalizedSafe(Vec3(0,1,0));
                    const Vec3 b=(joints[tip].pose.t-joints[tip-1].pose.t).GetNormalizedSafe(a);
                    feedback.curl[finger]=clamp_tpl(acosf(clamp_tpl(a.Dot(b),-1.f,1.f))/(gf_PI*.5f),0.f,1.f);
                    if(aux)aux->DrawSphere(translation+origin*joints[tip].pose.t,max(.006f,joints[tip].radius),ColorB(91,210,190,255));
                }
                if((joints[5].pose.t-joints[10].pose.t).GetLengthSquared()<.028f*.028f)feedback.grip=1.f;
            }
            const bool pressed=feedback.grip>.65f || (hand.pressed && feedback.grip>.42f);
            const bool select=feedback.trigger>.65f || (hand.selected && feedback.trigger>.42f);
            const Vec3 rayOrigin=aim.CheckStatusFlags(valid)?translation+origin*aim.pose.position:hand.world;
            const Vec3 direction=(aim.CheckStatusFlags(valid)?origin*aim.pose.orientation:hand.rotation)*Vec3(0,1,0);
            if(aux)aux->DrawLine(rayOrigin,ColorB(90,216,210,255),rayOrigin+direction*2.4f,ColorB(90,216,210,255),2.f);
            bool haptic=false;
            if(select&&!hand.selected)
            {
                for(unsigned b=0;b<3;++b)
                {
                    Vec3 hit;
                    if(!Intersect::Ray_AABB(Ray(rayOrigin,direction),buttons[b],hit) || (hit-rayOrigin).GetLength()>3.f)continue;
                    const auto& actors=m_link.data.actors;
                    if(b<2&&!actors.empty())
                    {
                        for(unsigned j=0;j<actors.size();++j)
                        {
                            m_runtimeActor=(m_runtimeActor+actors.size()+(b==0?-1:1))%actors.size();
                            if(actors[m_runtimeActor].visible>.5f)break;
                        }
                    }
                    else if(b==2)for(auto& other:m_spatialHands)other.feedback.object=0;
                    haptic=true;break;
                }
            }
            if(pressed&&!hand.pressed)
            {
                float nearest=2.4f;unsigned object=0;
                for(const auto& entry:m_objects)
                {
                    if(entry.second.physicalKind!=PE_RIGID || m_spatialHands[i^1].feedback.object==entry.first)continue;
                    auto* entity=gEnv->pEntitySystem->GetEntity(entry.second.id);
                    if(!entity)continue;
                    AABB box;entity->GetWorldBounds(box);Vec3 hit;
                    if(!Intersect::Ray_AABB(Ray(rayOrigin,direction),box,hit))continue;
                    const float range=(hit-rayOrigin).GetLength();
                    if(range<nearest){nearest=range;object=entry.first;}
                }
                auto found=m_objects.find(object);
                if(found!=m_objects.end())if(auto* entity=gEnv->pEntitySystem->GetEntity(found->second.id))
                {
                    feedback.object=object;hand.offset=hand.rotation.GetInverted()*(entity->GetWorldPos()-hand.world);
                    hand.relative=hand.rotation.GetInverted()*entity->GetWorldRotation();haptic=true;
                }
            }
            if(!pressed&&hand.pressed){haptic|=feedback.object!=0;feedback.object=0;}
            if(haptic&&controller)const_cast<IHmdController*>(controller)->ApplyForceFeedback(id,80.f,.25f);
            hand.pressed=pressed;hand.selected=select;
        }
        PublishNativeInteraction();
    }
