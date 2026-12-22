// Standalone character lab. No game or editor plug-in dependency.
#include <CryCore/Project/CryModuleDefs.h>
#define eCryModule eCryM_EnginePlugin
#include <CryCore/Platform/platform.h>
#include <CryExtension/CryCreateClassInstance.h>
#include <CrySystem/ISystem.h>
#include <CrySystem/ICmdLine.h>
#include <CrySystem/ICryPlugin.h>
#include <CrySystem/IConsole.h>
#include <CrySystem/VR/IHMDManager.h>
#include <CrySystem/VR/IHMDDevice.h>
#include <Cry3DEngine/I3DEngine.h>
#include <Cry3DEngine/ITimeOfDay.h>
#include <CryEntitySystem/IEntitySystem.h>
#include <CryAnimation/ICryAnimation.h>
#include <CryAnimation/IAttachment.h>
#include <CryAnimation/IAnimationPoseModifier.h>
#include <CrySystem/ITimer.h>
#include <CryAnimation/IVertexAnimation.h>
#include <CryAnimation/IRuntimeCharacter.h>
#include <CryAnimation/RuntimeFacial.h>
#include <CryPhysics/physinterface.h>
#include <CryPhysics/RuntimeInteraction.h>
#include <CryPhysics/IPhysics.h>
#include <CryMath/Cry_GeoIntersect.h>
#include <CrySystem/VR/IOpenXRDevice.h>
#include <CryInput/IInput.h>
#include <CryRenderer/IRenderer.h>
#include <CryRenderer/IRenderAuxGeom.h>
#include <Cry3DEngine/IRenderNode.h>
#include <Cry3DEngine/IMaterial.h>
#include <Cry3DEngine/IStatObj.h>
#include <Cry3DEngine/IIndexedMesh.h>
#include <CryRenderer/IRenderMesh.h>
#include <memory>
#include <deque>
#include <mutex>
#include <future>
#include <chrono>
#include <CryCore/Platform/platform_impl.inl>
#include <CrySystem/File/ICryPak.h>
#include "DetailPacket.h"
#include <CryRenderer/IPathTracer.h>
#include <CryRenderer/IRealtimePathTracer.h>
#include <CryRenderer/PathTracingPreset.h>
#include "StudioLink.h"
#include "StudioVertex.inl"
#include "StudioLiveContacts.inl"
#include "StudioJointContacts.inl"
#include "StudioNativePose.inl"

namespace Studio
{
struct Look
{
	int jumper = 0;
	float width = 0.f;
	float smile = 0.f;
	float blink = 0.f;
	float face = 0.f;
	float build = 0.f;
};

#include "SurfaceSolver.h"

struct DetailPart
{
	std::unique_ptr<StudioMesh::SurfaceModifier> modifier;
	IAttachmentSkin* attachment=nullptr;
	string source;
	bool failure=false;
	bool ordered=false;
};

struct Actor
{
    int index=0;
    Vec3 targets[4]={Vec3(ZERO),Vec3(ZERO),Vec3(ZERO),Vec3(ZERO)}, velocity[4];
    float elapsed=0;
    bool snap=true;
    unsigned locks=0;
    Quat held[22];
    Vec3 turns[22],angularVelocity[22];
	DetailPart parts[4];
	std::shared_ptr<StudioMesh::ActorContactSurfaces> contactSurfaces;
	bool precise=false;
	unsigned seq=0,epoch=0;
	float sampleDt=0;
	EntityId id = 0;
	Look current;
	std::vector<Look> history;
	IAnimationOperatorQueuePtr faceQueue;
	std::shared_ptr<StudioMesh::NativeJointPoseModifier> jointModifier;
	unsigned poseRequest=0,poseMisses=0,poseWait=0;
	bool nativePending=false,nativeReset=false,nativeRefresh=false;
	float nativeDt=0.f;
	_smart_ptr<IMaterial> cloth;
	_smart_ptr<IMaterial> skin;
	_smart_ptr<IMaterial> dyed[5];
	SurfaceSolver sim;
};

class CStudio final : public Cry::IEnginePlugin, public ISystemEventListener, public IInputEventListener
{
public:
	CRYINTERFACE_SIMPLE(Cry::IEnginePlugin)
	CRYGENERATE_SINGLETONCLASS_GUID(CStudio, "VirtualStudio", "90250afa-a5bc-465e-bc11-42b7ee724ba9"_cry_guid)
	virtual ~CStudio()
	{
		ClearNativeInteraction();
		m_pendingRigs.clear();
		ClearDetails();
		if (gEnv->pInput)
			gEnv->pInput->RemoveEventListener(this);
		gEnv->pSystem->GetISystemEventDispatcher()->RemoveListener(this);
	}

	bool Initialize(SSystemGlobalEnvironment& env, const SSystemInitParams&) override
	{
		if (env.IsEditor())
			return true;
		m_capture = env.pSystem->GetICmdLine()->FindArg(eCLAT_Pre, "studioTest") != nullptr;
		m_cpu = env.pSystem->GetICmdLine()->FindArg(eCLAT_Pre, "studioCPU") != nullptr;
		m_pose = !m_capture || env.pSystem->GetICmdLine()->FindArg(eCLAT_Pre, "studioPose") != nullptr;
		m_trace = env.pSystem->GetICmdLine()->FindArg(eCLAT_Pre, "studioTrace") != nullptr;
		m_fixed = m_trace && env.pSystem->GetICmdLine()->FindArg(eCLAT_Pre, "studioFixedExposure") != nullptr;
        m_atelier=env.pSystem->GetICmdLine()->FindArg(eCLAT_Pre,"studioAtelier")!=nullptr;
        if(const auto* level=env.pSystem->GetICmdLine()->FindArg(eCLAT_Pre,"studioLevel"))
        {
            const string name=level->GetValue();
            if(!name.empty() && name.size()<128 && name[0]!='/' && name.find("..") == string::npos &&
                std::all_of(name.begin(),name.end(),[](char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='/'||c=='_'||c=='-'||c==' ';}))
                m_levelName=name;
        }
        m_contactAuditOnly=env.pSystem->GetICmdLine()->FindArg(eCLAT_Pre,"studioCollisionAudit")!=nullptr;
        m_clothAuditOnly=env.pSystem->GetICmdLine()->FindArg(eCLAT_Pre,"studioClothCollisionAudit")!=nullptr;
        m_jointAuditOnly=env.pSystem->GetICmdLine()->FindArg(eCLAT_Pre,"studioJointCollisionAudit")!=nullptr;
        m_contactSnapshot=m_trace && env.pSystem->GetICmdLine()->FindArg(eCLAT_Pre,"studioContactSnapshot")!=nullptr;
        if (m_trace && !m_atelier)
        {
            const char* level=getenv("VS9_STAGE");
            if(level && !strcmp(level,"testlevel"))m_location=1;
            if(level && !strcmp(level,"airfield"))m_location=2;
        }
		if (!m_capture) m_link.Open();
		env.pSystem->GetISystemEventDispatcher()->RegisterListener(this, "VirtualStudio");
		EnableUpdate(EUpdateStep::BeforeSystem, true);
		EnableUpdate(EUpdateStep::MainUpdate, true);
		EnableUpdate(EUpdateStep::BeforeFinalizeCamera, true);
		EnableUpdate(EUpdateStep::AfterRenderSubmit, true);
		return true;
	}

	void OnSystemEvent(ESystemEvent event, UINT_PTR wParam, UINT_PTR) override
	{
		if (event == ESYSTEM_EVENT_GAME_POST_INIT)
		{
			if (gEnv->pInput)
				gEnv->pInput->AddEventListener(this);

			if (m_fixed)
			{
				gEnv->pConsole->ExecuteString("r_AntialiasingMode 0");
				gEnv->pConsole->ExecuteString("r_HDREyeAdaptationSpeed 50");
				gEnv->pConsole->ExecuteString("r_HDRRangeAdaptationSpeed 50");
			}
			if(!m_levelName.empty())
			{
				stack_string command;command.Format("map \"%s\" s",m_levelName.c_str());
				gEnv->pConsole->ExecuteString(command.c_str(),false,true);
			}
			else gEnv->pConsole->ExecuteString(m_atelier?"map atelier s":m_location==1?"map testlevel s":m_location==2?"map multiplayer/airfield s":"map example s",false,true);
		}
		if (event == ESYSTEM_EVENT_FAST_SHUTDOWN && gEnv->pRenderer)
			gEnv->pRenderer->FlushRTCommands(true, true, true);
        if(event==ESYSTEM_EVENT_LEVEL_LOAD_END && m_atelier)
        {
            // Dedicated project process. Do not change any engine defaults or game profiles.
            auto* console=gEnv->pConsole;
            console->ExecuteString("r_DeferredShadingSSS 1");
            console->ExecuteString("r_ShadowsScreenSpace 1");
            console->ExecuteString("r_ShadowsScreenSpaceLength 0.036");
            console->ExecuteString("r_ssdo 1");
            console->ExecuteString("r_HDRBloom 0");
            CryLogAlways("[Studio] Atelier portrait set ready");
        }
        if (event==ESYSTEM_EVENT_STATIC_DDGI_CHANGED && m_location)
            CryLogAlways("[Studio] GI event %d",int(wParam));
		if (event == ESYSTEM_EVENT_LEVEL_LOAD_END)
		{
			m_frame = 0;
			CryLogAlways("[Studio] loaded %s, request %s", m_atelier?"atelier":m_location==1?"testlevel":m_location==2?"airfield":"example",m_cpu ? "CPU" : "compute");
		}
		if (event == ESYSTEM_EVENT_LEVEL_UNLOAD_START)
		{
			m_frame = -1;
			m_desktopPrepared=false;
			ClearDetails();
            StopTracing();
            StopNativeTrace();
            m_pendingRigs.clear();
            m_failedRig.clear();
            ClearNativeInteraction();
            m_grade.Apply(nullptr);
            m_portraitLights.Apply(nullptr);
            m_objects.clear();
            m_live.clear();
			for (auto& actor : m_actors)
				actor = Actor();
		}
	}

	void UpdateBeforeSystem() override
	{
		// Submit authoring pose modifiers before CharacterManager::Update starts
		// the animation jobs for this frame.
		if (m_link.page && m_frame>=2 && gEnv->pSystem->GetSystemGlobalState()==ESYSTEM_GLOBAL_STATE_RUNNING)
		{
			if(m_atelier && m_tracer && m_link.page->serial!=m_link.seen)StopTracing();
			Desktop(gEnv->pTimer->GetFrameTime());
			m_desktopPrepared=m_link.seen!=0 && m_link.data.quit<=.5f;
		}
	}

	void UpdateBeforeFinalizeCamera() override
	{
		if (m_frame < 2)
			return;
		// CrySystem has synchronized the animation jobs; use the corrected
		// bones for secondary simulation before the renderer skins this frame.
		if (m_desktopPrepared)
		{
			FinishDesktop();
			m_desktopPrepared=false;
			if(m_link.seen && (m_atelier || m_link.data.traceNative || m_nativeTraceMode))TraceView();
		}
		CCamera camera = gEnv->pSystem->GetViewCamera();
		if (m_link.page && m_link.seen)
		{
			const auto& p = m_link.data;
			camera.SetFrustum(gEnv->pRenderer->GetWidth(), gEnv->pRenderer->GetHeight(), DEG2RAD(clamp_tpl(p.fov, 16.f, 80.f)), .025f, 300.f);
			const Quat q = Quat::CreateRotationZ(DEG2RAD(p.yaw)) * Quat::CreateRotationX(DEG2RAD(-p.pitch));
			Matrix34 tm(q);
			tm.SetTranslation(m_center + Vec3(p.x, p.y, p.z) + q * Vec3(0, -clamp_tpl(p.distance, .35f, 24.f), 0));
			camera.SetMatrix(tm);
			ApplyHeadset(camera);
			gEnv->pSystem->SetViewCamera(camera);
			return;
		}
		camera.SetFrustum(gEnv->pRenderer->GetWidth(), gEnv->pRenderer->GetHeight(), DEG2RAD(38.f), .025f, 300.f);
		const Quat orbit = Quat::CreateRotationZ(DEG2RAD(45.f * m_view));
		Matrix34 tm(orbit);
		const Vec3 pivot = m_center + (m_close ? Vec3(m_active ? .89f : -.89f, 0, 1.625f) : Vec3(0, 0, .94f));
		const float distance = 3.32f + .89f * fabsf(sinf(DEG2RAD(45.f * m_view)));
		tm.SetTranslation(pivot + orbit * Vec3(0, m_close ? -.78f : (m_far ? -29.f : -distance), 0));
		camera.SetMatrix(tm);
		ApplyHeadset(camera);
		gEnv->pSystem->SetViewCamera(camera);
	}

	void ApplyHeadset(CCamera& camera)
	{
		auto* manager=gEnv->pSystem->GetHmdManager();
		auto* device=manager?manager->GetHmdDevice():nullptr;
		if(!device||device->GetClass()!=eHmdClass_OpenXR){ClearSpatialInput();return;}
		auto* enabled=gEnv->pConsole->GetCVar("sys_vr_support");
		if(!enabled||!enabled->GetIVal()){ClearSpatialInput();return;}
		const uint64 frame=gEnv->pRenderer->GetFrameID();
		device->UpdateTrackingState(eVRComponent_All,frame);
		const auto& state=device->GetLocalTrackingState();
		const Quat orientation=Quat(camera.GetMatrix());const Vec3 position=camera.GetPosition();
		UpdateSpatialInteraction(*static_cast<CryVR::IOpenXRDevice*>(device),orientation,position);
		device->EnableLateCameraInjectionForCurrentFrame(frame,std::make_pair(orientation,position));
		if(state.CheckStatusFlags(eHmdStatus_OrientationTracked))
		{
			Matrix34 matrix(orientation*state.pose.orientation);
			matrix.SetTranslation(position+orientation*state.pose.position);
			camera.SetMatrix(matrix);
		}
	}

	bool OnInputEvent(const SInputEvent& ev) override
	{
		if (m_frame < 3 || m_capture || m_link.page || ev.state != eIS_Pressed || gEnv->pConsole->IsOpened())
			return false;
		return Edit(ev.keyId);
	}

	void MainUpdate(float dt) override
	{
		if (m_frame < 0 || gEnv->pSystem->GetSystemGlobalState() != ESYSTEM_GLOBAL_STATE_RUNNING)
			return;
		if (++m_frame < 2) return;
		if (m_frame == 2)
		{
			const float xy = .5f * gEnv->p3DEngine->GetTerrainSize();
			m_center = Vec3(xy - 28.f, xy + 25.f, gEnv->p3DEngine->GetTerrainZ(xy - 28.f, xy + 25.f) + .005f);
            if(m_location)
            {
                float x=m_location==1?514.f:2186.f;
                float y=m_location==1?506.f:1468.f;
                m_center=Vec3(x,y,gEnv->p3DEngine->GetTerrainZ(x,y)+.005f);
                auto set=[](const char* k,int v){if(auto* c=gEnv->pConsole->GetCVar(k))c->Set(v);};
                const char* gi=getenv("VS9_GI");
                bool probes=gi && !strcmp(gi,"ddgi");
                bool direct=gi && !strcmp(gi,"direct");
                if(auto* speed=gEnv->pConsole->GetCVar("e_TimeOfDaySpeed"))speed->Set(0.f);
                set("e_svoTI_Apply",direct?0:1);
                set("r_StaticDDGI",probes?1:0);
                if(auto* tod=gEnv->p3DEngine->GetTimeOfDay())
                {
                    tod->SetTime(m_location==1?12.f:17.f,true);
                    float ev[]={m_location==1?10.f:9.f,0.f,0.f};
                    tod->GetVariables().SetVariableValue(ITimeOfDay::PARAM_HDR_EYEADAPTATION_EV_MIN,ev);
                    tod->GetVariables().SetVariableValue(ITimeOfDay::PARAM_HDR_EYEADAPTATION_EV_MAX,ev);
                    tod->Update(false,true);
                }
            }
			CryLogAlways("[Studio] center %g %g %g", m_center.x, m_center.y, m_center.z);
			Light("Key", Vec3(-1.8f, -2.2f, 2.4f), ColorF(3.0f, 2.78f, 2.55f, 1.f));
			Light("Fill", Vec3(1.8f, -2.2f, 1.8f), ColorF(2.1f, 2.35f, 2.75f, 1.f));
			Light("Rim", Vec3(0, 1.25f, 2.35f), ColorF(1.2f, 1.1f, 1.05f, 1.f));
			Light("Front", Vec3(0, -1.55f, 1.5f), ColorF(.82f, .81f, .80f, 1.f));
            if(m_atelier)
            {
                for(float x:{-2.55f,2.55f})
                {
                    SEntitySpawnParams sp;
                    sp.pClass=gEnv->pEntitySystem->GetClassRegistry()->GetDefaultClass();
                    sp.sName="Atelier perimeter";
                    sp.vPosition=m_center+Vec3(x,2.16f,3.38f);
                    if(auto* lamp=gEnv->pEntitySystem->SpawnEntity(sp))
                    {
                        SRenderLight light;
                        light.m_Flags=DLF_DEFERRED_LIGHT|DLF_POINT;
                        light.SetLightColor(ColorF(4.4f,3.48f,2.49f,1.f));
                        light.SetRadius(4.4f,.65f);
                        lamp->LoadLight(-1,&light);
                    }
                }
                gEnv->p3DEngine->SetSunColor(Vec3(.045f,.046f,.052f));
                gEnv->p3DEngine->SetSkyColor(Vec3(.025f,.03f,.035f));
            }
            m_actors.resize(m_link.page?4:2);
            for(int i=0;i<int(m_actors.size());++i)
            {
                if(!CreateActor(i))
                {
                    CryLogAlways("[Studio] Failed to bind slot %d",i);
                    m_frame=-1;
                    if(m_capture)gEnv->pSystem->Quit();
                    return;
                }
            }
		}
		if (m_link.page && m_frame >= 2)
		{
			// Freeze a settled exposure for automated same-camera image comparisons.
            if(m_location && (m_frame==145 || (m_frame%300)==0))
            {
                auto get=[](const char* k){auto* c=gEnv->pConsole->GetCVar(k);return c?c->GetIVal():-100;};
                auto* tod=gEnv->p3DEngine->GetTimeOfDay();
                ITimeOfDay::SVariableInfo low={},high={};
                tod->GetVariables().GetVariableInfo(ITimeOfDay::PARAM_HDR_EYEADAPTATION_EV_MIN,low);
                tod->GetVariables().GetVariableInfo(ITimeOfDay::PARAM_HDR_EYEADAPTATION_EV_MAX,high);
                CryLogAlways("[Studio] Stage t %.3f EV %.3f %.3f DDGI %d SVO %d Apply %d",tod->GetTime(),low.fValue[0],high.fValue[0],get("r_StaticDDGI"),get("e_svoTI_Active"),get("e_svoTI_Apply"));
            }
			if (m_fixed && m_frame == 145)
			{
				gEnv->pConsole->ExecuteString("r_HDREyeAdaptationSpeed 0");
				gEnv->pConsole->ExecuteString("r_HDRRangeAdaptationSpeed 0");
			}
			return;
		}
		if (m_pose)
			for (auto& actor : m_actors)
				if (actor.id) UpdatePose(actor);
		if (!m_capture)
		{
			if (m_help)
			{
				const ColorF ink(1.f, 1.f, 1.f, 1.f);
				IRenderAuxText::Draw2dLabel(20, 14, 1.5f, ink, false, "VirtualStudio    /    %c    /    %s", 'A' + m_active, m_actors[m_active].current.jumper ? "Knit" : "Shirt");
				IRenderAuxText::Draw2dLabel(20, 40, 1.25f, ink, false, "Tab  Select     1  Outfit     2  Waist     3  Smile     4  Blink     5  Build     6  Jaw");
				IRenderAuxText::Draw2dLabel(20, 61, 1.25f, ink, false, "C  Close-up     F  Distance     Q / E  Orbit     T  Pose     Z  Undo     R  Reset     H  Hide");
			}
			return;
		}
		// No asset changes, camera cuts, captures or log IO within this interval.
		if (m_frame == 688)
			gEnv->pRenderer->EnablePipelineProfiler(true);
		if (m_frame >= 730 && m_frame < 970)
		{
			const int i = m_frame - 730;
			m_times[i] = 1000.f * gEnv->pTimer->GetRealFrameTime();
			m_gpu[i] = 1000.f * gEnv->pRenderer->GetGPUFrameTime();
		}
		if (m_frame == 971)
			for (int i = 0; i < 240; ++i)
				CryLogAlways("[StudioTiming] %d %.6f %.6f", i, m_times[i], m_gpu[i]);
		if (m_frame == 52) Edit(eKI_E);
		if (m_frame == 80) Capture("side");
		if (m_frame == 82) { Edit(eKI_E); Edit(eKI_E); Edit(eKI_E); }
		if (m_frame == 110) Capture("back");
		if (m_frame == 112) { Edit(eKI_E); Edit(eKI_E); Edit(eKI_E); Edit(eKI_E); }
		if (m_frame == 140) Capture("pair");
		if (m_frame == 143) { Edit(eKI_2); Edit(eKI_3); Edit(eKI_4); Edit(eKI_5); }
		if (m_frame == 205) Capture("edit");
		if (m_frame == 208) Edit(eKI_1);
		if (m_frame == 272) Capture("outfit");
		if (m_frame == 275) Edit(eKI_Z);
		if (m_frame == 340) Capture("undo");
		if (m_frame == 343) Edit(eKI_C);
		if (m_frame == 387) Capture("face");
		if (m_frame == 391) { Edit(eKI_4); Edit(eKI_3); }
		if (m_frame == 440) Capture("rest");
		if (m_frame == 443) { Edit(eKI_C); Edit(eKI_R); }
		if (m_frame == 496) Capture("reset");
		if (m_frame == 499) { Edit(eKI_3); Edit(eKI_4); Edit(eKI_5); Edit(eKI_2); Edit(eKI_F); }
		if (m_frame == 553) Capture("far");
		if (m_frame == 558) Edit(eKI_F);
		if (m_frame == 622) Capture("return");
		if (m_frame == 625) { Edit(eKI_Tab); Edit(eKI_1); Edit(eKI_Tab); }
		if (m_frame == 676) Capture("other");
	}

	void UpdateAfterRenderSubmit() override
	{
		if ((m_capture && m_frame == 980) || (m_link.page && m_link.data.quit > .5f && m_frame > 2))
		{
			StopNativeTrace();
			m_pendingRigs.clear();
			gEnv->pRenderer->EnablePipelineProfiler(false);
			// Do not tear down the graphics pipeline with a submitted view still in flight.
			gEnv->pRenderer->FlushRTCommands(true, true, true);
			gEnv->pSystem->Quit();
		}
	}

private:
	void Light(const char* name, Vec3 offset, ColorF color)
	{
		SEntitySpawnParams p;
		p.pClass = gEnv->pEntitySystem->GetClassRegistry()->GetDefaultClass();
		p.sName = name;
		p.vPosition = m_center + offset;
		if (auto* lamp = gEnv->pEntitySystem->SpawnEntity(p))
		{
			SRenderLight light;
			light.m_Flags = DLF_DEFERRED_LIGHT | DLF_POINT;
            if(m_atelier)
            {
                if(!strcmp(name,"Key") || !strcmp(name,"Rim"))light.m_Flags|=DLF_CASTSHADOW_MAPS;
                light.SetShadowBiasParams(.14f,.18f);
                light.SetSpecularMult(!strcmp(name,"Fill")?.4f:1.f);
            }
			light.SetLightColor(color);
			light.SetRadius(5.5f, 0.42f);
			m_lamps[m_lampCount++ % 4] = lamp->GetId();
			lamp->LoadLight(-1, &light);
		}
	}

	static IAttachmentSkin* Skin(ICharacterInstance& ch, const char* name)
	{
		auto* at = ch.GetIAttachmentManager()->GetInterfaceByName(name);
		return at ? at->GetIAttachmentSkin() : nullptr;
	}

	void UpdatePose(Actor& actor) const
	{
		auto* ent = gEnv->pEntitySystem->GetEntity(actor.id);
		auto* ch = ent ? ent->GetCharacter(0) : nullptr;
		if (!ch || !actor.faceQueue)
			return;
		auto& skeleton = ch->GetIDefaultSkeleton();
		if (m_link.page)
			DirectPose(actor, *ch, m_link.data.actors[actor.index]);
		else for (int side : {-1, 1})
		{
			const int joint = skeleton.GetJointIDByName(side < 0 ? "rShldr" : "lShldr");
			if (joint < 0)
				continue;
			const auto& rest = skeleton.GetDefaultAbsJointByID(joint);
			const Quat offset = Quat::CreateRotationY(DEG2RAD((m_tPose ? 0.f : 60.f) * side));
			actor.faceQueue->PushOrientation(joint, IAnimationOperatorQueue::eOp_Override, offset * rest.q);
		}
		auto push = [&](const char* name, float value)
		{
			const int id = ch->GetIDefaultSkeleton().GetJointIDByName(name);
			if (id >= 0)
				actor.faceQueue->PushPosition(id, IAnimationOperatorQueue::eOp_OverrideRelative, Vec3(value, 0, 0));
		};
		push("PHMMouthSmile_blendWeightVertex", actor.current.smile);
		push("PHMEyesClosedL_blendWeightVertex", actor.current.blink);
		push("PHMEyesClosedR_blendWeightVertex", actor.current.blink);
		ch->GetISkeletonPose()->SetForceSkeletonUpdate(2);
		ch->GetISkeletonAnim()->PushPoseModifier(uint32(-1), actor.faceQueue, "Studio expression");
		if(m_link.page)
		{
			if(!actor.jointModifier)actor.jointModifier=StudioMesh::NativeJointPoseModifier::CreateClassInstance();
			auto* body=Skin(*ch,"body");
			const auto& rig=m_link.data.rigs[actor.index];
			const auto tips=StudioMesh::ContactTips(m_link.data.actors[actor.index],rig);
			actor.jointModifier->Submit(*ch,body?body->GetISkin():nullptr,rig,tips,
				actor.poseRequest,m_link.data.extra[actor.index].collisions>.5f,m_jointAuditOnly||m_contactAuditOnly);
			if(!ch->GetISkeletonAnim()->PushPoseModifier(uint32(-1),actor.jointModifier,"Studio joint contacts"))
				m_link.page->errors|=1024;
		}
	}

	void Apply(ICharacterInstance& ch, const Look& look) const
	{
		for (const char* name : { "body", "top", "jeans" })
		{
			auto* at = Skin(ch, name);
			ISkin* skin = at->GetISkin();
			IVertexAnimation* anim = at->GetIVertexAnimation();
			anim->OverrideFrameWeights(!m_pose);
			anim->ClearAllFramesWeight();
			anim->OverrideFrameWeightByName(skin, "FBMHeavy", look.build);
			anim->OverrideFrameWeightByName(skin, "PBMWaistWidth", look.width);
			// Bind-space ease goes through the same morph and skinning path as the
			// selected shape. Layered clothing retains its authored topology.
			if (strcmp(name,"body") != 0)
				anim->OverrideFrameWeightByName(skin, "StudioEase", 1.f);
			if (!strcmp(name, "body"))
			{
				if (!m_pose)
				{
					anim->OverrideFrameWeightByName(skin, "PHMMouthSmile", look.smile);
					anim->OverrideFrameWeightByName(skin, "PHMEyesClosedL", look.blink);
					anim->OverrideFrameWeightByName(skin, "PHMEyesClosedR", look.blink);
				}
				anim->OverrideFrameWeightByName(skin, "PHMFaceSquareL", look.face);
				anim->OverrideFrameWeightByName(skin, "PHMFaceSquareR", look.face);
			}
		}
	}

	bool Bind(IEntity& ent, const Look& next, int hair = 1, int pants = 0, int shoes = 0)
	{
		const char* path = next.jumper ? "objects/studio/jumper.cdf" : "objects/studio/shirt.cdf";
		stack_string lookPath;
		if (m_link.page)
		{
			lookPath.Format("objects/studio/look_%d%d%d%d.cdf", clamp_tpl(hair,1,15),
			                clamp_tpl(next.jumper,0,6), clamp_tpl(pants,0,3), clamp_tpl(shoes,0,1));
			path = lookPath.c_str();
		}
		_smart_ptr<ICharacterInstance> ch = gEnv->pCharacterManager->CreateInstance(path);
		if (!ch)
			return false;
		for (const char* name : { "body", "top", "jeans", "shoes", "hair", "base" })
		{
			auto* at = Skin(*ch, name);
			if (!at || !at->GetISkin() || !at->GetIVertexAnimation())
				return false;
			auto* handle = ch->GetIAttachmentManager()->GetInterfaceByName(name);
			if (m_cpu)
				handle->SetFlags(handle->GetFlags() & ~(FLAGS_ATTACH_COMPUTE_SKINNING | FLAGS_ATTACH_COMPUTE_SKINNING_PREMORPHS));
#ifdef EDITOR_PCDEBUGCODE
			auto* frames = at->GetISkin()->GetVertexFrames();
			CryLogAlways("[Studio] %s %s mesh=%p instance=%p frames=%u lods=%u flags=%x",
				ent.GetName(), name, at->GetISkin(), at->GetIVertexAnimation(), frames->GetCount(), at->GetISkin()->GetNumLODs(), handle->GetFlags());
#endif
		}
		ch->SetFlags(ch->GetFlags() | CS_FLAG_UPDATE_ALWAYS);
		Apply(*ch, next);
		ent.SetCharacter(ch, 0, false);
		ent.SetSlotFlags(0, ent.GetSlotFlags(0) | ENTITY_SLOT_RENDER);
		return ent.GetCharacter(0) == ch.get();
	}

	bool Edit(EKeyId key)
	{
		Actor& actor = m_actors[m_active];
		IEntity* entity = gEnv->pEntitySystem->GetEntity(actor.id);
		if (!entity || !entity->GetCharacter(0))
			return false;
		Look next = actor.current;
		switch (key)
		{
		case eKI_Tab: m_active ^= 1; return true;
		case eKI_Q: m_view = (m_view + 7) % 8; return true;
		case eKI_E: m_view = (m_view + 1) % 8; return true;
		case eKI_T: m_tPose = !m_tPose; return true;
		case eKI_H: m_help = !m_help; return true;
		case eKI_C: m_close = !m_close; m_far = false; return true;
		case eKI_F: m_far = !m_far; m_close = false; return true;
		case eKI_1: next.jumper = !next.jumper; break;
		case eKI_2: next.width = next.width == 0 ? -.95f : (next.width < 0 ? .95f : 0.f); break;
		case eKI_3: next.smile = next.smile ? 0.f : .9f; break;
		case eKI_4: next.blink = 1.f - next.blink; break;
		case eKI_5: next.build = next.build ? 0.f : .5f; break;
		case eKI_6: next.face = next.face ? 0.f : .75f; break;
		case eKI_R: next = Look(); break;
		case eKI_Z:
			if (actor.history.empty()) return false;
			next = actor.history.back();
			break;
		default: return false;
		}
		if (next.jumper != actor.current.jumper)
		{
			if (!Bind(*entity, next))
				return false;
		}
		else
			Apply(*entity->GetCharacter(0), next);
		if (key == eKI_Z)
			actor.history.pop_back();
		else
		{
			if (actor.history.size() == 64)
				actor.history.erase(actor.history.begin());
			actor.history.push_back(actor.current);
		}
		actor.current = next;
		return true;
	}

	void Capture(const char* step)
	{
		auto* ent = gEnv->pEntitySystem->GetEntity(m_actors[0].id);
		AABB bounds(ZERO);
		if (ent)
		{
			ent->GetWorldBounds(bounds);
			if (auto* ch = ent->GetCharacter(0))
			{
				for (auto name : {"PHMEyesClosedL_blendWeightVertex", "PHMEyesClosedR_blendWeightVertex", "PHMMouthSmile_blendWeightVertex"})
				{
					const int id = ch->GetIDefaultSkeleton().GetJointIDByName(name);
					CryLogAlways("[StudioPose] %s %s joint=%d value=%.4f", step, name, id, id < 0 ? -1.f : ch->GetISkeletonPose()->GetRelJointByID(id).t.x);
				}
			}
		}
		auto pos = gEnv->pSystem->GetViewCamera().GetPosition();
		CryLogAlways("[Studio] Cam %.3f %.3f %.3f ent=%p bounds (%.3f %.3f %.3f)-(%.3f %.3f %.3f)",
			pos.x,pos.y,pos.z,ent,bounds.min.x,bounds.min.y,bounds.min.z,bounds.max.x,bounds.max.y,bounds.max.z);
		string file;
		file.Format("studio_%s%s_%s.jpg", m_pose ? "pose_" : "", m_cpu ? "cpu" : "gpu", step);
		const bool saved = gEnv->pRenderer->ScreenShot(file.c_str());
		CryLogAlways("[Studio] capture=%s saved=%d frame=%d width=%.2f smile=%.2f blink=%.2f jumper=%d",
			step, int(saved), m_frame, m_actors[0].current.width, m_actors[0].current.smile, m_actors[0].current.blink, int(m_actors[0].current.jumper));
	}

#include "DetailDriver.inl"
#include "SceneObjects.inl"
#include "TraceView.inl"
#include "NativeSceneTrace.inl"
#include "Rig.inl"
#include "DesktopRuntime.inl"
	Link m_link;
	EntityId m_lamps[4] = {}, m_furniture[3] = {};
	unsigned m_lampCount = 0;
	std::deque<Actor> m_actors;
	int m_frame = -1;
	int m_active = 0;
	int m_view = 0;
	bool m_cpu = false;
	bool m_capture = false;
	bool m_close = false;
	bool m_help = true;
	bool m_tPose = false;
	bool m_far = false;
	bool m_pose = false;
	bool m_trace = false;
    bool m_contactSnapshot = false;
    string m_levelName;
    bool m_atelier=false;
	bool m_contactAuditOnly=false;
	bool m_clothAuditOnly=false;
	bool m_jointAuditOnly=false;
	bool m_desktopPrepared=false;
    int m_location=0;
	bool m_fixed = false;
	float m_times[240] = {};
	float m_gpu[240] = {};
	Vec3 m_center = ZERO;
};
CRYREGISTER_SINGLETON_CLASS(CStudio)
}
