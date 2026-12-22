// Runtime authoring uses the renderer's actual view. Objects, render meshes,
// lighting and character attachments follow the same capture path as a level.
struct NativeTraceControl
{
    const char* name;
    int previous;
};
std::vector<NativeTraceControl> m_nativeTraceControls;
int m_nativeTraceMode=0, m_nativeTraceStartFrame=0;
unsigned m_nativeTraceSerial=0, m_nativeTraceFailed=0, m_nativeTraceStill=0;
uint64 m_nativeTraceSettings=0, m_nativeTraceScene=0;

void TraceVariable(const char* name,int value)
{
    if (auto* c=gEnv->pConsole->GetCVar(name))
    {
        auto entry=std::find_if(m_nativeTraceControls.begin(),m_nativeTraceControls.end(),
            [&](const NativeTraceControl& v){return !strcmp(v.name,name);});
        if (entry==m_nativeTraceControls.end()) m_nativeTraceControls.push_back({name,c->GetIVal()});
        if (c->GetIVal()!=value) c->Set(value);
    }
}

void StopNativeTrace()
{
    if (m_nativeTraceControls.empty()) return;
    if (auto* c=gEnv->pConsole->GetCVar("r_PathTracing")) c->Set(0);
    // Restore the original device mode last, after its other options.
    for (auto it=m_nativeTraceControls.rbegin(); it!=m_nativeTraceControls.rend(); ++it)
        if (auto* c=gEnv->pConsole->GetCVar(it->name)) c->Set(it->previous);
    m_nativeTraceControls.clear();
    m_nativeTraceMode=0;
    m_nativeTraceSettings=m_nativeTraceScene=0;
    m_nativeTraceStill=0;
}

struct TraceHash
{
    uint64 value=1469598103934665603ull;
    void Add(const void* data,size_t bytes)
    {
        const auto* p=static_cast<const uint8*>(data);
        for (size_t i=0;i<bytes;++i) value=(value^p[i])*1099511628211ull;
    }
    template<class T> void Add(const T& data) { Add(&data,sizeof(data)); }
};

uint64 NativeTraceSceneSignature() const
{
    const auto& p=m_link.data;
    TraceHash hash;
    hash.Add(p.chairVisible);hash.Add(p.carVisible);
    hash.Add(p.environment);
    for (size_t i=0;i<p.actors.size();++i)
    {
        hash.Add(p.identity[i]);hash.Add(p.actors[i].visible);
        if (p.actors[i].visible<.5f) continue;
        hash.Add(p.outfit[i]);
        const auto& actor=p.live[i];
        hash.Add(actor.key.c_str(),actor.key.size());
        hash.Add(actor.profile.surface);hash.Add(actor.profile.guides);
        hash.Add(actor.materials.data(),actor.materials.size()*sizeof(actor.materials[0]));
    }
    for (const auto& object:p.objects)
    {
        if (!object.kind) continue;
        hash.Add(object.id);hash.Add(object.kind);hash.Add(object.flags&17u);
        hash.Add(object.asset);
        if (object.kind!=6) hash.Add(object.material);
        if (!p.traceLive) hash.Add(object);
    }
    if (!p.traceLive) hash.Add(p.lights);
    return hash.value;
}

void RefreshNativeTrace()
{
    if (auto* c=gEnv->pConsole->GetCVar("r_PathTracingRefresh"))
        TraceVariable(c->GetName(),c->GetIVal()==2147483647?0:c->GetIVal()+1);
    m_nativeTraceStartFrame=m_frame;
}

int SelectNativeTraceMode(const CryPathTracing::PreviewStatus& status) const
{
    using CryPathTracing::Backend;
    const auto& p=m_link.data;
    if (!p.traceLive)
        return p.traceBackend==Backend::CPU?2:p.traceBackend==Backend::Compute?6:1;
    if (p.traceBackend==Backend::Compute) return 7;
    for (int mode:{8,5,7})
        if (status.modes&(1u<<mode)) return mode;
    return 0;
}

void UpdateNativeTrace()
{
    using namespace CryPathTracing;
    const auto& p=m_link.data;
    const auto& t=p.trace;
    const unsigned serial=unsigned(m_link.seen);
    if (m_nativeTraceFailed==serial) return;
    if (m_tracer || m_liveTracer || m_traceTexture) StopTracing();

    PreviewStatus status{};
    gEnv->pRenderer->EF_Query(EFQ_GetPathTracingPreview,status);
    TraceHash settings;
    settings.Add(t.width);settings.Add(t.height);settings.Add(t.samples);settings.Add(t.bounces);
    settings.Add(t.exposure);settings.Add(p.traceLive);settings.Add(p.traceBackend);
    settings.Add(p.runtime.traceTextures);
    const auto scene=NativeTraceSceneSignature();
    const bool newStill=!p.traceLive && m_nativeTraceSerial!=serial;
    if (!m_nativeTraceMode || m_nativeTraceSettings!=settings.value)
    {
        StopNativeTrace();
        m_nativeTraceMode=SelectNativeTraceMode(status);
        if (!m_nativeTraceMode || !(status.modes&(1u<<m_nativeTraceMode)))
        {
            m_link.page->errors|=512;
            m_nativeTraceFailed=serial;
            m_nativeTraceMode=0;
            return;
        }
        // Remember every option we own, including the original viewport mode.
        TraceVariable("r_PathTracing",0);
        TraceVariable("r_PathTracingRuntimeStatus",1);
        TraceVariable("r_PathTracingCharacterMaterials",1);
        TraceVariable("r_PathTracingWidth",int(t.width));
        TraceVariable("r_PathTracingBounces",int(t.bounces));
        TraceVariable("r_PathTracingExposure",int(roundf(t.exposure*10.f)));
        TraceVariable("r_PathTracingSamples",int(t.samples));
        TraceVariable("r_PathTracingLiveSamples",int(min(4u,t.samples)));
        if(p.runtime.traceTextures)
        {
            TraceVariable("r_PathTracingLiveTextureLimit",int(p.runtime.traceTextures));
            TraceVariable("r_PathTracingSoftwareTextureLimit",int(p.runtime.traceTextures));
        }
        TraceVariable("r_PathTracingEnvSamples",0);
        TraceVariable("r_PathTracingDynamic",0);
        TraceVariable("r_PathTracingHybrid",1);
        TraceVariable("r_PathTracing",m_nativeTraceMode);
        RefreshNativeTrace();
        m_nativeTraceSettings=settings.value;
        m_nativeTraceScene=scene;
        CryLogAlways("[Studio] Native scene path tracing mode %d",m_nativeTraceMode);
    }
    else if (m_nativeTraceScene!=scene || newStill)
    {
        m_nativeTraceScene=scene;
        RefreshNativeTrace();
    }
    m_nativeTraceSerial=serial;
    if (m_frame<=m_nativeTraceStartFrame+2)
    {
        m_link.feedback()={4,serial,0};
        m_link.page->spare[0]=0;
        m_link.page->spare[1]=float(t.samples);
        return;
    }
    if (status.phase==PreviewPhase::Failed)
    {
        const int fallback=p.traceLive && p.traceBackend==Backend::Auto ?
            (m_nativeTraceMode==8 && (status.modes&(1u<<5))?5:
             m_nativeTraceMode!=7 && (status.modes&(1u<<7))?7:0) : 0;
        if (fallback)
        {
            m_nativeTraceMode=fallback;
            TraceVariable("r_PathTracing",fallback);
            RefreshNativeTrace();
            return;
        }
        m_link.page->errors|=512;
        m_nativeTraceFailed=serial;
        StopNativeTrace();
        return;
    }
    const unsigned device=status.device==8?3:status.device==5?4:status.device==7?6:status.device;
    const bool ready=p.traceLive?status.phase==PreviewPhase::Live && status.completed!=0:
                     status.phase==PreviewPhase::Sampling || status.phase==PreviewPhase::Complete;
    m_link.feedback()={4,serial,ready?device:0};
    m_link.page->spare[0]=float(ready?(p.traceLive?status.historyFrames:status.completed):0);
    m_link.page->spare[1]=float(t.samples);
    if (!p.traceLive && status.phase==PreviewPhase::Complete && status.completed==t.samples && m_nativeTraceStill!=serial)
    {
        // Record the composited renderer frame, with its actual scene and
        // post-processing, at the requested output extent.
        std::vector<uint32> rgba(size_t(t.width)*t.height);
        if (!gEnv->pRenderer->ReadFrameBuffer(rgba.data(),t.width,t.height,true,EReadTextureFormat::RGBA8))
        {
            m_link.page->errors|=512;
            return;
        }
        m_film.rgba.resize(rgba.size()*sizeof(uint32));
        memcpy(m_film.rgba.data(),rgba.data(),m_film.rgba.size());
        m_traceSerial=serial;
        if (!StoreFilm()) m_link.page->errors|=512;
        else m_nativeTraceStill=serial;
        m_film={};
    }
}
