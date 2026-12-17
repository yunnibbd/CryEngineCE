	// Analytic two-bone solution in character space. Clamp at the reach envelope
	// instead of stretching the limb. Pole is projected onto the bend plane.
	static void Solve(IAnimationOperatorQueue& q, const IDefaultSkeleton& s, int upper, int middle, int tip,
	                  Vec3 move, Vec3 target, Vec3 pole, bool plant, Vec3* chain)
	{
		if (upper < 0 || middle < 0 || tip < 0) return;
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
		chain[0]=a.t+move;
		chain[1]=chain[0]+first;
		chain[2]=chain[0]+unit*d;
		auto orient = [&](int id, Vec3 rest, Vec3 current, Quat base) {
			q.PushOrientation(id, IAnimationOperatorQueue::eOp_Override, Quat::CreateRotationV0V1(rest.GetNormalized(), current.GetNormalized()) * base);
		};
		orient(upper, ab, first, a.q);
		orient(middle, bc, unit*d - first, b.q);
		if (plant) q.PushOrientation(tip, IAnimationOperatorQueue::eOp_Override, c.q);
	}

    // Resolve reach targets on every evaluated pose, including playback and offline export.
    Vec3 ContactTarget(const Vec3& local,int who,float radius) const
    {
        auto& data=m_link.data;
        auto& p=data.actors[who];
        if(!(int(data.quality[who])&512))return local;
        const Vec3 origin(p.x,p.y,0);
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
        for(int other=0;other<4;other++){
            const auto& o=data.actors[other];
            if(other==who||o.visible<.5f)continue;
            Vec3 a(o.x,o.y,(.90f-.31f*o.crouch)*o.size);
            Vec3 b=a+Quat::CreateRotationZ(DEG2RAD(o.angle))*Vec3(0,-.36f*sinf(DEG2RAD(data.extra[other].lean)),.54f)*o.size;
            Vec3 axis=b-a;
            Vec3 closest=a+axis*clamp_tpl(axis.Dot(world-a)/max(.001f,axis.GetLengthSquared()),0.f,1.f);
            Vec3 delta=world-closest;
            float h=.166f*o.size+scale*radius;
            if(delta.GetLengthSquared()<h*h)world=closest+delta.GetNormalizedSafe(Vec3(1,0,0))*h;
        }
        world.z=max(world.z,scale*radius);
        return rot.GetInverted()*(world-origin)/scale;
    }
	void DirectPose(Actor& actor, ICharacterInstance& ch, const Parameters::Person& p) const
	{
		const auto& s = ch.GetIDefaultSkeleton();
		auto& q = *actor.faceQueue;
		auto id = [&](const char* name) { return s.GetJointIDByName(name); };
		const int who = int(&actor - m_actors);
		const auto& ext = m_link.data.extra[who];
		const Vec3 drop(0, .11f*p.crouch + ext.balance, -.31f*p.crouch + .012f*ext.breath);
		const int spine = id("abdomen2");
		const Quat torso = Quat::CreateRotationZ(DEG2RAD(ext.turn)) * Quat::CreateRotationX(DEG2RAD(ext.lean));
		if (id("hip") >= 0)
			q.PushPosition(id("hip"), IAnimationOperatorQueue::eOp_Override, s.GetDefaultAbsJointByID(id("hip")).t + drop);
		if (spine >= 0)
			q.PushOrientation(spine,IAnimationOperatorQueue::eOp_Override,torso * s.GetDefaultAbsJointByID(spine).q);
		auto offset = [&](int bone)
		{
			if (spine < 0 || bone < 0) return drop;
			const Vec3 v = s.GetDefaultAbsJointByID(bone).t - s.GetDefaultAbsJointByID(spine).t;
			return drop + torso*v - v;
		};
		const int head = id("head");
		float yaw = p.headYaw, tilt = p.headTilt;
		const int lookAt = int(ext.lookAt) - 1;
		if (lookAt >= 0 && lookAt < 4 && lookAt != who && m_link.data.actors[lookAt].visible > .5f)
		{
			const auto& other = m_link.data.actors[lookAt];
			const Vec3 dir = Quat::CreateRotationZ(DEG2RAD(-p.angle-ext.turn)) *
				Vec3(other.x-p.x, other.y-p.y, (1.64f-.31f*other.crouch)*other.size - (1.64f-.31f*p.crouch)*p.size);
			yaw = clamp_tpl(RAD2DEG(atan2f(dir.x,-dir.y)), -62.f, 62.f);
			tilt = clamp_tpl(-RAD2DEG(atan2f(dir.z,max(.01f,dir.GetLength2D()))), -30.f, 30.f);
		}
		const Quat aim = torso * Quat::CreateRotationZ(DEG2RAD(yaw)) * Quat::CreateRotationX(DEG2RAD(tilt));
		auto& frame=actor.sim.pose;
		frame.hip=drop;
		frame.root=Vec3(p.x,p.y,0)/max(.5f,p.size);
		frame.yaw=Quat::CreateRotationZ(DEG2RAD(p.angle));
		frame.torso=torso;
		frame.aim=aim;
		frame.head=frame.Torso(Vec3(0,.02f,1.622f));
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
			const Vec3 shift = offset(joint("Shldr"));
			Vec3 to = Vec3(side * (.14f + .46f*cosf(rad)), -.078f - .085f*sinf(lift*gf_PI) + side*p.step*.18f, 1.46f - .46f*sinf(rad)) + shift;
			if (side < 0 && p.follow > .5f)
			{
				const auto& scene = m_link.data;
				if (p.follow > 2.5f)
					to = Quat::CreateRotationZ(DEG2RAD(-p.angle))*(Vec3(p.handX,p.handY,p.handZ)-Vec3(p.x,p.y,0)) / max(.5f,p.size);
				else if (p.follow > 1.5f && scene.chairVisible > .5f)
				{
					const Vec3 prop = Vec3(scene.chairX,scene.chairY,scene.chairZ) + Quat::CreateRotationZ(DEG2RAD(scene.chairYaw))*Vec3(0,.196f,1.11f);
					to = Quat::CreateRotationZ(DEG2RAD(-p.angle))*(prop - Vec3(p.x,p.y,0)) / max(.5f,p.size);
				}
				else if (p.follow < 1.5f)
					to = Vec3(p.handX,p.handY,p.handZ);
			}
			if (side > 0 && p.leftPin > .5f)
			{
				to = Vec3(p.leftX,p.leftY,p.leftZ);
				if (p.leftPin > 1.5f)
					to = Quat::CreateRotationZ(DEG2RAD(-p.angle))*(to-Vec3(p.x,p.y,0)) / max(.5f,p.size);
			}
			to=ContactTarget(to,who,.045f);
			Solve(q,s,joint("Shldr"),joint("ForeArm"),joint("Hand"),shift,to,Vec3(.46f*side,.81f,-.32f),false,frame.arm[side>0]);
			const int hand = joint("Hand");
			if (hand >= 0)
				q.PushOrientation(hand, IAnimationOperatorQueue::eOp_OverrideRelative,
					Quat::CreateRotationX(DEG2RAD(side < 0 ? ext.wristR : ext.wristL))*s.GetDefaultRelJointByID(hand).q);

			int foot = joint("Foot");
			if (foot >= 0)
			{
				Vec3 pos = s.GetDefaultAbsJointByID(foot).t + Vec3(0, side*.23f*p.step, max(0.f,side*p.lift)*.125f);
				if (side < 0 && p.footPin > .5f) pos = Vec3(p.footX,p.footY,p.footZ);
				if (side > 0 && p.leftFootPin > .5f) pos = Vec3(p.leftFootX,p.leftFootY,p.leftFootZ);
				if ((side < 0 ? p.footPin : p.leftFootPin) > 1.5f)
					pos = Quat::CreateRotationZ(DEG2RAD(-p.angle))*(pos-Vec3(p.x,p.y,0)) / max(.5f,p.size);
				pos=ContactTarget(pos,who,.054f);
				pos.z = max(pos.z, .0636f);
				Solve(q,s,joint("Thigh"),joint("Shin"),foot,drop,pos,Vec3(.105f*side,-1,0),true,frame.leg[side>0]);
			}
			for (auto digit : {"Index", "Mid", "Ring", "Pinky"})
			{
				for (int knuckle = 1; knuckle <= 3; ++knuckle)
				{
					string name; name.Format("%s%d", digit, knuckle);
					int bone = joint(name.c_str());
					if (bone >= 0)
						q.PushOrientation(bone, IAnimationOperatorQueue::eOp_OverrideRelative,
							Quat::CreateRotationY(DEG2RAD(side*45.f*(side < 0 ? p.grip : ext.gripL))) * s.GetDefaultRelJointByID(bone).q);
				}
			}
		}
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
		auto& stats=packet.stats[index];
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
		const auto previous = data;
		const bool first = m_link.seen == 0;
		const bool changed = m_link.Read();
		// One offline sample spans several renderer frames. Advance springs only
		// when a new output frame arrives so capture latency cannot alter motion.
		const float surfaceDt = data.outputStep > 0.f
			? (data.capture != previous.capture ? min(.1f,data.outputStep) : 0.f) : dt;
		++page->tick;
		page->fps = page->fps*.92f + .08f / max(.001f,dt);
		if (changed)
		{
			page->errors = 0;
			Prop(2, "Studio Cove", "objects/studio/cove.cgf", Vec3(ZERO), 0.f, 1.f, data.reserved[2] > .5f && data.distance < 6.9f);
			Prop(0, "Studio Chair", "objects/studio/chair.cgf", Vec3(data.chairX,data.chairY,data.chairZ), data.chairYaw, 1.f, data.chairVisible>.5f);
			Prop(1, "Studio Car", "objects/studio/sedan.cgf", Vec3(data.carX,data.carY,0), data.carYaw, max(.1f,data.carScale), data.carVisible>.5f);
			for (int j=0; j<4; ++j)
			{
				const auto& l = data.lights[j];
				if (!first && !memcmp(&l, &previous.lights[j], sizeof(l))) continue;
				if (auto lamp = gEnv->pEntitySystem->GetEntity(m_lamps[j]))
				{
					lamp->Hide(l.enabled<.5f);
					lamp->SetPos(m_center + Vec3(l.x,l.y,l.z));
					SEntitySlotInfo info;
					if (lamp->GetSlotInfo(0,info) && info.pLight)
					{
						SRenderLight light = info.pLight->GetLightProperties();
						light.SetLightColor(ColorF(l.r*l.level,l.g*l.level,l.b*l.level,1.f));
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
		for (int i=0; i<4; ++i)
		{
			Actor& actor = m_actors[i];
			auto* e = gEnv->pEntitySystem->GetEntity(actor.id);
			if (!e) { page->errors |= 1; continue; }
			const auto& p = data.actors[i];
			bool forceSurface=false;
			if (changed)
			{
				e->Hide(p.visible < .5f);
				e->SetPosRotScale(m_center + Vec3(p.x,p.y,0), Quat::CreateRotationZ(DEG2RAD(p.angle)), Vec3(clamp_tpl(p.size,.5f,1.6f)));
				const auto& detail = data.extra[i];
				const auto& prev = previous.extra[i];
				Look next{int(p.jumper),p.width,p.smile,p.blink,p.face,p.build};
				const int kit=clamp_tpl(int(data.outfit[i])%32,0,28);
                const unsigned quality=unsigned(data.quality[i]);
                const Quat orbit=Quat::CreateRotationZ(DEG2RAD(data.yaw))*Quat::CreateRotationX(DEG2RAD(-data.pitch));
                const Vec3 eye=Vec3(data.x,data.y,data.z)+orbit*Vec3(0,-data.distance,0);
                const float range=(eye-Vec3(p.x,p.y,1.58f*p.size)).GetLength()/max(.5f,p.size);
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
				page->stats[i]=SurfaceStats();
				for(int j=0;j<4;++j){page->mesh[i*4+j]=StudioMesh::Stats();page->compute[i*4+j]={};}
				continue;
			}
			UpdatePose(actor);
			auto* ch = e->GetCharacter(0);
			const bool reset = first || data.quality[i]!=previous.quality[i] || data.outfit[i]!=previous.outfit[i] || data.reserved[1]!=previous.reserved[1] || p.visible!=previous.actors[i].visible || p.jumper!=previous.actors[i].jumper;
			Simulate(actor,*ch,i,surfaceDt,reset || p.hair!=previous.actors[i].hair ||
			         data.extra[i].pants!=previous.extra[i].pants || p.size!=previous.actors[i].size,forceSurface);
			MeshStep(actor,*ch,i,surfaceDt,reset || page->stats[i].reset>0 && surfaceDt>0 || p.hair!=previous.actors[i].hair || data.extra[i].pants!=previous.extra[i].pants || p.size!=previous.actors[i].size);
			static const char* joints[] = {"hip","chest","head","rShldr","rForeArm","rHand","lShldr","lForeArm","lHand",
			                               "rThigh","rShin","rFoot","lThigh","lShin","lFoot"};
			const auto& skel = ch->GetIDefaultSkeleton();
			auto* pose = ch->GetISkeletonPose();
			for (int j=0; j<15; ++j)
			{
				const int joint = skel.GetJointIDByName(joints[j]);
				if (joint<0) { page->errors |= 16; continue; }
				Vec3 point = e->GetWorldTM().TransformPoint(pose->GetAbsJointByID(joint).t) - m_center;
				float* out = page->joints[i][j];
				out[0] = point.x; out[1] = point.y; out[2] = point.z;
			}
			memcpy(page->wrist[i],page->joints[i][5],sizeof(page->wrist[i]));
			memcpy(page->ankle[i],page->joints[i][11],sizeof(page->ankle[i]));
		}
		page->ack = m_link.seen;
		if (m_link.captureAt && m_frame >= m_link.captureAt)
		{
			m_link.captureAt = 0;
			string path; path.Format("desktop_%lu_%d.jpg", GetCurrentProcessId(), m_link.screenshot);
			if (gEnv->pRenderer->ScreenShot(path.c_str())) page->capture=m_link.screenshot;
			else page->errors |= 32;
		}
	}
