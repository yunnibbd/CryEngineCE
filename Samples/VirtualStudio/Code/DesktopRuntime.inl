	// Analytic two-bone solution in character space. Clamp at the reach envelope
	// instead of stretching the limb. Pole is projected onto the bend plane.
	static void Solve(IAnimationOperatorQueue& q, const IDefaultSkeleton& s, int upper, int middle, int tip,
	                  Vec3 move, Vec3 target, const Parameters::Rig& rig, int limb, Quat parent, Vec3* chain)
	{
		if (upper < 0 || middle < 0 || tip < 0) return;
        const bool plant=limb>=2;
        const int root=limb==0?7:limb==1?11:limb==2?14:18;
        const Vec3 pole(rig.pole[limb][0],rig.pole[limb][1],rig.pole[limb][2]);
        const float weight=clamp_tpl(rig.mix[limb],0.f,1.f);
        const QuatT a = s.GetDefaultAbsJointByID(upper), b = s.GetDefaultAbsJointByID(middle), c = s.GetDefaultAbsJointByID(tip);
		const Vec3 ab = b.t - a.t, bc = c.t - b.t, delta = target - a.t - move;
		const float l = ab.GetLength(), r = bc.GetLength();
		if (min(l, r) < .001f) return;
		const float minReach=sqrtf(max(0.f,l*l+r*r+2*l*r*cosf(DEG2RAD(plant?154.f:159.f))));
        const float d = clamp_tpl(delta.GetLength(), minReach, l + r - .00001f);
		const Vec3 unit = delta.GetNormalizedSafe(Vec3(0, 0, -1));
		const float projection = (d*d + l*l - r*r) / (2*d);
		Vec3 bend = (pole - unit * unit.Dot(pole)).GetNormalizedSafe(unit.GetOrthogonal().GetNormalized());
		const Vec3 first = unit * projection + bend * sqrtf(max(0.f, l*l - projection*projection));
        const Quat fk1=parent*FK(rig,root), fk2=fk1*FK(rig,root+1);
        auto blend=[&](int bone,const Vec3& rest,const Vec3& posed,Quat fk,Quat bind){
            Quat rot=Quat::CreateSlerp(fk,Quat::CreateRotationV0V1(rest.GetNormalized(),posed.GetNormalized()),weight);
            q.PushOrientation(bone,IAnimationOperatorQueue::eOp_Override,rot*bind);
            return rot;
        };
        chain[0]=a.t+move;
        chain[1]=chain[0]+blend(upper,ab,first,fk1,a.q)*ab;
        Quat lower=blend(middle,bc,unit*d-first,fk2,b.q);
        chain[2]=chain[1]+lower*bc;
        if(plant){
            q.PushOrientation(tip,IAnimationOperatorQueue::eOp_Override,Quat::CreateSlerp(lower,Quat(IDENTITY),weight)*FK(rig,root+2)*c.q);
            int toe=s.GetJointIDByName(Bone(root+3));
            if(toe>=0)q.PushOrientation(toe,IAnimationOperatorQueue::eOp_OverrideRelative,FK(rig,root+3)*s.GetDefaultRelJointByID(toe).q);
        }
	}

    // Resolve reach targets on every evaluated pose, including playback and offline export.
    Vec3 ContactTarget(const Vec3& local,int who,float radius) const
    {
        auto& data=m_link.data;
        auto& p=data.actors[who];
        if(!(int(data.quality[who])&512))return local;
        const Vec3 origin(p.x,p.y,data.rigs[who].z);
        const Quat rot=Quat::CreateRotationZ(DEG2RAD(p.angle));
        float scale=max(.5f,p.size);
        Vec3 world=origin+rot*(local*scale);
        auto box=[&](Vec3 center,Vec3 extent,float yaw){
            Quat q=Quat::CreateRotationZ(DEG2RAD(yaw));
            Vec3 pt=q.GetInverted()*(world-center);
            extent+=Vec3(radius*scale);
            Vec3 overlap=extent-Vec3(fabsf(pt.x),fabsf(pt.y),fabsf(pt.z));
            if(min(min(overlap.x,overlap.y),overlap.z)<=0)return;
            int k=overlap.x<overlap.y?0:1;
            if(overlap.z<overlap[k])k=2;
            pt[k]=pt[k]<0?-extent[k]:extent[k];
            world=center+q*pt;
        };
        if(data.chairVisible>.5f && p.follow!=2.f){
            Vec3 chair(data.chairX,data.chairY,data.chairZ);
            box(chair+Vec3(0,0,.26f),Vec3(.26f,.255f,.26f),data.chairYaw);
            box(chair+Quat::CreateRotationZ(DEG2RAD(data.chairYaw))*Vec3(0,.196f,.79f),Vec3(.275f,.048f,.33f),data.chairYaw);
        }
        if(data.carVisible>.5f)box(Vec3(data.carX,data.carY,.65f*data.carScale),Vec3(.99f,2.22f,.65f)*data.carScale,data.carYaw);
        for(int other=0;other<int(data.actors.size());other++){
            const auto& o=data.actors[other];
            if(other==who||o.visible<.5f)continue;
            Vec3 a(o.x,o.y,(.90f-.31f*o.crouch)*o.size+data.rigs[other].z);
            Vec3 b=a+Quat::CreateRotationZ(DEG2RAD(o.angle))*Vec3(0,-.36f*sinf(DEG2RAD(data.extra[other].lean)),.54f)*o.size;
            Vec3 axis=b-a;
            Vec3 closest=a+axis*clamp_tpl(axis.Dot(world-a)/max(.001f,axis.GetLengthSquared()),0.f,1.f);
            Vec3 delta=world-closest;
            float h=.166f*o.size+scale*radius;
            if(delta.GetLengthSquared()<h*h)world=closest+delta.GetNormalizedSafe(Vec3(1,0,0))*h;
        }
        for(const auto& obj:data.objects)
        {
            if((obj.flags&9)!=9)continue;
            Quat rotBox(obj.rot[0],obj.rot[1],obj.rot[2],obj.rot[3]);
            Vec3 center(obj.pos[0],obj.pos[1],obj.pos[2]);
            Vec3 half(obj.scale[0]*obj.rgb[0]*.5f,obj.scale[1]*obj.rgb[1]*.5f,obj.scale[2]*obj.rgb[2]*.5f);
            if(obj.kind==1||obj.kind==2)center+=rotBox*Vec3(0,0,half.z);
            if(obj.kind==4)
            {
                float r=half.x+radius*scale;
                if((world-center).GetLengthSquared()<r*r)
                    world=center+(world-center).GetNormalizedSafe(Vec3(0,0,1))*r;
            }
            else
            {
                Vec3 pt=rotBox.GetInverted()*(world-center);
                Vec3 h=half+Vec3(radius*scale)-Vec3(fabsf(pt.x),fabsf(pt.y),fabsf(pt.z));
                if(min(h.x,min(h.y,h.z))<=0)continue;
                int k=h.x<h.y?0:1;
                if(h.z<h[k])k=2;
                pt[k]+=(pt[k]<0?-h[k]:h[k]);
                world=center+rotBox*pt;
            }
        }
        world.z=max(world.z,scale*radius);
        return rot.GetInverted()*(world-origin)/scale;
    }
	void DirectPose(Actor& actor, ICharacterInstance& ch, const Parameters::Person& p) const
	{
		const auto& s = ch.GetIDefaultSkeleton();
		auto& q = *actor.faceQueue;
		auto id = [&](const char* name) { return s.GetJointIDByName(name); };
		const int who = actor.index;
		const auto& ext = m_link.data.extra[who];
        auto rig=m_link.data.rigs[who];
        SpringAngles(actor,rig);
		const Vec3 drop(0, .11f*p.crouch + ext.balance, -.31f*p.crouch + .012f*ext.breath);
        const int hip=id("hip");
        if(hip<0)return;
        q.PushPosition(hip,IAnimationOperatorQueue::eOp_Override,s.GetDefaultAbsJointByID(hip).t+drop);
        Quat torso(IDENTITY),hips(IDENTITY);
        Vec3 trans=drop;
        auto pivot=[&](int k,Quat change,Quat& rot,Vec3& translation){
            int b=id(Bone(k));if(b<0)return;
            const QuatT rest=s.GetDefaultAbsJointByID(b);
            Vec3 before=rot*rest.t+translation;
            rot=rot*change;
            translation=before-rot*rest.t;
            q.PushOrientation(b,IAnimationOperatorQueue::eOp_Override,rot*rest.q);
        };
        for(int k=0;k<=3;k++){
            Quat rot=FK(rig,k);
            if(k==2)rot=Quat::CreateRotationZ(DEG2RAD(ext.turn))*Quat::CreateRotationX(DEG2RAD(ext.lean))*rot;
            pivot(k,rot,torso,trans);
            if(!k)hips=torso;
        }
        Quat neck=torso;Vec3 neckShift=trans;
        pivot(4,FK(rig,4),neck,neckShift);
		const int head = id("head");
		float yaw = p.headYaw, tilt = p.headTilt;
		const int lookAt = int(ext.lookAt) - 1;
		if (lookAt >= 0 && lookAt < int(m_link.data.actors.size()) && lookAt != who && m_link.data.actors[lookAt].visible > .5f)
		{
			const auto& other = m_link.data.actors[lookAt];
			const Vec3 dir = Quat::CreateRotationZ(DEG2RAD(-p.angle-ext.turn)) *
				Vec3(other.x-p.x, other.y-p.y, (1.64f-.31f*other.crouch)*other.size + m_link.data.rigs[lookAt].z - rig.z - (1.64f-.31f*p.crouch)*p.size);
			yaw = clamp_tpl(RAD2DEG(atan2f(dir.x,-dir.y)), -62.f, 62.f);
			tilt = clamp_tpl(-RAD2DEG(atan2f(dir.z,max(.01f,dir.GetLength2D()))), -30.f, 30.f);
		}
		const Quat aim = neck * FK(rig,5) * Quat::CreateRotationZ(DEG2RAD(yaw)) * Quat::CreateRotationX(DEG2RAD(tilt));
		auto& frame=actor.sim.pose;
		frame.hip=drop;
		frame.root=Vec3(p.x,p.y,rig.z)/max(.5f,p.size);
		frame.yaw=Quat::CreateRotationZ(DEG2RAD(p.angle));
		frame.torso=torso;
		frame.torsoTranslation=trans;
		frame.aim=aim;
		frame.head=neck*Vec3(0,.02f,1.622f)+neckShift;
		if (head >= 0)
			q.PushOrientation(head,IAnimationOperatorQueue::eOp_Override,aim * s.GetDefaultAbsJointByID(head).q);
		for (const char* eye : {"rEye","lEye"})
		{
			const int bone = id(eye);
			if (bone >= 0)
				q.PushOrientation(bone,IAnimationOperatorQueue::eOp_Override,aim * Quat::CreateRotationZ(DEG2RAD(ext.eyeYaw))
				                  * Quat::CreateRotationX(DEG2RAD(ext.eyePitch)) * s.GetDefaultAbsJointByID(bone).q);
		}

		for (int side : {-1, 1})
		{
			auto joint = [&](const char* suffix) { string n(side < 0 ? "r" : "l"); n += suffix; return id(n.c_str()); };
			const float lift = side < 0 ? p.raiseR : p.raiseL;
			const float rad = DEG2RAD(71.f - lift * 137.f);
			Quat collar=torso;
            Vec3 offset=trans;
            pivot(side<0?6:10,FK(rig,side<0?6:10),collar,offset);
            const Vec3 shoulder=s.GetDefaultAbsJointByID(joint("Shldr")).t;
            const Vec3 shift=collar*shoulder+offset-shoulder;
			Vec3 to = Vec3(side * (.14f + .46f*cosf(rad)), -.078f - .085f*sinf(lift*gf_PI) + side*p.step*.18f, 1.46f - .46f*sinf(rad)) + shift;
			if (side < 0 && p.follow > .5f)
			{
				const auto& scene = m_link.data;
				if (p.follow > 2.5f)
					to = Quat::CreateRotationZ(DEG2RAD(-p.angle))*(Vec3(p.handX,p.handY,p.handZ)-Vec3(p.x,p.y,rig.z)) / max(.5f,p.size);
				else if (p.follow > 1.5f && scene.chairVisible > .5f)
				{
					const Vec3 prop = Vec3(scene.chairX,scene.chairY,scene.chairZ) + Quat::CreateRotationZ(DEG2RAD(scene.chairYaw))*Vec3(0,.196f,1.11f);
					to = Quat::CreateRotationZ(DEG2RAD(-p.angle))*(prop - Vec3(p.x,p.y,rig.z)) / max(.5f,p.size);
				}
				else if (p.follow < 1.5f)
					to = Vec3(p.handX,p.handY,p.handZ);
			}
			if (side > 0 && p.leftPin > .5f)
			{
				to = Vec3(p.leftX,p.leftY,p.leftZ);
				if (p.leftPin > 1.5f)
					to = Quat::CreateRotationZ(DEG2RAD(-p.angle))*(to-Vec3(p.x,p.y,rig.z)) / max(.5f,p.size);
			}
			to=ContactTarget(Reach(actor,side>0,to,rig),who,.045f);
			Solve(q,s,joint("Shldr"),joint("ForeArm"),joint("Hand"),shift,to,rig,side>0,collar,frame.arm[side>0]);
			const int hand = joint("Hand");
			if (hand >= 0)
				q.PushOrientation(hand, IAnimationOperatorQueue::eOp_OverrideRelative,
					FK(rig,side<0?9:13)*Quat::CreateRotationX(DEG2RAD(side < 0 ? ext.wristR : ext.wristL))*s.GetDefaultRelJointByID(hand).q);

			int foot = joint("Foot");
			if (foot >= 0)
			{
				Vec3 pos = s.GetDefaultAbsJointByID(foot).t + Vec3(0, side*.23f*p.step, max(0.f,side*p.lift)*.125f);
				if (side < 0 && p.footPin > .5f) pos = Vec3(p.footX,p.footY,p.footZ);
				if (side > 0 && p.leftFootPin > .5f) pos = Vec3(p.leftFootX,p.leftFootY,p.leftFootZ);
				if ((side < 0 ? p.footPin : p.leftFootPin) > 1.5f)
					pos = Quat::CreateRotationZ(DEG2RAD(-p.angle))*(pos-Vec3(p.x,p.y,rig.z)) / max(.5f,p.size);
				pos=ContactTarget(Reach(actor,2+int(side>0),pos,rig),who,.054f);
				pos.z = max(pos.z, .0636f);
				const Vec3 thigh=s.GetDefaultAbsJointByID(joint("Thigh")).t-s.GetDefaultAbsJointByID(hip).t;
                Solve(q,s,joint("Thigh"),joint("Shin"),foot,drop+hips*thigh-thigh,pos,rig,2+int(side>0),hips,frame.leg[side>0]);
			}
			for (int digit=0;digit<5;++digit)
			{
				for (int knuckle = 1; knuckle <= 3; ++knuckle)
				{
					string name; name.Format("%s%d", Digit(digit), knuckle);
                    const int finger=(side>0?5:0)+digit;
                    const float curl=clamp_tpl((digit?(side<0?p.grip:ext.gripL):0.f)+rig.curl[finger],-.45f,1.75f);
                    const float spread=knuckle==1?rig.spread[finger]:0;
					int bone = joint(name.c_str());
					if (bone >= 0)
						q.PushOrientation(bone, IAnimationOperatorQueue::eOp_OverrideRelative,
							Quat::CreateRotationZ(DEG2RAD(side*spread))*Quat::CreateRotationY(DEG2RAD(side*45.f*curl)) * s.GetDefaultRelJointByID(bone).q);
				}
			}
		}
        HoldJoints(actor,rig,s,*ch.GetISkeletonPose());
	}

	void Prop(int slot, const char* name, const char* file, Vec3 pos, float rotation, float scale, bool visible)
	{
		auto& es = *gEnv->pEntitySystem;
		IEntity* ob = es.GetEntity(m_furniture[slot]);
		if (!ob && visible)
		{
			SEntitySpawnParams args;
			args.pClass = es.GetClassRegistry()->GetDefaultClass();
			args.sName = name;
			args.vPosition = m_center + pos;
			ob = es.SpawnEntity(args);
			if (!ob) { m_link.page->errors |= 4; return; }
			m_furniture[slot] = ob->GetId();
			if (ob->LoadGeometry(0, file) < 0) m_link.page->errors |= 4;
			CryLogAlways("[Studio] %s geometry=%p", name, ob->GetStatObj(0));
		}
		if (ob)
		{
			ob->Hide(!visible);
			ob->SetPosRotScale(m_center+pos, Quat::CreateRotationZ(DEG2RAD(rotation)), Vec3(scale));
		}
	}

	// Resolve the full change before detaching anything. Only the affected skin slots
	// change, leaving the skeleton, modifier queue and unaffected material copies alive.
	bool ChangeWardrobe(IEntity& entity, Actor& actor, const Look& look, int hair, int pants, int shoes,int kit,bool strand)
	{
		auto& ch = *entity.GetCharacter(0);
		auto& mgr = *ch.GetIAttachmentManager();
		const char* tops[] = {"vs_shirt","vs_jumper","vs_newport","vs_denimtop","vs_dressshirt","vs_blazer","vs_waistcoat"};
		const char* bottoms[] = {"vs_jeans","vs_slacks","vs_knitpants","vs_suitpants"};
		const char* styles[] = {"motion_hair","fancy","soleil","vs_bob","vs_bun","vs_curls","vs_long","vs_half","vs_medium","vs_bangs","vs_wavy","vs_lexi","vs_simone","vs_chace","vs_omri"};
		const char* caps[] = {"base","fancybase","soleilbase"};
		const int style = clamp_tpl(hair,1,15)-1;
		stack_string suit,fiber;
		suit.Format("outfit%02d",kit);
		fiber.Format("fiber%02d",style+1);
		struct Slot
		{
			const char* name;
			const char* resource;
			_smart_ptr<IMaterial>* dye;
			IAttachment* handle = nullptr;
			ISkin* replacement = nullptr;
			_smart_ptr<IMaterial> mat;
		};
		Slot slots[] = {
			{"body",kit?"vs_liner":(look.jumper==2 || look.jumper>=4) ? "vs_coveredbody" : "vs_body",&actor.skin},
			{"top",kit?suit.c_str():tops[clamp_tpl(look.jumper,0,6)],&actor.cloth},
			{"jeans",bottoms[clamp_tpl(pants,0,3)],&actor.dyed[0]},
			{"shoes",shoes ? "vs_sneakers" : "shoes",&actor.dyed[1]},
			{"hair",strand?fiber.c_str():styles[style],&actor.dyed[2]},
			{"base",caps[min(2,style)],&actor.dyed[3]},
			{"hair2",strand?nullptr:style==2 ? "soleil2" : (style==13 ? "vs_chace2" : nullptr),&actor.dyed[4]}
		};
		ch.FinishAnimationComputations();
		// A wardrobe cut can dispose of the last material using a texture.
		// Finish queued draws before replacing those bindings. Never fence a pose update.
		gEnv->pRenderer->FlushRTCommands(true, true, true);
		for (auto& slot : slots)
		{
			slot.handle = mgr.GetInterfaceByName(slot.name);
			if (!slot.resource) continue;
			stack_string name;
			name.Format("objects/studio/%s.skin",slot.resource);
			if (slot.handle && slot.handle->GetIAttachmentSkin())
			{
				auto* current = slot.handle->GetIAttachmentSkin()->GetISkin();
				if (current && !stricmp(current->GetModelFilePath(),name.c_str())) continue;
			}
			slot.replacement = gEnv->pCharacterManager->LoadModelSKIN(name.c_str(),0);
			name.Format("objects/studio/%s",slot.resource);
			slot.mat = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial(name.c_str(),false);
			if (!slot.replacement || !slot.mat) return false;
		}
		// Material lookup may queue RT_CreateDeviceTexture. Publish the new slots
		// only after those requests have consumed their source texture layouts.
		gEnv->pRenderer->FlushRTCommands(true, true, true);
		for (auto& slot : slots)
		{
			if (!slot.replacement) continue;
			if (!slot.handle)
			{
				slot.handle = mgr.CreateAttachment(slot.name,CA_SKIN);
				if (!slot.handle) return false;
				slot.handle->SetFlags(mgr.GetInterfaceByName("hair")->GetFlags());
			}
			CSKINAttachment* replacement = new CSKINAttachment();
			replacement->SetReplacementMaterial(slot.mat,0);
			slot.handle->AddBinding(replacement,slot.replacement,CA_CharEditModel);
			if (!slot.handle->GetIAttachmentSkin() || slot.handle->GetIAttachmentSkin()->GetISkin()!=slot.replacement)
				return false;
			*slot.dye = nullptr;
		}
		if (auto* second = mgr.GetInterfaceByName("hair2")) second->HideAttachment(strand || (style!=2 && style!=13));
		mgr.GetInterfaceByName("jeans")->HideAttachment(kit!=0);
		mgr.GetInterfaceByName("shoes")->HideAttachment(kit==2 || kit==12 || kit==17 || kit==24 || kit>=26);
		Apply(ch,look);
		if (m_trace)
			CryLogAlways("[StudioSwap] %s rig=%p body=%p style=%d%d%d%d",entity.GetName(),&ch,
			             Skin(ch,"body")->GetIVertexAnimation(),hair,look.jumper,pants,shoes);
		return true;
	}

	void SetDetails(ICharacterInstance& ch, const Parameters::Details& detail, const Parameters::Details& prev, bool force)
	{
		for (const char* name : {"body","jeans","top"})
		{
			auto* slot = Skin(ch, name);
			// Optional garment targets are looked up in this mesh only.
			const int count = !strcmp(name,"body") ? 216 : 16;
			for (int j=0; j<count; ++j)
			{
				const float w = detail.shapes[j];
				if (force ? w == 0.f : w == prev.shapes[j]) continue;
				stack_string channel;
				channel.Format("StudioCh%03d",j);
				slot->GetIVertexAnimation()->OverrideFrameWeightByName(slot->GetISkin(),channel.c_str(),clamp_tpl(w,-1.f,1.f));
			}
		}
	}

	void Tint(ICharacterInstance& ch, Actor& actor, const Parameters::Person& p, const Parameters::Details& ext)
	{
		auto material = [&](const char* what, _smart_ptr<IMaterial>& copy) {
			auto obj = ch.GetIAttachmentManager()->GetInterfaceByName(what)->GetIAttachmentObject();
			if (!copy && obj && obj->GetReplacementMaterial())
			{
				copy = gEnv->p3DEngine->GetMaterialManager()->CloneMultiMaterial(obj->GetReplacementMaterial());
				if (copy) obj->SetReplacementMaterial(copy);
			}
		};
		material("top",actor.cloth);
		material("body",actor.skin);
		auto multiply = [](IMaterial* mat, const float* rgb, Vec3 original = Vec3(1.f))
		{
			Vec3 dye(original.x*rgb[0],original.y*rgb[1],original.z*rgb[2]);
			if (mat) mat->SetGetMaterialParamVec3("diffuse",dye,false);
		};
		int index = 0;
		for (const char* name : {"jeans","shoes","hair","base","hair2"})
		{
			const int which = index++;
			if (!Skin(ch,name)) continue;
			auto& copy = actor.dyed[which];
			material(name,copy);
			if (!copy) continue;
			const float* channels = which == 0 ? ext.trouser : (which == 1 ? ext.footwear : ext.hair);
			for (int j=0; j<copy->GetSubMtlCount(); ++j)
			{
				auto* sub = copy->GetSubMtl(j);
				if (!sub) continue;
				const Vec3 base = which < 2 ? Vec3(1.f) : (!strcmp(sub->GetName(),"base") ? Vec3(.037f,.014f,.009f) : Vec3(.38f,.40f,.39f));
				if (which==2 && strstr(Skin(ch,"hair")->GetISkin()->GetModelFilePath(),"fiber"))
					multiply(sub,channels,Vec3(.090f,.044f,.026f)*(.72f+.25f*j));
				else if (p.hair>=4 && p.hair<=13 && which==2)
					multiply(sub,channels,Vec3(.10f,.048f,.026f)*(.6f+.25f*j));
				else multiply(sub,channels,base);
			}
		}
		Vec3 dye(p.tintR,p.tintG,p.tintB);
		if (actor.cloth && strstr(Skin(ch,"top")->GetISkin()->GetModelFilePath(),"outfit"))
		{
			auto* original=Skin(ch,"top")->GetISkin()->GetIMaterial(0);
			if (original && original->GetSubMtlCount()==actor.cloth->GetSubMtlCount())
				for(int j=0;j<actor.cloth->GetSubMtlCount();++j)
				{
					Vec3 base=Vec3(.82f);
					auto* mat=original->GetSubMtl(j);
					if(mat)mat->SetGetMaterialParamVec3("diffuse",base,true);
					multiply(actor.cloth->GetSubMtl(j),&p.tintR,base);
				}
		}
		else if (actor.cloth && actor.cloth->GetSubMtlCount() && actor.cloth->GetSubMtl(0))
		{
			const int target=p.jumper>=5 && actor.cloth->GetSubMtlCount()>1 ? 1 : 0;
			if (auto* sub=actor.cloth->GetSubMtl(target)) sub->SetGetMaterialParamVec3("diffuse",dye,false);
		}
		if (actor.skin)
			for (int j=0; j<actor.skin->GetSubMtlCount(); ++j)
				if (auto sub = actor.skin->GetSubMtl(j))
				{
					string n = sub->GetName();
					if (n=="eye") multiply(sub,ext.eyes);
					if (n=="face" || n=="skin" || n=="arms")
					{
						Vec3 tone = n=="skin" ? Vec3(.4f,.202f,.145f)*p.skin : Vec3(p.skin);
						sub->SetGetMaterialParamVec3("diffuse",tone,false);
					}
				}
		for (auto part : {"hair","base"})
			ch.GetIAttachmentManager()->GetInterfaceByName(part)->HideAttachment(p.hair < .5f);
	}

	void Simulate(Actor& actor,ICharacterInstance& ch,int index,float dt,bool reset,bool refresh)
	{
		auto& sim=actor.sim;
		auto& packet=*m_link.page;
		const auto& p=m_link.data.actors[index];
		const auto& controls=m_link.data.extra[index];
		auto& stats=m_link.result(index).stats;
		if (dt<=0 && !reset && !refresh) return;
		const CTimeValue started=gEnv->pTimer->GetAsyncTime();
		auto reduced=controls;
		if (int(m_link.data.quality[index])&4) reduced.hairGain=0;
		if (int(m_link.data.quality[index])&1) reduced.tissue=0;
		sim.Advance(p,reduced,clamp_tpl(m_link.data.reserved[0],0.f,2.f),dt,reset,stats);
		const bool force=refresh || stats.reset>0;
		auto* body=Skin(ch,"body");
		auto* top=Skin(ch,"top");
		auto* pants=Skin(ch,"jeans");
		auto* hair=Skin(ch,"hair");
		auto* overlay=(p.hair==3 || p.hair==14) ? Skin(ch,"hair2") : nullptr;
		int written=0;
		auto set=[&](IAttachmentSkin* part,const char* key,float weight)
		{
			if (part) part->GetIVertexAnimation()->OverrideFrameWeightByName(part->GetISkin(),key,weight);
		};
		auto drive=[&](float value,const char* stem,int n,IAttachmentSkin* a,IAttachmentSkin* b=nullptr,IAttachmentSkin* c=nullptr)
		{
			auto& prev=sim.previous[written++];
			float w=clamp_tpl(value,-1.f,1.f);
			if (fabsf(w)<.0001f) w=0.f;
			if (!force && fabsf(w-prev)<.00005f) return;
			prev=w;
			stack_string label;
			if (n>=0) label.Format("%s%02d",stem,n);
			else label=stem;
			set(a,label.c_str(),w);set(b,label.c_str(),w);set(c,label.c_str(),w);
		};
		for (int i=0;i<SurfaceSolver::Points;++i)
		{
			drive(sim.flesh.x[i]/.028f,"VSFlex",i,body,top,pants);
			drive(sim.panel.x[i]/.045f,"VSPanel",i,top,pants);
			drive(sim.coat.x[i]/.038f,"VSCoat",i,top);
			const Vec3 delta=sim.guideOutput[i]/SurfaceSolver::GuideRange;
			for (int a=0;a<3;++a)
				drive(delta[a],"VSGuide",3*i+a,hair,overlay);
		}
		for (int i=0;i<2;++i)
		{
			const char* name=i?"VSJointL":"VSJointR";
			drive(sim.sleeve[i]/.024f,name,-1,top);
			drive(sim.knee[i]/.024f,name,-1,pants);
		}
		if (index==0)
		{
			packet.spare[0]=sim.hairSpeed;
			packet.spare[1]=sim.clothSpeed;
		}
		stats.timeUS=float((gEnv->pTimer->GetAsyncTime()-started).GetSeconds()*1.e6);
	}

	void Desktop(float dt)
	{
		auto& data = m_link.data;
		auto* page = m_link.page;
		auto previous = data;
		const bool initial = m_link.seen == 0;
		const bool changed = m_link.Read();
        // A close request contains the last pose as part of the packet.
        // Leave that pose submitted and let the after-render hook perform
        // the synchronized shutdown without dispatching another cloth solve.
        if(!m_link.seen || data.quit>.5f)return;
        m_assemblyPending=false;
        PollAbandonedRigs();
        if(changed)
        {
            for(size_t j=data.actors.size();j<m_actors.size();++j)RemoveActor(j);
            m_actors.resize(data.actors.size());
            previous.resize(data.actors.size());
        }
		// One offline sample spans several renderer frames. Advance springs only
		// when a new output frame arrives so capture latency cannot alter motion.
		const float surfaceDt = data.outputStep > 0.f
			? (data.capture != previous.capture ? min(.1f,data.outputStep) : 0.f) : dt;
		++page->tick;
		page->fps = page->fps*.92f + .08f / max(.001f,dt);
		if (changed)
		{
			page->errors = 0;
            bool lighting=initial || memcmp(data.environment,previous.environment,sizeof(data.environment));
            if(lighting)m_grade.Apply(data.environment);
            m_portraitLights.Apply(&data);
            SyncScene();
			Prop(2, "Studio Cove", "objects/studio/cove.cgf", Vec3(ZERO), 0.f, 1.f, !m_atelier && data.reserved[2] > .5f && data.distance < 6.9f);
			Prop(0, "Studio Chair", "objects/studio/chair.cgf", Vec3(data.chairX,data.chairY,data.chairZ), data.chairYaw, 1.f, data.chairVisible>.5f);
			Prop(1, "Studio Car", "objects/studio/sedan.cgf", Vec3(data.carX,data.carY,0), data.carYaw, max(.1f,data.carScale), data.carVisible>.5f);
			for (int j=0; j<4; ++j)
			{
				const auto& l = data.lights[j];
				if (!lighting && !memcmp(&l, &previous.lights[j], sizeof(l))) continue;
				if (auto lamp = gEnv->pEntitySystem->GetEntity(m_lamps[j]))
				{
					lamp->Hide(l.enabled<.5f);
					lamp->SetPos(m_center + Vec3(l.x,l.y,l.z));
					SEntitySlotInfo info;
					if (lamp->GetSlotInfo(0,info) && info.pLight)
					{
						SRenderLight light = info.pLight->GetLightProperties();
						float level=l.level*StudioGain();
                        light.SetLightColor(ColorF(l.r*level,l.g*level,l.b*level,1.f));
						info.pLight->SetLightProperties(light);
					}
					else page->errors |= 8;
				}
			}
			if (data.capture != previous.capture)
			{
				m_link.screenshot = int(data.capture);
				m_link.captureAt = m_frame+20;
			}
		}
        DriveNativeBodies();
        for (int i=0; i<int(data.actors.size()); ++i)
        {
            const bool identity=changed && !initial && data.identity[i]!=previous.identity[i];
            if(!data.live[i].key.empty())
            {
                if(!UpdateLive(i,changed))page->errors|=256;
                continue;
            }
            if(identity || m_live.find(i)!=m_live.end())RemoveActor(i);
            const bool first=initial || identity || !m_actors[i].id;
            if(!m_actors[i].id && !CreateActor(i)){page->errors|=1;continue;}
            Actor& actor = m_actors[i];
			auto* e = gEnv->pEntitySystem->GetEntity(actor.id);
			if (!e) { page->errors |= 1; continue; }
			const auto& p = data.actors[i];
			bool forceSurface=false;
			if (changed)
			{
				e->Hide(p.visible < .5f);
				e->SetPosRotScale(m_center + Vec3(p.x,p.y,data.rigs[i].z), Quat::CreateRotationZ(DEG2RAD(p.angle)), Vec3(clamp_tpl(p.size,.5f,1.6f)));
				const auto& detail = data.extra[i];
				const auto& prev = previous.extra[i];
				Look next{int(p.jumper),p.width,p.smile,p.blink,p.face,p.build};
				const int kit=clamp_tpl(int(data.outfit[i])%32,0,28);
                const unsigned quality=unsigned(data.quality[i]);
                const Quat orbit=Quat::CreateRotationZ(DEG2RAD(data.yaw))*Quat::CreateRotationX(DEG2RAD(-data.pitch));
                const Vec3 eye=Vec3(data.x,data.y,data.z)+orbit*Vec3(0,-data.distance,0);
                const float range=(eye-Vec3(p.x,p.y,1.58f*p.size+data.rigs[i].z)).GetLength()/max(.5f,p.size);
                // Screen size with hysteresis: a camera near the threshold must not keep swapping skins.
                const float scale=tanf(DEG2RAD(clamp_tpl(data.fov,16.f,80.f)*.5f))/tanf(DEG2RAD(19.f));
                const bool strand=(quality&4)!=0 && p.hair>.5f && (!(quality&256) || range*scale < (actor.precise?6.7f:5.85f));
                const bool rebound = kit!=int(previous.outfit[i])%32 || strand!=actor.precise ||
					(first && (kit||strand)) || next.jumper != actor.current.jumper || detail.pants!=prev.pants || detail.shoes!=prev.shoes ||
					max(1,int(p.hair)) != (first ? 1 : max(1,int(previous.actors[i].hair)));
				const bool refresh = first || rebound || memcmp(&p.width, &previous.actors[i].width, 5 * sizeof(float));
				forceSurface=refresh;
				if (rebound)
				{
					if (!ChangeWardrobe(*e,actor,next,int(p.hair),int(detail.pants),int(detail.shoes),kit,strand))
					{
						if(kit||strand){page->errors|=2;continue;}
						if (!Bind(*e,next,int(p.hair),int(detail.pants),int(detail.shoes))) { page->errors |= 2; continue; }
						actor.cloth = nullptr; actor.skin = nullptr;
						for (auto& mat : actor.dyed) mat = nullptr;
						CryLogAlways("[Studio] fallback bind %s",e->GetName());
					}
				}
				else if (refresh)
					Apply(*e->GetCharacter(0),next);
                actor.precise=strand;
                if(refresh || (int(data.quality[i])^int(previous.quality[i]))&128)
                {
                    for(const char* partName:{"top","jeans","hair","body"})
                    {
                        auto* part=Skin(*e->GetCharacter(0),partName);
                        if(!part || !part->GetISkin())continue;
                        auto weight=[&](const char* name,float amount)
                        {
                            part->GetIVertexAnimation()->OverrideFrameWeightByName(part->GetISkin(),name,amount);
                        };
                        if(!strcmp(partName,"body"))
                        {
                            weight("StudioCrease",clamp_tpl(.12f+.87f*p.smile+.42f*p.blink,0.f,1.f));
                            const float lids=clamp_tpl(.092f+.908f*p.blink,0.f,1.f);
                            weight("PHMEyesClosedL",lids);
                            weight("PHMEyesClosedR",lids);
                        }
                        else if(!strcmp(partName,"hair")){if(strand)weight("StudioRoots",1.f);}
                        else weight("StudioLayerGap",(quality&128)?1.f:0.f);
                    }
                }
				if (refresh || memcmp(detail.shapes,prev.shapes,sizeof(detail.shapes)))
					SetDetails(*e->GetCharacter(0),detail,prev,refresh);
				if(refresh||data.outfit[i]!=previous.outfit[i])
				{
					const int form=clamp_tpl(int(data.outfit[i])/32,0,37);
					for(const auto name:{"body","top","jeans","hair","hair2"})
					{
						auto* part=Skin(*e->GetCharacter(0),name);
						if(!part || !part->GetISkin())continue;
						for(int k=name[0]=='h'?10:1;k<=37;++k)
						{
							stack_string label;
							label.Format("StudioForm%02d",k);
							part->GetIVertexAnimation()->OverrideFrameWeightByName(part->GetISkin(),label.c_str(),form==k?1.f:0.f);
						}
					}
				}
				if (first || rebound || memcmp(&p.tintR, &previous.actors[i].tintR, 6 * sizeof(float)) ||
				    memcmp(detail.trouser,prev.trouser,12*sizeof(float)))
					Tint(*e->GetCharacter(0),actor,p,detail);
				actor.current = next;
			}
			if (p.visible < .5f)
			{
				actor.nativePending=false;
				actor.poseWait=0;
				if(auto* joints=m_link.jointContact(i))*joints={};
				if(auto* native=m_link.nativePose(i))*native={};
				if(auto* contacts=m_link.contact(i))for(unsigned j=0;j<4;++j)contacts[j]={};
				m_link.result(i).stats=SurfaceStats();
				for(int j=0;j<4;++j){m_link.result(i).mesh[j]=StudioMesh::Stats();m_link.result(i).compute[j]={};}
				continue;
			}
            actor.snap=first || previous.reserved[1]!=data.reserved[1] || previous.actors[i].visible!=p.visible;
            actor.elapsed=surfaceDt;
            if(changed || surfaceDt>0.f || !actor.poseRequest)
                ++actor.poseRequest;
            const bool reset=first || data.quality[i]!=previous.quality[i] || data.outfit[i]!=previous.outfit[i] ||
                data.reserved[1]!=previous.reserved[1] || p.visible!=previous.actors[i].visible || p.jumper!=previous.actors[i].jumper ||
                p.hair!=previous.actors[i].hair || data.extra[i].pants!=previous.extra[i].pants || p.size!=previous.actors[i].size;
            actor.nativeDt=actor.nativePending?min(.1f,actor.nativeDt+surfaceDt):surfaceDt;
            actor.nativeReset=reset || (actor.nativePending && actor.nativeReset);
            actor.nativeRefresh=forceSurface || (actor.nativePending && actor.nativeRefresh);
            actor.nativePending=true;
            UpdatePose(actor);
		}
	}

    static void ReadSurfacePose(SurfacePose& frame,const IDefaultSkeleton& skeleton,const ISkeletonPose& pose)
    {
        const int hip=skeleton.GetJointIDByName("hip"),chest=skeleton.GetJointIDByName("chest"),head=skeleton.GetJointIDByName("head");
        if(hip>=0)frame.hip=pose.GetAbsJointByID(hip).t-skeleton.GetDefaultAbsJointByID(hip).t;
        if(chest>=0)
        {
            const auto& bind=skeleton.GetDefaultAbsJointByID(chest);
            const auto& current=pose.GetAbsJointByID(chest);
            frame.torso=current.q*bind.q.GetInverted();
            frame.torsoTranslation=current.t-frame.torso*bind.t;
        }
        if(head>=0)
        {
            const auto& bind=skeleton.GetDefaultAbsJointByID(head);
            const auto& current=pose.GetAbsJointByID(head);
            frame.aim=current.q*bind.q.GetInverted();
            frame.head=current.t+frame.aim*(Vec3(0,.02f,1.622f)-bind.t);
        }
        static const char* arms[2][3]={{"rShldr","rForeArm","rHand"},{"lShldr","lForeArm","lHand"}};
        static const char* legs[2][3]={{"rThigh","rShin","rFoot"},{"lThigh","lShin","lFoot"}};
        for(unsigned side=0;side<2;++side)
            for(unsigned j=0;j<3;++j)
            {
                int arm=skeleton.GetJointIDByName(arms[side][j]),leg=skeleton.GetJointIDByName(legs[side][j]);
                if(arm>=0)frame.arm[side][j]=pose.GetAbsJointByID(arm).t;
                if(leg>=0)frame.leg[side][j]=pose.GetAbsJointByID(leg).t;
            }
    }

    void FinishDesktop()
    {
        auto& data=m_link.data;
        auto* page=m_link.page;
        DrawHandles();
        bool ready=!m_assemblyPending;
        for(int i=0;i<int(data.actors.size());++i)
        {
            Actor& actor=m_actors[i];
            if(m_trace)
            {
                const auto imported=m_live.find(i);
                if(imported!=m_live.end())
                    if(auto* e=gEnv->pEntitySystem->GetEntity(actor.id))
                        if(auto* telemetry=m_link.nativePose(i))imported->second.ReportNative(*e,*telemetry);
            }
            if(!actor.nativePending)continue;
            auto* e=gEnv->pEntitySystem->GetEntity(actor.id);
            auto* ch=e?e->GetCharacter(0):nullptr;
            if(!ch || !actor.jointModifier){page->errors|=1024;continue;}
            const auto completed=actor.jointModifier->Read();
			const auto& skel = ch->GetIDefaultSkeleton();
			auto* pose = ch->GetISkeletonPose();
            auto* telemetry=m_link.nativePose(i);
            if(telemetry)
            {
                telemetry->requested=actor.poseRequest;telemetry->completed=completed.request;
                telemetry->bodySamples=completed.bodySamples;telemetry->refinements=completed.refinements;
            }
            if(!completed.valid || completed.request!=actor.poseRequest || completed.pose.size()!=skel.GetJointCount())
            {
                if(telemetry)telemetry->missed=++actor.poseMisses;
                else ++actor.poseMisses;
                if(++actor.poseWait==3)
                    CryLogAlways("[Studio] native pose unavailable for actor %d (request %u, completed %u, valid %d)",i,actor.poseRequest,completed.request,int(completed.valid));
                if(actor.poseWait>2)page->errors|=1024;
                else ready=false;
                continue;
            }
            actor.poseWait=0;
            float delta=0.f,angle=0.f;
            for(unsigned j=0;j<completed.pose.size();++j)
            {
                const auto& actual=pose->GetAbsJointByID(j);
                delta=max(delta,(actual.t-completed.pose[j].t).GetLength());
                const Quat difference=actual.q*completed.pose[j].q.GetInverted();
                angle=max(angle,RAD2DEG(2.f*atan2f(difference.v.GetLength(),fabsf(difference.w))));
            }
            ReadSurfacePose(actor.sim.pose,skel,*pose);
            Simulate(actor,*ch,i,actor.nativeDt,actor.nativeReset,actor.nativeRefresh);
            const unsigned meshRequest=MeshStep(actor,*ch,i,actor.nativeDt,actor.nativeReset ||
                (m_link.result(i).stats.reset>0 && actor.nativeDt>0.f));
            if(auto* contacts=m_link.jointContact(i))
            {
                *contacts=completed.feedback;
                contacts->seq=actor.seq;
            }
            if(telemetry)
            {
                telemetry->surfaceSeq=actor.seq;telemetry->meshRequest=meshRequest;
                telemetry->jointDeltaMM=delta*1000.f;telemetry->jointDeltaDeg=angle;telemetry->missed=actor.poseMisses;
            }
            actor.nativePending=false;
			static const char* joints[] = {"hip","chest","head","rShldr","rForeArm","rHand","lShldr","lForeArm","lHand",
			                               "rThigh","rShin","rFoot","lThigh","lShin","lFoot"};
			for (int j=0; j<15; ++j)
			{
				const int joint = skel.GetJointIDByName(joints[j]);
				if (joint<0) { page->errors |= 16; continue; }
				Vec3 point = e->GetWorldTM().TransformPoint(pose->GetAbsJointByID(joint).t) - m_center;
				float* out = m_link.result(i).joints[j];
				out[0] = point.x; out[1] = point.y; out[2] = point.z;
			}
			ReadRig(*pose,skel,*e,i);
            if(i>=4)continue;
            memcpy(page->wrist[i],m_link.result(i).joints[5],sizeof(page->wrist[i]));
			memcpy(page->ankle[i],m_link.result(i).joints[11],sizeof(page->ankle[i]));
		}
		if(!ready)return;
        UpdateCharacterProxies();
        PublishNativeInteraction();
		page->ack = m_link.seen;
		if (m_link.captureAt && m_frame >= m_link.captureAt)
		{
			m_link.captureAt = 0;
			string path; path.Format("desktop_%lu_%d.jpg", GetCurrentProcessId(), m_link.screenshot);
            if(m_trace && gEnv->pSystem->GetICmdLine()->FindArg(eCLAT_Pre,"studioSkinSnapshot"))
                for(const auto& entry:m_live)
                    if(data.actors[entry.first].visible>.5f && !entry.second.Snapshot(m_link.screenshot,entry.first))
                        page->errors|=512;
			if (gEnv->pRenderer->ScreenShot(path.c_str())) page->capture=m_link.screenshot;
			else page->errors |= 32;
		}
	}
