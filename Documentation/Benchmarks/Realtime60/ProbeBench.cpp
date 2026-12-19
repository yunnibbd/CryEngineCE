#define eCryModule eCryM_EnginePlugin
#include <CryCore/Platform/platform.h>
#include <CrySystem/ICryPlugin.h>
#include <CrySystem/ILog.h>
#include <CrySystem/ITimer.h>
#include <CrySystem/IConsole.h>
#include <CrySystem/Profilers/ILegacyProfiler.h>
#include <CryRenderer/IRenderer.h>
#include <CryRenderer/PathTracingPreset.h>
#include <Cry3DEngine/I3DEngine.h>
#include <Cry3DEngine/ITimeOfDay.h>
#include <CryMath/Cry_Camera.h>
#include <CryCore/Platform/platform_impl.inl>
#include <CryInput/IInput.h>
#include <CryPhysics/physinterface.h>
#include <CryGame/IGameFramework.h>
#include <CryEntitySystem/IEntitySystem.h>
#include <CryAnimation/ICryAnimation.h>
#include <CryAnimation/IAttachment.h>
#include <CryAnimation/IVertexAnimation.h>
#include <CryAnimation/CryCharAnimationParams.h>
#include <CryParticleSystem/IParticles.h>
#include <../CryAction/IActorSystem.h>
#include <../CryAction/IItem.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <atomic>
class CProbeBench final:public Cry::IEnginePlugin,public ISystemEventListener,public ILogCallback,public ICaptureFrameListener,public ICryProfilerFrameListener
{
    CRYINTERFACE_BEGIN()
    CRYINTERFACE_ADD(Cry::IEnginePlugin)
    CRYINTERFACE_END()
    CRYGENERATE_SINGLETONCLASS_GUID(CProbeBench,"Testlevel Vulkan timing","513ca60e-2668-47c9-a8b9-c12d91e67c24"_cry_guid)
    FILE* log=nullptr;
    int step=0; bool reference=false; int phase=0,run=0,frames=0,n=3,spp=32,finalSpp=128;
    double initial=0,base=0,last=0,freq=1,duration=5,shaderQuietSince=0;
    double beforeSystem=0,afterSystem=0,finalizeCamera=0,beforeRender=0,afterRender=0;
    ILegacyProfiler* cpuProfiler=nullptr;
    int cpuProfileFrames=0;
    bool loaded=false,quit=false,raster=false;
    bool waitForShaderQueue=false,captureHybrid=false;
    bool complexActors=false,exerciseMorphs=false,exerciseParticles=false,fixturesReady=false;
    int lastMorphTargets=-1;
    float lastMorphWeight=-1.f;
    std::vector<_smart_ptr<IParticleEmitter>> emitters;
    std::atomic<int> rendered{0},reblurFrames{0};std::atomic<bool> reblur{false};
    std::atomic<bool> complete{false},failed{false};
    int gameplayEvent=0, gameplayCycle=0,videoIndex=0;
    double gameplayTime=0, nextVideo=0;
    bool gameplayDead=false;
    bool freezeComparison=false;
    CCamera frozenCamera;
    bool videoRegistered=false;
    std::atomic<bool> videoActive{false};
    std::atomic<bool> videoRgbaSwapchain{false};
    int videoWidth=0,videoHeight=0;
    double videoStart=0,videoPeriod=0,videoRequest=0,videoPrevious=-1;
    std::vector<unsigned char> videoPixels;
    struct RasterCase
    {
        const char* label;
        bool freeze,combat;
        int width,height,shadows,drawJobs,flushMode;
        double seconds;
        int hiddenHumans=0;
    };
    static constexpr RasterCase rasterCases[]={
        {"idle-live",false,false,0,0,-1,-2,-1,8},
        {"combat-live",false,true,0,0,-1,-2,-1,12},
        {"combat-frozen-1080-a",true,false,0,0,-1,-2,-1,8},
        {"combat-frozen-720",true,false,1280,720,-1,-2,-1,6},
        {"combat-frozen-1080-b",true,false,0,0,-1,-2,-1,8},
        {"combat-frozen-shadows-off-a",true,false,0,0,0,-2,-1,6},
        {"combat-frozen-1080-c",true,false,0,0,-1,-2,-1,8},
        {"combat-frozen-single-draw-thread",true,false,0,0,-1,0,-1,6},
        {"combat-frozen-1080-d",true,false,0,0,-1,-2,-1,8},
        {"combat-frozen-two-draw-jobs",true,false,0,0,-1,2,-1,6},
        {"combat-frozen-1080-e",true,false,0,0,-1,-2,-1,8},
        {"combat-frozen-flush-at-end",true,false,0,0,-1,-2,0,6},
        {"combat-frozen-1080-f",true,false,0,0,-1,-2,-1,8},
        {"combat-frozen-shadows-off-b",true,false,0,0,0,-2,-1,6},
        {"combat-frozen-1080-g",true,false,0,0,-1,-2,-1,8},
    };
    static constexpr RasterCase actorCases[]={
        {"actors-visible-a",true,false,0,0,-1,-2,-1,8},
        {"actors-hide-30",true,false,0,0,-1,-2,-1,8,30},
        {"actors-visible-b",true,false,0,0,-1,-2,-1,8},
        {"actors-hide-all",true,false,0,0,-1,-2,-1,8,1000},
        {"actors-visible-c",true,false,0,0,-1,-2,-1,8},
    };
    const RasterCase* activeRasterCases=rasterCases;
    size_t activeRasterCaseCount=CRY_ARRAY_COUNT(rasterCases);
    std::vector<EntityId> temporarilyHiddenHumans;
    size_t rasterCase=0;
    bool rasterMeasuring=false;
    int originalShadows=1,originalDrawJobs=-1,originalCustomWidth=0,originalCustomHeight=0,originalFlushMode=1;
    static int num(const char* a,int def){const char* v=getenv(a);return v?atoi(v):def;}
    static float real(const char* a,float def){const char* v=getenv(a);return v?float(atof(v)):def;}
    double clockms()const{LARGE_INTEGER x; QueryPerformanceCounter(&x);return x.QuadPart*1000./freq;}
    static int read(const char* key){auto* v=gEnv->pConsole->GetCVar(key);return v?v->GetIVal():-10;}
    static void set(const char* key,int x){if(auto* v=gEnv->pConsole->GetCVar(key)){if(v->GetType()==ECVarType::Float)v->Set(float(x));else v->Set(x); }}
    static const char* renderReuseCVar(){return gEnv->pConsole->GetCVar("r_ReuseRenderData")?"r_ReuseRenderData":"r_VkReuseRenderData";}
    static const char* shadowReuseCVar(){return gEnv->pConsole->GetCVar("r_ReuseShadowBindings")?"r_ReuseShadowBindings":"r_VkReuseShadowBindings";}
    void mark(const char* label){
        fprintf(log,"event,%.4f,%s,%d,%d,%d,%d\n",clockms()-initial,label,phase,run,frames,read("r_PathTracing"));
        fflush(log);
    }
    void next(int step,const char* what){
        this->step=0;phase=step; base=clockms();mark(what);
    }
    void capture(const char* name)
    {
        const char* dir=getenv("PT_DIR");
        if(!dir)return;
        char file[512];
        snprintf(file,sizeof(file),"%s/%s.png",dir,name);
        if(!gEnv->pRenderer->ScreenShot(file))mark("image-error");
    }
    void inputEvent(EInputDeviceType device,EKeyId id,const char* name,EInputState state,float value)
    {
        if(!gEnv->pInput)return;
        SInputEvent event;
        auto* symbol=gEnv->pInput->LookupSymbol(device,0,id);
        if(symbol)
        {
            if(state==eIS_Changed)symbol->ChangeEvent(value);
            else symbol->PressEvent(state==eIS_Pressed);
            symbol->AssignTo(event);
        }
        event.deviceType=device;event.keyId=id;event.keyName=name;
        event.state=state;event.value=value;event.pSymbol=symbol;
        gEnv->pInput->PostInputEvent(event);
        fprintf(log,"game-input,%.5f,%s,%d,%.3f,%d\n",clockms()-initial,name,int(state),value,int(symbol!=nullptr));
    }
    void playGame()
    {
        auto* player=gEnv->pGameFramework?gEnv->pGameFramework->GetClientActor():nullptr;
        if(!player || !player->GetEntity())return;
        if(step%30==0){
            const auto pos=player->GetEntity()->GetWorldPos();
            const auto* item=player->GetCurrentItem();
            fprintf(log,"player,%d,%.4f,%d,%d,%d,%.3f,%.3f,%.3f,%d,%s\n",step,player->GetHealth(),int(player->IsDead()),int(player->IsThirdPerson()),int(item!=nullptr),pos.x,pos.y,pos.z,read("hud_hide"),item?item->GetType():"");
        }
        struct Action {float time; EInputDeviceType device; EKeyId id; const char* name; EInputState state; float value;};
        static const Action actions[]={
            {.45f,eIDT_Keyboard,eKI_D,"d",eIS_Pressed,1},
            {1.25f,eIDT_Keyboard,eKI_D,"d",eIS_Released,0},
            {1.45f,eIDT_Mouse,eKI_Mouse1,"mouse1",eIS_Pressed,1},
            {1.80f,eIDT_Mouse,eKI_Mouse1,"mouse1",eIS_Released,0},
            {2.0f,eIDT_Mouse,eKI_MouseX,"maxis_x",eIS_Changed,22},
            {2.2f,eIDT_Keyboard,eKI_H,"h",eIS_Pressed,1},
            {2.45f,eIDT_Keyboard,eKI_H,"h",eIS_Released,0},
            {3.2f,eIDT_Keyboard,eKI_A,"a",eIS_Pressed,1},
            {4.0f,eIDT_Keyboard,eKI_A,"a",eIS_Released,0},
            {4.2f,eIDT_Mouse,eKI_MouseX,"maxis_x",eIS_Changed,-22},
            {4.45f,eIDT_Keyboard,eKI_W,"w",eIS_Pressed,1},
            {5.25f,eIDT_Keyboard,eKI_W,"w",eIS_Released,0},
            {5.50f,eIDT_Mouse,eKI_Mouse1,"mouse1",eIS_Pressed,1},
            {5.80f,eIDT_Mouse,eKI_Mouse1,"mouse1",eIS_Released,0},
            {6.0f,eIDT_Keyboard,eKI_S,"s",eIS_Pressed,1},
            {6.80f,eIDT_Keyboard,eKI_S,"s",eIS_Released,0},
            {7.15f,eIDT_Keyboard,eKI_R,"r",eIS_Pressed,1},
            {7.35f,eIDT_Keyboard,eKI_R,"r",eIS_Released,0}
        };
        if(player->IsDead())
        {
            if(!gameplayDead)
                for(const auto& action:actions)
                    if(action.state==eIS_Released)
                        inputEvent(action.device,action.id,action.name,action.state,0);
            gameplayDead=true;
            return;
        }
        if(gameplayDead)
        {
            gameplayTime=0;gameplayEvent=0;gameplayCycle=0;
            gameplayDead=false;
        }
        gameplayTime+=max(0.f,gEnv->pTimer->GetFrameTime());
        constexpr float cycleSeconds=9.f;
        const int cycle=int(gameplayTime/cycleSeconds);
        while(gameplayCycle<=cycle){
            if(gameplayEvent>=int(CRY_ARRAY_COUNT(actions))){
                if(gameplayCycle==cycle)break;
                ++gameplayCycle;gameplayEvent=0;
                continue;
            }
            const auto& action=actions[gameplayEvent];
            if(gameplayTime<gameplayCycle*cycleSeconds+action.time)break;
            inputEvent(action.device,action.id,action.name,action.state,action.value);
            ++gameplayEvent;
        }
    }
    void restoreTestHumans()
    {
        for(EntityId id:temporarilyHiddenHumans)
            if(auto* entity=gEnv->pEntitySystem->GetEntity(id))
                entity->Hide(false);
        temporarilyHiddenHumans.clear();
    }
    void applyTestHumanVisibility(const RasterCase& c)
    {
        restoreTestHumans();
        std::vector<EntityId> humanIds;
        auto iterator=gEnv->pEntitySystem->GetEntityIterator();
        for(iterator->MoveFirst();!iterator->IsEnd();)
        {
            auto* entity=iterator->Next();
            if(entity && entity->GetClass() && !strcmp(entity->GetClass()->GetName(),"Human") && !entity->IsHidden())
                humanIds.push_back(entity->GetId());
        }
        std::sort(humanIds.begin(),humanIds.end());
        for(EntityId id:humanIds)
        {
            if(temporarilyHiddenHumans.size()>=size_t(c.hiddenHumans))
                break;
            if(auto* entity=gEnv->pEntitySystem->GetEntity(id))
            {
                entity->Hide(true);
                temporarilyHiddenHumans.push_back(id);
            }
        }
        fprintf(log,"raster-actors,%.5f,%s,%u,%u\n",clockms()-initial,c.label,
            unsigned(humanIds.size()),unsigned(temporarilyHiddenHumans.size()));
    }
    void startRasterCase(size_t index)
    {
        rasterCase=index;
        if(index==activeRasterCaseCount)
        {
            restoreTestHumans();
            set("e_Shadows",originalShadows);
            set("r_MultiThreadedDrawing",originalDrawJobs);
            set("r_FlushToGPU",originalFlushMode);
            set("r_CustomResWidth",originalCustomWidth);set("r_CustomResHeight",originalCustomHeight);
            set("t_Scale",1);set("ai_SystemUpdate",0);freezeComparison=false;
            mark("done");quit=true;
            return;
        }
        const auto& c=activeRasterCases[index];
        if(c.freeze && !freezeComparison)
        {
            frozenCamera=gEnv->pSystem->GetViewCamera();
            // Repeat the heavy view captured in the initial raster diagnosis even if combat reloaded the player.
            if(num("PT_RASTER_DIAG",0))
            {
                Matrix34 tm;
                const float yaw=atan2f(0.529634f,0.848226f);
                tm.SetRotationXYZ(Ang3(0,0,yaw),Vec3(525.64874f,498.37021f,33.64978f));
                frozenCamera.SetMatrix(tm);
                frozenCamera.SetFrustum(1920,1080,DEG2RAD(55.f),frozenCamera.GetNearPlane(),frozenCamera.GetFarPlane(),frozenCamera.GetPixelAspectRatio());
            }
        }
        freezeComparison=c.freeze;
        set("t_Scale",c.freeze?0:1);set("ai_SystemUpdate",c.combat?1:0);
        set("r_CustomResWidth",c.width?c.width:originalCustomWidth);
        set("r_CustomResHeight",c.height?c.height:originalCustomHeight);
        set("e_Shadows",c.shadows<0?originalShadows:c.shadows);
        set("r_MultiThreadedDrawing",c.drawJobs==-2?originalDrawJobs:c.drawJobs);
        set("r_FlushToGPU",c.flushMode<0?originalFlushMode:c.flushMode);
        if(activeRasterCases==actorCases)
            applyTestHumanVisibility(c);
        if(c.combat){gameplayTime=0;gameplayEvent=0;gameplayCycle=0;gameplayDead=false;}
        shaderQuietSince=0;rasterMeasuring=false;next(9,"raster-case-warm");
        fprintf(log,"raster-case,%.5f,%s,warm,%d,%d,%d,%d,%d,%d,%d\n",
            clockms()-initial,c.label,read("ai_SystemUpdate"),read("r_CustomResWidth"),read("r_CustomResHeight"),
            read("r_FlushToGPU"),read("e_Shadows"),read("r_MultiThreadedDrawing"),read("t_Scale"));
        fflush(log);
    }
    void updateRasterDiagnosis(IRenderer& renderer,double now,double elapsed,const RPProfilerStats* st)
    {
        const auto& c=activeRasterCases[rasterCase];
        if(!rasterMeasuring)
        {
            if(elapsed<2000 || (waitForShaderQueue && (!shaderQuietSince || now-shaderQuietSince<1000) && elapsed<30000))return;
            rasterMeasuring=true;step=0;base=now;
            fprintf(log,"raster-case,%.5f,%s,measure,%d,%d\n",now-initial,c.label,renderer.GetWidth(),renderer.GetHeight());
            return;
        }
        IRenderer::SRenderTimes times{};renderer.GetRenderTimes(times);
        fprintf(log,"raster-frame,%.5f,%s,%d,%d,%.5f,%.5f,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.2f\n",
            now-initial,c.label,renderer.GetWidth(),renderer.GetHeight(),now-last,st?st->gpuTime:0.f,
            st?st->numDIPs:0,st?st->numPolys:0,times.fWaitForMain*1000,times.fWaitForRender*1000,
            times.fWaitForGPU_MT*1000,times.fWaitForGPU_RT*1000,times.fTimeProcessedRT*1000,
            times.fTimeProcessedRTScene*1000,times.fTimeProcessedGPU*1000,times.fTimeGPUIdlePercent);
        if(step%15==0)
        {
            if(const auto* sections=renderer.GetRPPDetailedStatsArray())
                for(const auto& section:*sections)
                    if(section.gpuTime>=.10f || section.cpuTime>=.15f)
                        fprintf(log,"raster-stage,%.5f,%s,%s,%d,%.5f,%.5f,%d,%d\n",now-initial,c.label,
                            section.name,int(section.recLevel),section.gpuTime,section.cpuTime,section.numDIPs,section.numPolys);
        }
        if(elapsed>=c.seconds*1000)
        {
            fprintf(log,"raster-case,%.5f,%s,end\n",now-initial,c.label);
            if(c.combat)
            {
                for(auto id:{eKI_W,eKI_A,eKI_S,eKI_D,eKI_H,eKI_R})
                    if(gEnv->pInput)
                        if(auto* symbol=gEnv->pInput->LookupSymbol(eIDT_Keyboard,0,id))
                            inputEvent(eIDT_Keyboard,id,symbol->name,eIS_Released,0);
                inputEvent(eIDT_Mouse,eKI_Mouse1,"mouse1",eIS_Released,0);
            }
            startRasterCase(rasterCase+1);
        }
    }
    void captureVideo(double now)
    {
        if(videoRegistered)return;
        const int fps=abs(num("PT_VIDEO_FPS",0));
        const char* dir=getenv("PT_DIR");
        if(fps<=0||!dir||now<nextVideo)return;
        char name[64],file[512];
        snprintf(name,sizeof(name),"video_%06d.jpg",videoIndex);
        snprintf(file,sizeof(file),"%s/%s",dir,name);
        if(gEnv->pRenderer->ScreenShot(file)){
            fprintf(log,"video,%.5f,%s\n",now-base,name);++videoIndex;
        }else mark("video-image-error");
        nextVideo=now+1000./fps;
    }
    void beginVideo()
    {
        const int fps=num("PT_VIDEO_FPS",0);
        if(fps<=0 || !getenv("PT_DIR"))return;
        auto* renderer=gEnv->pRenderer;
        if(renderer->GetRenderType()==ERenderType::Vulkan && !videoRgbaSwapchain)return;
        videoWidth=renderer->GetWidth();videoHeight=renderer->GetHeight();
        if(videoWidth<=0 || videoWidth%4 || videoHeight<=0)return;
        videoPixels.resize(size_t(videoWidth)*videoHeight*3);
        videoStart=base;videoPeriod=1000./fps;videoPrevious=-1;nextVideo=0;
        renderer->FlushRTCommands(true,true,true);
        videoRegistered=renderer->RegisterCaptureFrame(this);
        if(videoRegistered){videoActive=true;mark("video-fast");}
    }
    void endVideo()
    {
        if(!videoRegistered)return;
        videoActive=false;
        auto* renderer=gEnv->pRenderer;
        renderer->FlushRTCommands(true,true,true);
        renderer->UnRegisterCaptureFrame(this);
        videoRegistered=false;
    }
    bool OnNeedFrameData(unsigned char*& data) override
    {
        if(!videoActive)return false;
        const double now=clockms();
        if(now<nextVideo)return false;
        nextVideo=now+videoPeriod;
        videoRequest=now-videoStart;
        data=videoPixels.data();return true;
    }
    void OnFrameCaptured() override
    {
        // The fast capture copies the previous request. Discard the first
        // staging image and keep the original request's wall-clock timestamp.
        if(videoPrevious>=0)
        {
            // The legacy fast-capture API converts BGRA to RGB unconditionally.
            // Our isolated Vulkan capture uses an explicitly RGBA8 surface.
            if(videoRgbaSwapchain)
                for(size_t i=0;i+2<videoPixels.size();i+=3)std::swap(videoPixels[i],videoPixels[i+2]);
            char name[64],file[512];
            snprintf(name,sizeof(name),"video_%06d.ppm",videoIndex);
            snprintf(file,sizeof(file),"%s/%s",getenv("PT_DIR"),name);
            if(FILE* output=fopen(file,"wb"))
            {
                fprintf(output,"P6\n%d %d\n255\n",videoWidth,videoHeight);
                const bool complete=fwrite(videoPixels.data(),1,videoPixels.size(),output)==videoPixels.size();
                fclose(output);
                if(complete){fprintf(log,"video,%.5f,%s\n",videoPrevious,name);++videoIndex;}
            }
        }
        videoPrevious=videoRequest;
    }
    int OnGetFrameWidth() override {return videoWidth;}
    int OnGetFrameHeight() override {return videoHeight;}
    int OnCaptureFrameBegin(int*) override {return eCFF_NoCaptureThisFrame;}
    void spawnCharacter(const char* name,const char* path,const Vec3& location)
    {
        SEntitySpawnParams params;
        params.sName=name;
        params.pClass=gEnv->pEntitySystem->GetClassRegistry()->GetDefaultClass();
        params.vPosition=location;
        params.qRotation=Quat::CreateRotationZ(DEG2RAD(num("PT_FIXTURE_NEAR",0) ? 33.19f : 213.19f));
        params.nFlags=ENTITY_FLAG_NO_SAVE;
        IEntity* entity=gEnv->pEntitySystem->SpawnEntity(params);
        const int slot=entity ? entity->LoadCharacter(0,path) : -1;
        if(slot<0){fprintf(log,"fixture-character,%s,0\n",name);return;}
        entity->SetSlotFlags(slot,entity->GetSlotFlags(slot) | ENTITY_SLOT_RENDER);
        ICharacterInstance* character=entity->GetCharacter(slot);
        bool playing=false;
        if(character)
        {
            if(auto* attachments=character->GetIAttachmentManager())
                if(auto* firstPerson=attachments->GetInterfaceByName("arms_1p"))firstPerson->HideAttachment(1);
            auto* animations=character->GetIAnimationSet();
            const char* selected=nullptr;
            if(animations)
                for(uint i=0;i<animations->GetAnimationCount();++i)
                {
                    const char* animation=animations->GetNameByAnimID(i);
                    if(!animation || !animation[0])continue;
                    if(!selected)selected=animation;
                    if(strstr(animation,"portrait") || strstr(animation,"idle")){selected=animation;break;}
                }
            if(selected)
            {
                CryCharAnimationParams animation;
                animation.m_nFlags=CA_LOOP_ANIMATION;
                playing=character->GetISkeletonAnim()->StartAnimation(selected,animation);
                fprintf(log,"fixture-animation,%s,%s,%d\n",name,selected,int(playing));
            }
        }
        fprintf(log,"fixture-character,%s,%d,%d\n",name,int(character!=nullptr),int(playing));
    }
    void spawnParticle(const char* name,const Vec3& location,float scale,int seed)
    {
        IParticleEffect* effect=gEnv->pParticleManager->FindEffect(name);
        SpawnParams params;
        params.nSeed=seed;
        params.bPrime=true;
        params.bEnableAudio=false;
        params.fSizeScale=scale;
        params.fSpeedScale=scale;
        IParticleEmitter* emitter=effect ? effect->Spawn(ParticleLoc(location),params) : nullptr;
        if(emitter)emitters.emplace_back(emitter);
        fprintf(log,"fixture-particle,%s,%d,%.3f,%.3f,%.3f\n",name,int(emitter!=nullptr),location.x,location.y,location.z);
    }
    void prepareFixtures()
    {
        fixturesReady=true;
        const Vec3 camera(522.85181f,496.46121f,33.64980f);
        const Vec3 forward(-.548f,.836f,0),right(.836f,.548f,0);
        if(complexActors)
        {
            const bool closeView=num("PT_FIXTURE_NEAR",0)!=0;
            Vec3 base=camera+forward*(closeView ? 3.8f : 6.f);
            base.z=32.20f;
            const float spacing=closeView ? 1.65f : 1.7f;
            spawnCharacter("QA_A01","objects/generated/model_portrait_a01/model_portrait_a01.cdf",base-right*spacing);
            spawnCharacter("QA_Joy","objects/characters/joy_player/joy_player.cdf",base);
            spawnCharacter("QA_Studio","objects/studio/look_1031.cdf",base+right*spacing);
        }
        if(exerciseParticles && gEnv->pParticleManager)
        {
            if(choice!=18)spawnParticle("tech_examples.Simple.Smoke",camera+forward*5.f-right*1.4f+Vec3(0,0,-.7f),.45f,101);
            spawnParticle("tech_examples.Tail.Sparks",camera+forward*6.f+right*1.5f+Vec3(0,0,-.8f),.35f,102);
            spawnParticle("smoke_and_fire.VS2_Fire.smallfire_base",camera+forward*8.f-right*.2f+Vec3(0,0,-1.2f),.35f,103);
            spawnParticle("tech_examples.Simple.SingleWhite",Vec3(511.4f,508.9f,33.0f),.45f,104);
        }
        fflush(log);
    }
    void updateMorphs()
    {
#ifdef EDITOR_PCDEBUGCODE
        const bool changing=phase==6 || (choice==16 && phase==2);
        const float weight=changing && (choice==16 ? step>=2 : (step/4)%2) ? .60f : .25f;
        int targets=0;
        auto iterator=gEnv->pEntitySystem->GetEntityIterator();
        for(iterator->MoveFirst();!iterator->IsEnd();)
        {
            IEntity* entity=iterator->Next();
            auto* character=entity ? entity->GetCharacter(0) : nullptr;
            auto* attachments=character ? character->GetIAttachmentManager() : nullptr;
            if(!attachments)continue;
            for(int i=0;i<attachments->GetAttachmentCount();++i)
            {
                auto* attachment=attachments->GetInterfaceByIndex(i);
                auto* skinAttachment=attachment ? attachment->GetIAttachmentSkin() : nullptr;
                auto* skin=skinAttachment ? skinAttachment->GetISkin() : nullptr;
                auto* animation=skinAttachment ? skinAttachment->GetIVertexAnimation() : nullptr;
                auto* frames=skin ? skin->GetVertexFrames() : nullptr;
                if(!animation || !frames)continue;
                for(uint channel=0;channel<std::min(4u,frames->GetCount());++channel)
                {
                    const char* name=frames->GetNameByIndex(channel);
                    if(!name || !name[0])continue;
                    animation->OverrideFrameWeightByName(skin,name,weight);
                    if(lastMorphTargets<=0)fprintf(log,"fixture-morph-target,%s,%s\n",entity->GetName(),name);
                    ++targets;
                }
            }
        }
        if(targets!=lastMorphTargets || weight!=lastMorphWeight)
        {
            fprintf(log,"fixture-morph,%.4f,%d,%d,%d,%.3f\n",clockms()-initial,phase,step,targets,weight);
            lastMorphTargets=targets;
            lastMorphWeight=weight;
        }
#endif
    }
public:
    bool Initialize(SSystemGlobalEnvironment& env,const SSystemInitParams&) override {
        if(!getenv("PT_LOG"))return false;
        log=fopen(getenv("PT_LOG"),"wb"); if(!log)return false;
        setvbuf(log,nullptr,_IOFBF,1024*1024);
        LARGE_INTEGER f;QueryPerformanceFrequency(&f);freq=double(f.QuadPart);initial=clockms();
        auto* mode=getenv("PT_MODE");raster=mode && !strcmp(mode,"raster");
        n=num("PT_N",3);spp=num("PT_SPP",32);finalSpp=num("PT_LIGHT",128);duration=real("PT_SECONDS",5);
        waitForShaderQueue=num("PT_SHADER_QUIET",0)!=0;
        captureHybrid=num("PT_CAPTURE_HYBRID",0)!=0;
        complexActors=num("PT_COMPLEX_ACTORS",0)!=0;
        exerciseMorphs=num("PT_MORPH",0)!=0;
        exerciseParticles=num("PT_PARTICLES",0)!=0;
        env.pSystem->GetISystemEventDispatcher()->RegisterListener(this,"TestlevelVulkan");
        env.pLog->AddCallback(this);
        EnableUpdate(EUpdateStep::BeforeSystem,true);EnableUpdate(EUpdateStep::BeforeFinalizeCamera,true);
        EnableUpdate(EUpdateStep::AfterRenderSubmit,true);
        if(num("PT_SET",3)==18 || num("PT_SET",3)==20)
        {
            EnableUpdate(EUpdateStep::MainUpdate,true);
            EnableUpdate(EUpdateStep::BeforeRender,true);
            EnableUpdate(EUpdateStep::AfterRender,true);
        }
        if(num("PT_RASTER_DIAG",0)==8)
        {
            cpuProfiler=env.pSystem->GetLegacyProfilerInterface();
            if(cpuProfiler)cpuProfiler->AddFrameListener(this);
        }
        mark("plugin");return true;
    }
    ~CProbeBench()override{
        if(cpuProfiler && gEnv && gEnv->pSystem && gEnv->pSystem->GetLegacyProfilerInterface()==cpuProfiler)
            cpuProfiler->RemoveFrameListener(this);
        if(gEnv&&gEnv->pRenderer)endVideo();
        if(gEnv&&gEnv->pLog)gEnv->pLog->RemoveCallback(this);
        if(gEnv&&gEnv->pSystem)gEnv->pSystem->GetISystemEventDispatcher()->RemoveListener(this);
        if(log)fclose(log);
    }
    void OnWriteToConsole(const char* m,bool newline)override{}
    void OnFrameEnd(TTime,ILegacyProfiler* profiler) override
    {
        if(!log || phase!=6 || (++cpuProfileFrames%15)!=0)return;
        const double stamp=clockms()-initial;
        for(auto* tracker:*profiler->GetActiveTrackers())
        {
            const auto* desc=tracker->pDescription;
            if(tracker->threadId!=gEnv->mMainThreadId || !desc || tracker->totalValue.Latest()<.1f)continue;
            fprintf(log,"cpu-section,%.5f,%d,%s,%.5f,%.5f,%d,%s\n",stamp,step,profiler->GetModuleName(tracker),
                tracker->selfValue.Latest(),tracker->totalValue.Latest(),int(desc->isWaiting),desc->szEventname);
        }
    }
    void OnWriteToFile(const char* m,bool newline)override{
        if(!m)return;
        if(const char* offscreen=strstr(m,"[Bench] Vulkan offscreen"))
            if(const char* format=strstr(offscreen,"format "))
            {
                const int value=atoi(format+7);
                videoRgbaSwapchain=value==37 || value==43; // VK_FORMAT_R8G8B8A8_UNORM / SRGB
            }
        if(strstr(m,"[PathTracing] Vulkan finished:")) complete=true;
        if(strstr(m,"[PathTracing] Snapshot"))fprintf(log,"snapshot,%.5f\n",clockms()-initial);
        if(!strstr(m,"[PathTracingLive]"))return;
        if(!strstr(m," Frame "))fprintf(log,"info,%.5f,%s\n",clockms()-initial,m);
        if(strstr(m,"[PathTracingLive] Open "))fprintf(log,"opened,%.5f\n",clockms()-initial);
        if(strstr(m,"[PathTracingLive] Denoiser "))reblur=strstr(m,"Denoiser NRD REBLUR")!=nullptr;
        if(strstr(m,"[PathTracingLive] Denoiser NRD REBLUR"))fprintf(log,"active,%.4f,1\n",clockms()-initial);
        if(strstr(m,"[PathTracingLive] Denoiser built-in"))fprintf(log,"active,%.4f,0\n",clockms()-initial);
        const char* entry=strstr(m,"[PathTracingLive] Frame ");
        if(entry) {
            int id,b,r,h,missing,filter; double as,trace,resolve,x,y,z;
            if(sscanf(entry,"[PathTracingLive] Frame %d builds %d refits %d resets %d missing %d filter %d GPU %lf %lf %lf eye %lf %lf %lf",&id,&b,&r,&h,&missing,&filter,&as,&trace,&resolve,&x,&y,&z)==12) {
                fprintf(log,"rt,%.4f,%d,%d,%d,%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",clockms()-initial,id,b,r,h,missing,filter,as,trace,resolve,x,y,z);
                ++rendered; if(reblur)++reblurFrames;complete=true;
            }
        }
        if(strstr(m,"Vulkan finished:"))complete=true;
        if(strstr(m,"retaining raster")||strstr(m,"Retaining raster")||strstr(m,"unavailable"))failed=true;
    }
    void OnSystemEvent(ESystemEvent e,UINT_PTR,UINT_PTR) override{
        if(e==ESYSTEM_EVENT_LEVEL_LOAD_END){frames=0;shaderQuietSince=0;fixturesReady=false;lastMorphTargets=-1;lastMorphWeight=-1.f;loaded=true;next(0,"loaded");}
        if(e==ESYSTEM_EVENT_LEVEL_UNLOAD_START){loaded=false;emitters.clear();}
    }
    void UpdateBeforeSystem()override{beforeSystem=clockms();if(quit)gEnv->pSystem->Quit();else if(reload){reload=false;gEnv->pConsole->ExecuteString("map testlevel",false,true);}}
    void MainUpdate(float)override{afterSystem=clockms();}
    void UpdateBeforeRender()override{beforeRender=clockms();}
    void UpdateAfterRender()override{afterRender=clockms();}

    int mode=5,choice=0,stamp=0,switches=0,reloads=0,endAt=6;
    bool reload=false;
    bool placed=false;
    float a=0;
    void roundtrip()
    {
        auto* tod=gEnv->p3DEngine->GetTimeOfDay();
        auto& constants=tod->GetCurrentPreset().GetConstants();
        auto* p=constants.GetPathTracingPreset();
        if (!p || !getenv("PT_DIR")) { mark("missing-preset");return; }
        const auto old=*p;
        const string name=tod->GetCurrentPresetName();
        const string file=string(getenv("PT_DIR"))+"/session.env";
        const string file2=string(getenv("PT_DIR"))+"/resaved.env";
        fprintf(log,"old-preset,%s,%d,%d,%d,%d\n",name.c_str(),p->Mode(),p->liveCompute,p->adaptive,read("r_PathTracing"));
        p->configured=p->authored=p->live=p->liveCompute=p->adaptive=true;
        p->spatialGI=p->refineStill=false;
        p->minScale=52;p->maxScale=91;p->targetFPS=54;p->width=896;p->bounces=3;
        p->sampling=CryPathTracing::Preset::ESampling::Custom;p->samples=3;
        p->liveFilter=2;
        const bool saved=tod->ExportPreset(name.c_str(),file.c_str());
        *p=old;
        const bool loaded=saved && tod->ImportPreset(name.c_str(),file.c_str());
        constants.ApplyPathTracingPreset();
        bool ok=loaded && p->Mode()==7 && p->configured && p->minScale==52 && p->maxScale==91 &&
            !p->spatialGI && !p->refineStill && p->adaptive && p->samples==3 && p->targetFPS==54 &&
            read("r_PathTracingWidth")==896 && read("r_PathTracingDynamic")==1 &&
            read("r_PathTracingEnvSamples")==3 && read("r_PathTracingTargetFPS")==54 &&
            read("r_PathTracingMinScale")==52 && read("r_PathTracingMaxScale")==91 &&
            read("r_PathTracingSpatialGI")==0 && read("r_PathTracingRefineStill")==0 &&
            read("r_PathTracing")==0 && read("r_PathTracingDenoiser")==0;
        if(loaded)tod->ExportPreset(name.c_str(),file2.c_str());
        *p=old;
        constants.ApplyPathTracingPreset();
        mark(ok && read("r_PathTracing")==0?"roundtrip-ok":"roundtrip-error");
    }
    Vec3 outer{ZERO},inner{ZERO};
    bool doorway=false;
    void chooseDoor()
    {
        // Probe the static house in the exported test level. Require clearance
        // for feet and shoulders on both sides, and solid wall beside the gap.
        auto blocked=[&](const Vec3& p,const Vec3& v){
            ray_hit hit;
            return gEnv->pPhysicalWorld->RayWorldIntersection(p,v,ent_static|ent_terrain,
                rwi_stop_at_pierceable|rwi_colltype_any,&hit,1)>0;
        };
        const Vec3 cabin(513.31848f,506.34390f,33.60f);
        int best=0;
        for (Vec3 dir : {Vec3(0,-1,0),Vec3(1,0,0),Vec3(-1,0,0),Vec3(0,1,0)})
        {
            const Vec3 side(dir.y,-dir.x,0);
            int streak=0, walls=0;
            for(int i=-27;i<=27;++i)
            {
                const Vec3 p=cabin+side*(i*.1f);
                bool hit=blocked(p,dir*7.f)||blocked(p-Vec3(0,0,1.1f),dir*7.f);
                if(hit)
                {
                    if(walls && streak>best && streak>=6 && streak<26)
                    {
                        best=streak;
                        inner=p-side*(.05f*(streak+1));
                        outer=inner+dir*7.f;
                        doorway=true;
                    }
                    ++walls;streak=0;
                }
                else ++streak;
            }
        }
        fprintf(log,"door,%d,%.4f,%.4f,%.4f,%.4f\n",best,outer.x,outer.y,inner.x,inner.y);
    }
    void configureQualityRun()
    {
        // Compatibility settings, repeat noise floor, candidate, higher spp.
        bool baseline=run<2;
        set("r_PathTracingNeighborhood",baseline?0:32);
        set("r_PathTracingRasterDepth",1);
        set("r_PathTracingEarly",baseline?0:1);
        set("r_PathTracingLiveSamples",run==3?4:1);
        set("r_PathTracingDynamic",0);
    }
    void countVisibleHumans(const char* label)
    {
        int total=0,visible=0;
        auto iterator=gEnv->pEntitySystem->GetEntityIterator();
        for(iterator->MoveFirst();!iterator->IsEnd();)
        {
            auto* entity=iterator->Next();
            if(entity && entity->GetClass() && !strcmp(entity->GetClass()->GetName(),"Human"))
            {
                ++total;
                visible+=!entity->IsHidden();
            }
        }
        fprintf(log,"character-count,%.5f,%s,%d,%d\n",clockms()-initial,label,total,visible);
    }
    void characterComparisonCamera()
    {
        CCamera camera=gEnv->pSystem->GetViewCamera();
        const bool crowdView=num("PT_RASTER_DIAG",0)==7;
        const float yaw=crowdView?atan2f(5.7f,7.3f):atan2f(0.529634f,0.848226f);
        const Vec3 position=crowdView?Vec3(526.f,493.f,34.f):Vec3(525.64874f,498.37021f,33.64978f);
        const Vec3 side(cosf(yaw),sinf(yaw),0);
        const float seconds=float(clockms()-base)*.001f;
        const float offset=phase==3?1.25f*sinf(seconds*gf_PI*.5f):0.f;
        Matrix34 tm;
        tm.SetRotationXYZ(Ang3(0,0,yaw),position+side*offset);
        camera.SetMatrix(tm);
        camera.SetFrustum(1920,1080,DEG2RAD(55.f),camera.GetNearPlane(),camera.GetFarPlane(),camera.GetPixelAspectRatio());
        gEnv->pSystem->SetViewCamera(camera);
    }
    bool characterPairedComparison() const
    {
        const int mode=num("PT_RASTER_DIAG",0);
        return choice==20 && (mode==6 || mode==7 || (mode>=9 && mode<=13));
    }
    bool shadowPairedComparison() const
    {
        const int mode=num("PT_RASTER_DIAG",0);
        return choice==20 && mode>=9 && mode<=13;
    }
    int shadowComparisonVariant() const
    {
        return num("PT_RASTER_DIAG",0)==10 ? 1-run : run;
    }
    void setShadowComparison()
    {
        const int variant=shadowComparisonVariant();
        const int mode=num("PT_RASTER_DIAG",0);
        set(shadowReuseCVar(),mode==12?0:variant);
        if(mode==13)
        {
            set(renderReuseCVar(),variant);
            return;
        }
        set("r_VkReuseTemporaryObjects",mode==11?0:variant);
    }
    void captureCharacterComparison(const char* label)
    {
        if(characterPairedComparison())
        {
            const int variant=shadowPairedComparison() ? shadowComparisonVariant() : run;
            char name[64];snprintf(name,sizeof(name),"%s-%s",label,variant==0?"before":"after");
            capture(name);
        }
        else capture(label);
    }
    void UpdateBeforeFinalizeCamera()override{
        finalizeCamera=clockms();
        if(!loaded)return;
        if(freezeComparison){gEnv->pSystem->SetViewCamera(frozenCamera);return;}
        if(!frames){
            mode=num("PT_BACKEND",5); choice=num("PT_SET",0); endAt=num("PT_MAXFRAMES",6);
            raster=choice==1 || choice==9 || choice==19 || ((choice==18 || choice==20) && num("PT_RASTER",0));
            set("sys_MaxFPS",0);set("r_VSync",0);set("r_DisplayInfo",0);set("r_profiler",0);
            set("r_PathTracingLiveSamples",spp);set("r_PathTracingLiveStats",num("PT_BASE",1));set("r_PathTracing",0);
            set("ai_SystemUpdate",0);set("hud_hide",num("PT_HUD",0)?0:1);
            if(choice==20)set("t_Scale",0);
            if(((choice==18 || choice==20) && num("PT_RASTER_DIAG",0)==3) || (characterPairedComparison() && !shadowPairedComparison()))
                set(renderReuseCVar(),0);
            if(shadowPairedComparison())
                setShadowComparison();
            if(choice==18 && num("PT_RASTER_DIAG",0)==11)
            {
                set(shadowReuseCVar(),1);
                set("r_VkReuseTemporaryObjects",0);
            }
            if(getenv("PT_HYBRID"))set("r_PathTracingHybrid",num("PT_HYBRID",1));
            set("r_PathTracingWidth",num("PT_W",1920));set("r_PathTracingBounces",num("PT_BOUNCES",4));set("r_PathTracingExposure",0);
            set("r_PathTracingDenoise",num("PT_FILTER",1));set("r_PathTracingDenoiser",mode==7?0:1);
            set("r_PathTracingReSTIRGI",num("PT_GI",1));
            if (getenv("PT_SHARE"))set("r_PathTracingComputeShare",num("PT_SHARE",1));
            if (getenv("PT_SPATIAL"))set("r_PathTracingSpatialGI",num("PT_SPATIAL",1));
            set("r_PathTracingDynamic",num("PT_SHADER",0));if(getenv("PT_PITCH"))set("r_PathTracingNeighborhood",num("PT_PITCH",32));if(getenv("PT_HDR"))set("r_PathTracingEarly",num("PT_HDR",1));if(getenv("PT_FOV"))set("r_PathTracingRasterDepth",num("PT_FOV",1));set("r_PathTracingTargetFPS",mode==7?30:60);
            set("r_PathTracingMinScale",num("PT_MIN",50));set("r_PathTracingMaxScale",num("PT_MAX",100));
            if(exerciseMorphs){set("ca_vaBlendEnable",1);set("ca_vaProfile",0);set("ca_vaBlendCullingThreshold",0);}
            if(exerciseParticles)set("r_ParticlesHalfRes",num("PT_PARTICLE_HALFRES",0));
            fprintf(log,"compute-skin-config,%d,%d,%d\n",read("r_ComputeSkinning"),read("r_ComputeSkinningMorphs"),read("r_ComputeSkinningTangents"));
            if(auto* v=gEnv->pConsole->GetCVar("e_TimeOfDaySpeed"))v->Set(0.f);
            if(auto* tod=gEnv->p3DEngine->GetTimeOfDay())tod->SetTime(12.f,true);
            last=base=clockms();mark("first");
        }
        if(!fixturesReady && frames>16 && (complexActors || exerciseParticles))prepareFixtures();
        if(exerciseMorphs && frames>16)updateMorphs();
        if((choice==6 || choice==11 || choice==18 || choice==19) && !placed && frames>8 && gEnv->pGameFramework)
        {
            auto* entity=gEnv->pEntitySystem->GetEntity(gEnv->pGameFramework->GetClientActorId());
            auto* player=gEnv->pGameFramework->GetClientActor();
            if(entity&&player&&!player->IsDead()){
                const Quat q=Quat::CreateRotationZ(DEG2RAD(33.19f));
                entity->SetPosRotScale(Vec3(522.85181f,496.46121f,32.55f),q,Vec3(1));
                player->SetViewRotation(q);
                placed=true;mark("spawn");
            }
        }
        if(choice==19 && phase==9)
        {
            if(rasterMeasuring && activeRasterCases[rasterCase].combat)playGame();
            return;
        }
        if(choice==20)
        {
            characterComparisonCamera();
            return;
        }
        if(phase==6){
            if(choice==18){playGame();return;}
            if (choice==11 && step<30) return;
            const int t=(step-(choice==11?30:0))%360;
            if (t==0||t==30||t==180||t==210){
                SInputEvent key;
                key.deviceType=eIDT_Keyboard;
                key.keyId=t>=180?eKI_D:eKI_A;
                key.keyName=t>=180?"d":"a";
                key.state=t%180==0?eIS_Pressed:eIS_Released;
                key.value=t%180==0?1.f:0.f;
                if(gEnv->pInput)
                {
                    if(choice==11)key.pSymbol=gEnv->pInput->LookupSymbol(eIDT_Keyboard,0,key.keyId);
                    mark("input");gEnv->pInput->PostInputEvent(key);mark("input-done");
                }
            }
            return;
        }
        CCamera camera=gEnv->pSystem->GetViewCamera();
        Matrix34 tm;
        const float seconds=float(clockms()-base)*.001f;
        float d=.8f*sinf(seconds*gf_PI*.5f);
        float yaw=33.19f;
        int test=phase;
        if(choice==2&&phase==2)test=2+(int(seconds/12)%4);
        if(test==5){d=10.0f*sinf(seconds*gf_PI/10);yaw+=180.f*sinf(seconds*gf_PI/10);}
        else if(test!=4&&test!=3)d=0;
        if((choice==3 || choice==8 || choice==9) && phase>=3)d=.8f*sinf(2*gf_PI*float(step)/200);
        if(choice==15 && phase==2) d=seconds<.2f?0.f:seconds<6.f?25.f:0.f;
        if(choice==5 && phase==2) d=(int(seconds/5)%2)*25.f;
        tm.SetRotationXYZ(Ang3(DEG2RAD(-6.f),0,DEG2RAD(yaw)),Vec3(522.85181f+.836f*d,496.46121f+.548f*d,33.64980f));
        if(choice==12 && phase==2 && doorway)
        {
            float u=.5f-.5f*cosf(seconds*gf_PI/6.f);
            const Vec3 forward=inner-outer;
            const float turn=180.f*clamp_tpl((seconds-5.0f)*.5f,0.f,1.f);
            tm.SetRotationXYZ(Ang3(DEG2RAD(-5.f),0,atan2f(-forward.x,forward.y)+DEG2RAD(turn)),outer+forward*u);
        }
        if(choice==13 && phase==2)
            set("r_PathTracingMaxScale",seconds<4?100:seconds<8?75:seconds<12?60:100);
        camera.SetMatrix(tm);
        gEnv->pSystem->SetViewCamera(camera);
    }
    void UpdateAfterRenderSubmit() override {
        if(!loaded || quit)return;
        double now=clockms(), elapsed=now-base;
        ++frames;
        auto* p=gEnv->pRenderer;
        auto* st=p->GetRPPStats(eRPPSTATS_OverallFrame);
        const auto& cam=gEnv->pSystem->GetViewCamera();
        auto pos=cam.GetPosition();auto dir=cam.GetMatrix().GetColumn1();
        fprintf(log,"frame,%.5f,%d,%d,%d,%.5f,%.6f,%d,%d,%.5f,%.5f,%.5f,%.6f,%.6f,%.6f,%.6f,%d,%.6f\n",now-initial,phase,run,step,now-last,st?st->gpuTime:0.,st?st->numDIPs:0,st?st->numPolys:0,pos.x,pos.y,pos.z,dir.x,dir.y,dir.z,cam.GetFov(),int(rendered),gEnv->pTimer->GetCurrTime());
        if(((choice==18 && phase==6) || (choice==20 && (phase==2 || phase==3))) && step%15==0)
        {
            const auto* sections=p->GetRPPDetailedStatsArray();
            if(sections)
                for(const auto& section:*sections)
                    if(section.gpuTime>=.15f || section.cpuTime>=.5f)
                        fprintf(log,"stage,%.5f,%d,%s,%d,%.5f,%.5f,%d,%d\n",now-initial,step,section.name,int(section.recLevel),section.gpuTime,section.cpuTime,section.numDIPs,section.numPolys);
        }
        if(!(frames%48)||(mode==7&&phase!=0))fflush(log);
        if(waitForShaderQueue)
        {
            SShaderCacheStatistics shaders;
            p->EF_Query(EFQ_GetShaderCacheInfo,shaders);
            if(shaders.m_nNumShaderAsyncCompiles)shaderQuietSince=0;
            else if(!shaderQuietSince)shaderQuietSince=now;
            if(step%60==0)fprintf(log,"shader,%.5f,%d,%d,%llu,%d,%llu\n",now-initial,phase,step,
                (unsigned long long)shaders.m_nNumShaderAsyncCompiles,int(shaders.m_bShaderCompileActive),
                (unsigned long long)shaders.m_nTotalLevelShaderCacheMisses);
        }
        if(captureHybrid && num("PT_CAPTURE_HYBRID",0)==1 && phase==6 && (step==2 || step==10 || step==20 || step==35))
        {
            char name[32];snprintf(name,sizeof(name),"game_6_%d",step);
            capture(name);
        }
        if(choice==18 && phase==6)captureVideo(now);
        if(captureHybrid && exerciseMorphs && choice==16 && phase==2 && step==6)
            capture("morph_changed");
        if(choice==16 && phase==2 && num("PT_ANIMATE_LIVE",0))
        {
            if(step==7){set("t_Scale",1);mark("animate-live");}
            if(captureHybrid && step==16)capture("animated");
        }
        if(choice==19 && phase==9)
        {
            ++step;
            updateRasterDiagnosis(*p,now,elapsed,st);
            last=now;
            return;
        }
        if(choice==20 && (phase==2 || phase==3))
        {
            IRenderer::SRenderTimes times{};p->GetRenderTimes(times);
            fprintf(log,"character-frame,%.5f,%d,%d,%d,%.5f,%.5f,%.5f,%.5f,%d,%d\n",
                now-initial,phase,p->GetWidth(),p->GetHeight(),now-last,times.fTimeProcessedRTScene*1000,
                times.fTimeProcessedRT*1000,times.fWaitForMain*1000,read("r_GeomInstancing"),read("r_MultiThreadedDrawing"));
        }
        if((choice==18 && phase==6)||(choice==20 && (phase==2 || phase==3)))
        {
            IRenderer::SRenderTimes times{};p->GetRenderTimes(times);
            if(beforeSystem<=afterSystem && afterSystem<=finalizeCamera && finalizeCamera<=beforeRender && beforeRender<=afterRender && afterRender<=now)
                fprintf(log,"main-timing,%.5f,%d,%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",
                    now-initial,phase,run,afterSystem-beforeSystem,finalizeCamera-afterSystem,beforeRender-finalizeCamera,
                    afterRender-beforeRender,now-afterRender,times.fWaitForRender*1000,times.fWaitForGPU_MT*1000,
                    times.fWaitForMain*1000,times.fWaitForGPU_RT*1000,times.fTimeProcessedRT*1000,times.fTimeProcessedRTScene*1000);
        }
        last=now;++step;
        if((choice==3 || choice==8 || choice==9) && (phase==2 || phase==3) && step>=n && step<n+4){
            char file[512];sprintf(file,"%s/screenshot_p%d_%d_%d.png",getenv("PT_DIR")?getenv("PT_DIR"):"Z:/work/ce",num("PT_LIGHT",0)+run,phase,step);
            if(!p->ScreenShot(file))mark("image-error");
        }
        if(phase==0 && (elapsed>=10000 && frames>(complexActors?120:60)) &&
            (!waitForShaderQueue || (shaderQuietSince && now-shaderQuietSince>=3000))){
            if(captureHybrid)capture("raster_ready");
            set("t_Smoothing",0);if(choice!=11&&choice!=18&&choice!=19)set("t_Scale",0);
            set("r_HDREyeAdaptationSpeed",0);set("r_HDRRangeAdaptationSpeed",0);
            set("r_profiler",choice==14 || (choice==18 && !num("PT_DIAG",1)) ? 0 : 3);
            fprintf(log,"config,%d,%d,%d,%d,%d,%d,%.6f,%d,%d,%d,%.5f,%d,%d\n",read("r_Width"),read("r_Height"),read("sys_spec"),read("r_VSync"),read("sys_MaxFPS"),read("r_profiler"),cam.GetFov(),read("r_PathTracingWidth"),read("r_PathTracingBounces"),read("r_PathTracingLiveSamples"),gEnv->pTimer->GetTimeScale(),read("r_PathTracingReSTIRGI"),read("r_PathTracingDynamic"));
            if(choice==8)configureQualityRun();
            if(choice==12)chooseDoor();
            if(choice==15)
            {
                const Vec3 a(522.85181f,496.46121f,33.64980f);
                int gaps=0,blocked=0;
                for(int j=-100;j<=100;++j)
                {
                    Vec3 p=a+Vec3(.836f,.548f,0)*(.1f*j);
                    ray_hit hit;
                    if(!gEnv->pPhysicalWorld->RayWorldIntersection(p,Vec3(0,0,-2),ent_static|ent_terrain,
                        rwi_stop_at_pierceable|rwi_colltype_any,&hit,1)) ++gaps;
                    else if (hit.dist<1.35f) ++blocked;
                }
                fprintf(log,"clearance,201,%d,%d\n",gaps,blocked);
            }
            if(choice==10){roundtrip();mark("done");quit=true;return;}
            next(1,"switch");stamp=rendered;set("r_PathTracing",raster?0:mode);
        }else if(phase==1){
            if(elapsed>80000 && rendered==stamp && !raster){mark("failed");quit=true;return;}
            if((raster && step>=96)||(!raster && (rendered-stamp>=(mode==7||choice==15?6:100)||(!num("PT_BASE",1)&&elapsed>12000)))){
                if(choice==20)
                {
                    if(waitForShaderQueue && (!shaderQuietSince || now-shaderQuietSince<2000))return;
                    countVisibleHumans("static-start");
                    fprintf(log,"character-settings,%d,%d,%d,%d,%d,%d,%d\n",read("r_GeomInstancing"),read("e_Shadows"),read("r_ComputeSkinning"),read("r_PathTracingDynamic"),read("r_PathTracingWidth"),read("r_PathTracingLiveSamples"),read(renderReuseCVar()));
                    fprintf(log,"shadow-batch-setting,%d,%d\n",read(shadowReuseCVar()),read("r_VkReuseTemporaryObjects"));
                    next(2,"character-static");return;
                }
                if(choice==19)
                {
                    if(waitForShaderQueue && (!shaderQuietSince || now-shaderQuietSince<2000))return;
                    originalShadows=read("e_Shadows");originalDrawJobs=read("r_MultiThreadedDrawing");
                    originalCustomWidth=read("r_CustomResWidth");originalCustomHeight=read("r_CustomResHeight");
                    originalFlushMode=read("r_FlushToGPU");
                    if(num("PT_RASTER_DIAG",0)==2)
                    {
                        activeRasterCases=actorCases;
                        activeRasterCaseCount=CRY_ARRAY_COUNT(actorCases);
                    }
                    startRasterCase(0);return;
                }
                if(choice==2)set("t_Scale",1);
                if(choice==6||choice==11||choice==18){
                    if(waitForShaderQueue && (!shaderQuietSince || now-shaderQuietSince<2000))return;
                    if(captureHybrid)capture("hybrid_ready");
                    if(choice==18)
                    {
                        countVisibleHumans("combat-start");
                        fprintf(log,"shadow-batch-setting,%d,%d\n",read(shadowReuseCVar()),read("r_VkReuseTemporaryObjects"));
                    }
                    set("t_Scale",1);set("ai_SystemUpdate",1);next(6,"measured");
                    if(choice==18)beginVideo();
                }
                else{
                    if(captureHybrid && choice==16){
                        if(waitForShaderQueue && (!shaderQuietSince || now-shaderQuietSince<2000))return;
                        capture("hybrid_ready");
                    }
                    next(2,"measured");
                }
            }
        }else if(choice==20 && phase==2 && elapsed>=duration*1000)
        {
            mark("character-static-end");countVisibleHumans("static-end");
            captureCharacterComparison("character-static");next(3,"character-motion");
        }else if(choice==20 && phase==3 && elapsed>=duration*1000)
        {
            mark("character-motion-end");countVisibleHumans("motion-end");
            next(4,"character-settle");
        }else if(choice==20 && phase==4 && elapsed>=3000)
        {
            captureCharacterComparison("character-return");
            if(characterPairedComparison() && run==0)
            {
                ++run;
                set("r_PathTracing",0);
                set(renderReuseCVar(),1);
                if(shadowPairedComparison())setShadowComparison();
                next(21,"character-restart");
                return;
            }
            set("r_PathTracing",0);set("r_profiler",0);set("t_Scale",1);
            mark("done");quit=true;
        }else if(choice==20 && phase==21 && elapsed>=2000)
        {
            stamp=rendered;next(1,"switch");set("r_PathTracing",raster?0:mode);
        }else if(choice!=20 && phase>=2&&phase<=6 && ((choice==3||choice==8||choice==9)?step>=n+16:elapsed>=duration*1000)){
            if((phase>=endAt||choice==2||choice==4||choice==5)){
                if(choice==18)countVisibleHumans("combat-end");
                if(choice==18 && !raster && num("PT_CAPTURE_HYBRID",0)==2)
                {
                    frozenCamera=cam;freezeComparison=true;
                    set("t_Scale",0);set("ai_SystemUpdate",0);next(8,"combat-frozen");
                    return;
                }
                endVideo();set("r_PathTracing",0);next(7,"return");
            }else{
                if(phase==3)set("t_Scale",1);
                if(phase==5)set("ai_SystemUpdate",1);
                next(phase+1,"measured");
            }
        }else if(phase==8 && step>=16){
            capture("combat_path_frozen");set("r_PathTracing",0);next(7,"return");
        }else if(phase==7 && elapsed>=3000){
            if(choice==8 && ++run<4){
                configureQualityRun();stamp=rendered;next(1,"switch");set("r_PathTracing",mode);
            }
            else if(raster && reloads<num("PT_RELOADS",0)){
                set("t_Scale",1);++reloads;reload=true;loaded=false;mark("reload");
            }else if(choice==4 && ++switches<20){
                if(switches%3==0 && reloads<5){set("t_Scale",1);++reloads;reload=true;loaded=false;mark("reload");}
                else {stamp=rendered;next(1,"switch");set("r_PathTracing",mode);}
            }else{if(captureHybrid)capture("raster_return");set("r_profiler",0);set("t_Scale",1);mark("done");quit=true;}
        }
    }
};
CRYREGISTER_SINGLETON_CLASS(CProbeBench)
