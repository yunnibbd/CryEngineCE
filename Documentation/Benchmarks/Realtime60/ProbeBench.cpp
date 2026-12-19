#define eCryModule eCryM_EnginePlugin
#include <CryCore/Platform/platform.h>
#include <CrySystem/ICryPlugin.h>
#include <CrySystem/ILog.h>
#include <CrySystem/ITimer.h>
#include <CrySystem/IConsole.h>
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
#include <../CryAction/IActorSystem.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <atomic>
class CProbeBench final:public Cry::IEnginePlugin,public ISystemEventListener,public ILogCallback
{
    CRYINTERFACE_BEGIN()
    CRYINTERFACE_ADD(Cry::IEnginePlugin)
    CRYINTERFACE_END()
    CRYGENERATE_SINGLETONCLASS_GUID(CProbeBench,"Testlevel Vulkan timing","513ca60e-2668-47c9-a8b9-c12d91e67c24"_cry_guid)
    FILE* log=nullptr;
    int step=0; bool reference=false; int phase=0,run=0,frames=0,n=3,spp=32,finalSpp=128;
    double initial=0,base=0,last=0,freq=1,duration=5,shaderQuietSince=0;
    bool loaded=false,quit=false,raster=false;
    bool waitForShaderQueue=false,captureHybrid=false;
    std::atomic<int> rendered{0},reblurFrames{0};std::atomic<bool> reblur{false};
    std::atomic<bool> complete{false},failed{false};
    static int num(const char* a,int def){const char* v=getenv(a);return v?atoi(v):def;}
    static float real(const char* a,float def){const char* v=getenv(a);return v?float(atof(v)):def;}
    double clockms()const{LARGE_INTEGER x; QueryPerformanceCounter(&x);return x.QuadPart*1000./freq;}
    static int read(const char* key){auto* v=gEnv->pConsole->GetCVar(key);return v?v->GetIVal():-10;}
    static void set(const char* key,int x){if(auto* v=gEnv->pConsole->GetCVar(key)){if(v->GetType()==ECVarType::Float)v->Set(float(x));else v->Set(x); }}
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
        env.pSystem->GetISystemEventDispatcher()->RegisterListener(this,"TestlevelVulkan");
        env.pLog->AddCallback(this);
        EnableUpdate(EUpdateStep::BeforeSystem,true);EnableUpdate(EUpdateStep::BeforeFinalizeCamera,true);
        EnableUpdate(EUpdateStep::AfterRenderSubmit,true);
        mark("plugin");return true;
    }
    ~CProbeBench()override{
        if(gEnv&&gEnv->pLog)gEnv->pLog->RemoveCallback(this);
        if(gEnv&&gEnv->pSystem)gEnv->pSystem->GetISystemEventDispatcher()->RemoveListener(this);
        if(log)fclose(log);
    }
    void OnWriteToConsole(const char* m,bool newline)override{}
    void OnWriteToFile(const char* m,bool newline)override{
        if(!m)return;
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
        if(e==ESYSTEM_EVENT_LEVEL_LOAD_END){frames=0;shaderQuietSince=0;loaded=true;next(0,"loaded");}
        if(e==ESYSTEM_EVENT_LEVEL_UNLOAD_START)loaded=false;
    }
    void UpdateBeforeSystem()override{if(quit)gEnv->pSystem->Quit();else if(reload){reload=false;gEnv->pConsole->ExecuteString("map testlevel",false,true);}}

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
    void UpdateBeforeFinalizeCamera()override{
        if(!loaded)return;
        if(!frames){
            mode=num("PT_BACKEND",5); choice=num("PT_SET",0); endAt=num("PT_MAXFRAMES",6);
            raster=choice==1 || choice==9;
            set("sys_MaxFPS",0);set("r_VSync",0);set("r_DisplayInfo",0);set("r_profiler",0);
            set("r_PathTracingLiveSamples",spp);set("r_PathTracingLiveStats",num("PT_BASE",1));set("r_PathTracing",0);
            set("ai_SystemUpdate",0);set("hud_hide",num("PT_HUD",0)?0:1);
            if(getenv("PT_HYBRID"))set("r_PathTracingHybrid",num("PT_HYBRID",1));
            set("r_PathTracingWidth",num("PT_W",1920));set("r_PathTracingBounces",num("PT_BOUNCES",4));set("r_PathTracingExposure",0);
            set("r_PathTracingDenoise",num("PT_FILTER",1));set("r_PathTracingDenoiser",mode==7?0:1);
            set("r_PathTracingReSTIRGI",num("PT_GI",1));
            if (getenv("PT_SHARE"))set("r_PathTracingComputeShare",num("PT_SHARE",1));
            if (getenv("PT_SPATIAL"))set("r_PathTracingSpatialGI",num("PT_SPATIAL",1));
            set("r_PathTracingDynamic",num("PT_SHADER",0));if(getenv("PT_PITCH"))set("r_PathTracingNeighborhood",num("PT_PITCH",32));if(getenv("PT_HDR"))set("r_PathTracingEarly",num("PT_HDR",1));if(getenv("PT_FOV"))set("r_PathTracingRasterDepth",num("PT_FOV",1));set("r_PathTracingTargetFPS",mode==7?30:60);
            set("r_PathTracingMinScale",num("PT_MIN",50));set("r_PathTracingMaxScale",num("PT_MAX",100));
            if(auto* v=gEnv->pConsole->GetCVar("e_TimeOfDaySpeed"))v->Set(0.f);
            if(auto* tod=gEnv->p3DEngine->GetTimeOfDay())tod->SetTime(12.f,true);
            last=base=clockms();mark("first");
        }
        if((choice==6 || choice==11) && !placed && frames>8 && gEnv->pGameFramework)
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
        if(phase==6){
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
        if(captureHybrid && phase==6 && (step==2 || step==10 || step==20 || step==35))
        {
            char name[32];snprintf(name,sizeof(name),"game_6_%d",step);
            capture(name);
        }
        last=now;++step;
        if((choice==3 || choice==8 || choice==9) && (phase==2 || phase==3) && step>=n && step<n+4){
            char file[512];sprintf(file,"%s/screenshot_p%d_%d_%d.png",getenv("PT_DIR")?getenv("PT_DIR"):"Z:/work/ce",num("PT_LIGHT",0)+run,phase,step);
            if(!p->ScreenShot(file))mark("image-error");
        }
        if(phase==0 && (elapsed>=10000 && frames>60) &&
            (!waitForShaderQueue || (shaderQuietSince && now-shaderQuietSince>=3000))){
            if(captureHybrid)capture("raster_ready");
            set("t_Smoothing",0);if(choice!=11)set("t_Scale",0);
            set("r_HDREyeAdaptationSpeed",0);set("r_HDRRangeAdaptationSpeed",0);
            set("r_profiler",choice==14?0:3);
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
                if(choice==2)set("t_Scale",1);
                if(choice==6||choice==11){
                    if(waitForShaderQueue && (!shaderQuietSince || now-shaderQuietSince<2000))return;
                    if(captureHybrid)capture("hybrid_ready");
                    set("t_Scale",1);set("ai_SystemUpdate",1);next(6,"measured");
                }
                else next(2,"measured");
            }
        }else if(phase>=2&&phase<=6 && ((choice==3||choice==8||choice==9)?step>=n+16:elapsed>=duration*1000)){
            if((phase>=endAt||choice==2||choice==4||choice==5)){
                set("r_PathTracing",0);next(7,"return");
            }else{
                if(phase==3)set("t_Scale",1);
                if(phase==5)set("ai_SystemUpdate",1);
                next(phase+1,"measured");
            }
        }else if(phase==7 && elapsed>=3000){
            if(choice==8 && ++run<4){
                configureQualityRun();stamp=rendered;next(1,"switch");set("r_PathTracing",mode);
            }
            else if(choice==4 && ++switches<20){
                if(switches%3==0 && reloads<5){set("t_Scale",1);++reloads;reload=true;loaded=false;mark("reload");}
                else {stamp=rendered;next(1,"switch");set("r_PathTracing",mode);}
            }else{if(captureHybrid)capture("raster_return");set("r_profiler",0);set("t_Scale",1);mark("done");quit=true;}
        }
    }
};
CRYREGISTER_SINGLETON_CLASS(CProbeBench)
