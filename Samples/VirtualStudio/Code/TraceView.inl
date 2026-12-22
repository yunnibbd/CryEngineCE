// Adapter between VirtualStudio and the engine's optional native path tracer.
// All CryEngine handles, camera values and skin pointers are consumed here, on the main thread.
struct TraceReader
{
    FILE *fp = nullptr;
    size_t left = 0;
    explicit TraceReader(const char *filename)
    {
        fp = gEnv->pCryPak->FOpen(filename, "rb");
        if (fp)
            left = gEnv->pCryPak->FGetSize(fp);
    }
    ~TraceReader()
    {
        if (fp)
            gEnv->pCryPak->FClose(fp);
    }
    bool read(void *to, size_t n)
    {
        if (!fp || n > left)
            return false;
        left -= n;
        return !n || gEnv->pCryPak->FReadRaw(to, 1, n, fp) == n;
    }
    template <typename T> bool get(T &item)
    {
        return read(&item, sizeof(item));
    }
};
static CryPathTracing::Float3 Point(Vec3 v)
{
    return {v.x, v.y, v.z};
}
bool ReadSet(CryPathTracing::Scene &scene)
{
    using namespace CryPathTracing;
    TraceReader file("objects/studio/atelier.pt9");
    unsigned h[4];
    if (!file.get(h) || h[0] != 0x31525441 || h[1] > 128 || h[2] > 1000000 || h[3] > 2000000)
        return false;
    for (unsigned i = 0; i < h[1]; i++)
    {
        Material m;
        if (!file.get(m.albedo) || !file.get(m.emission) || !file.get(m.roughness) || !file.get(m.metal))
            return false;
        if (m.metal > 0)
            m.surface = Surface::Metal;
        scene.materials.push_back(m);
    }
    std::vector<Vec3> pos(h[2]);
    if (!file.read(pos.data(), pos.size() * sizeof(Vec3)))
        return false;
    for (unsigned i = 0; i < h[3]; i++)
    {
        CryPathTracing::Triangle t;
        if (!file.get(t) || t.material >= h[1])
            return false;
        for (auto j : t.i)
            if (j >= pos.size())
                return false;
        auto p = pos[t.i[0]];
        auto n = Point((pos[t.i[1]] - p).Cross(pos[t.i[2]] - p).GetNormalizedSafe(Vec3(0, 0, 1)));
        for (auto &j : t.i)
        {
            auto pt = Point(pos[j]);
            j = unsigned(scene.vertices.size());
            scene.vertices.push_back({pt, n, 0, 0});
        }
        scene.triangles.push_back(t);
    }
    return file.left == 0;
}

struct TracePart { size_t actor,page,offset; unsigned vertices; };
std::vector<TracePart> m_traceParts;

bool ReadPortrait(CryPathTracing::Scene &scene, const LiveRig &rig, const Parameters::Live &input,
                  const Matrix34 &transform,CryPathTracing::LiveGeometry* geometry=nullptr,size_t actor=0)
{
    using namespace CryPathTracing;
    unsigned base = unsigned(scene.materials.size());
    stack_string path;
    path.Format("objects/studio/imports/%.32s.pt9", input.profile.surface);
    TraceReader file(path.c_str());
    unsigned h[2];
    if (!file.get(h) || (h[0] != 0x3154414d && h[0] != 0x3254414d && h[0] != 0x3354414d && h[0] != 0x3454414d) ||
        h[1] != rig.dyes.size() || file.left > 768 * 1024 * 1024)
        return false;
    for (auto &tint : rig.dyes)
    {
        Material m;
        if (!file.get(m.surface) || !file.get(m.width) || !file.get(m.height) || !file.get(m.opacity) ||
            !file.get(m.cutoff) || !file.get(m.scattering) || m.width > 4096 || m.height > 4096)
            return false;
        // Material authoring may have converted a linear UNORM DDS to
        // an uncompressed crease atlas. Retain the source transfer function.
        stack_string original;
        original.Format("objects/studio/imports/%s_%u_diff.dds", input.key.c_str(),
                        unsigned(scene.materials.size()) - base);
        TraceReader raw(original.c_str());
        unsigned header[33];
        if (raw.get(header) && header[21] == 0x30315844)
            m.linearColour = header[32] == 71 || header[32] == 74 || header[32] == 77 || header[32] == 98;
        m.albedo = {tint.r, tint.g, tint.b};
        m.metal = tint.metal;
        m.roughness = tint.roughness;
        m.specular = tint.spec;
        m.emission = {tint.r * tint.glow, tint.g * tint.glow, tint.b * tint.glow};
        m.rgba.resize(size_t(m.width) * m.height * 4);
        if (!file.read(m.rgba.data(), m.rgba.size()))
            return false;
        if (h[0] != 0x3154414d)
        {
            uint32 enabled;
            auto& o=m.optics;
            if (h[0]!=0x3454414d && m.surface!=Surface::Skin)
                o=DefaultCharacterOptics(ResolveCharacterModel(m.surface,CharacterModel::Automatic));
            if(!file.get(enabled)||enabled>1||!file.get(o.scatteringDistance)||!file.get(o.ior)||!file.get(o.anisotropy)||
                !file.get(o.sheen)||!file.get(o.normalStrength)||!file.get(o.transmission)||!file.get(o.thickness))return false;
            o.enabled=enabled!=0;
            if (h[0]==0x3454414d)
            {
                uint32 ribbon;
                if (!file.get(o.model)||uint32(o.model)>uint32(CharacterModel::Eyelash)||
                    !file.get(ribbon)||ribbon>1||!file.get(o.azimuthRoughness)||!file.get(o.cuticleTilt)||
                    !file.get(o.absorption)||!file.get(o.fiberDiameter)||!file.get(o.fiberScatter)||
                    !file.get(o.sheenRoughness)||!file.get(o.coatWeight)||!file.get(o.coatRoughness)||
                    !file.get(o.innerIor)||!file.get(o.irisDepth)||!file.get(o.pupilScale)||!file.get(o.detailStrength)||
                    !file.get(o.outerIor))return false;
                o.strandRibbon=ribbon!=0;
            }
            const size_t mapCount=h[0]==0x3454414d?m.characterMaps.size():LegacyCharacterMapCount;
            for(size_t slot=0;slot<mapCount;++slot)
            {
                auto& map=m.characterMaps[slot];
                if(!file.get(map.width)||!file.get(map.height)||!file.get(map.channel)||map.width>4096||map.height>4096||
                    (!map.width!=!map.height)||!ValidCharacterMapChannel(static_cast<CharacterMapSlot>(slot),map.channel))return false;
                const size_t bytes=size_t(map.width)*map.height*4;
                if(bytes>file.left)return false;
                map.rgba.resize(bytes);
                if(!file.read(map.rgba.data(),map.rgba.size()))return false;
            }
        }
        scene.materials.emplace_back(std::move(m));
    }
    for (size_t pageIndex=0;pageIndex<rig.pages.size();++pageIndex)
    {
        const auto& page=rig.pages[pageIndex];
        if (rig.dyes[page.slot].show < .5f)
            continue;
        auto start = unsigned(scene.vertices.size());
        for (auto &corner : page.corners)
        {
            auto &v = rig.deformed[corner.index];
            scene.vertices.push_back({Point(transform.TransformPoint(v.p) - m_center),
                                      Point(transform.TransformVector(v.n).GetNormalizedSafe(Vec3(0, 0, 1))),
                                      corner.u, corner.v});
        }
        const auto &indices = page.topology;
        if (indices.empty())
            return false;
        for (size_t i = 0; i < indices.size(); i += 3)
            scene.triangles.push_back(
                {{start + indices[i], start + indices[i + 1], start + indices[i + 2]}, base + page.slot});
        if (geometry)
        {
            const unsigned offset=unsigned(geometry->palette.size());
            geometry->palette.insert(geometry->palette.end(),{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,0}});
            for (unsigned i=0;i<page.corners.size();++i)
            {
                const auto& v=scene.vertices[start+i];
                CryPathTracing::LiveVertex bind{};
                bind.position=v.position;bind.normal=v.normal;bind.palette=offset;bind.deformed=4+2*i;
                geometry->bind.push_back(bind);
                geometry->palette.push_back({v.position.x,v.position.y,v.position.z,v.u});
                geometry->palette.push_back({v.normal.x,v.normal.y,v.normal.z,v.v});
            }
            const unsigned count=unsigned(page.corners.size());
            geometry->parts.push_back({unsigned(indices.size()/3),count,4+2*count});
            m_traceParts.push_back({actor,pageIndex,offset,count});
        }
    }
    return file.left == 0;
}

std::unique_ptr<CryPathTracing::IPathTracer> m_tracer;
std::unique_ptr<CryPathTracing::IRealtimePathTracer> m_liveTracer;
CryPathTracing::LiveGeometry m_traceGeometry;
std::vector<CryPathTracing::AreaLight> m_traceLights;
uint64 m_traceSignature=0;
unsigned m_liveTraceDevice=0;
unsigned m_liveTraceFailedSerial=0;
CryPathTracing::Image m_film;
unsigned m_traceSerial = 0, m_traceTexture = 0;
void StopTracing()
{
    if (m_tracer)
        m_tracer.reset();
    m_liveTracer.reset();
    m_traceParts.clear();
    m_traceGeometry={};
    m_traceLights.clear();
    m_traceSignature=0;
    if (m_traceTexture && gEnv->pRenderer)
    {
        gEnv->pRenderer->FlushRTCommands(true, true, true);
        gEnv->pRenderer->RemoveTexture(m_traceTexture);
    }
    m_film = {};
    m_traceTexture = 0;
}
CryPathTracing::Camera TraceCamera() const
{
    using namespace CryPathTracing;
    const auto& p=m_link.data;
    Quat rotation = Quat::CreateRotationZ(DEG2RAD(p.yaw)) * Quat::CreateRotationX(DEG2RAD(-p.pitch));
    return {Point(Vec3(p.x,p.y,p.z)+rotation*Vec3(0,-p.distance,0)),Point(rotation*Vec3(1,0,0)),
            Point(rotation*Vec3(0,1,0)),Point(rotation*Vec3(0,0,1)),p.fov};
}

std::vector<CryPathTracing::AreaLight> TraceLights()
{
    using namespace CryPathTracing;
    auto& p=m_link.data;
    std::vector<AreaLight> lights;
    for (unsigned j = 0; j < 4; ++j)
    {
        auto &l = p.lights[j];
        if (l.enabled < .5f || l.level <= 0)
            continue;
        const float radius[] = {.71f, .95f, .48f, .33f};
        lights.push_back(
            {{l.x, l.y, l.z}, Point(Vec3(l.r, l.g, l.b) * (l.level * StudioGain() * 2.75f)), radius[j]});
    }
    // Cove lights illuminate the architecture. They belong to Atelier alone.
    for (float x : {-2.55f, 2.55f})
        lights.push_back({{x, 2.16f, 3.38f}, {4.4f, 3.48f, 2.49f}, .64f});
    return lights;
}

bool BuildTraceScene(CryPathTracing::Scene& shot,CryPathTracing::LiveGeometry* geometry=nullptr)
{
    using namespace CryPathTracing;
    auto& p=m_link.data;
    if (!ReadSet(shot)) return false;
    shot.camera=TraceCamera();shot.sky={.145f,.164f,.195f};shot.lights=TraceLights();
    if (geometry) geometry->staticTriangles=unsigned(shot.triangles.size());
    for (size_t i = 0; i < m_actors.size(); ++i)
    {
        if (p.actors[i].visible < .5f)
            continue;
        const auto iter = m_live.find(int(i));
        auto *e = gEnv->pEntitySystem->GetEntity(m_actors[i].id);
        if (!e || iter == m_live.end() || !p.live[i].profile.surface[0] ||
            !ReadPortrait(shot,iter->second,p.live[i],e->GetWorldTM(),geometry,i))
            return false;
    }
    return true;
}

bool BeginTracing()
{
    using namespace CryPathTracing;
    auto& p=m_link.data;
    Scene shot;
    if (!BuildTraceScene(shot)) return false;
    CryLogAlways("[PathTracing] Engine snapshot %u triangles, %u materials, %u emitters, %u x %u x %u samples",
                 unsigned(shot.triangles.size()), unsigned(shot.materials.size()), unsigned(shot.lights.size()),
                 p.trace.width, p.trace.height, p.trace.samples);
    m_tracer = CreatePathTracer(p.traceBackend);
    return m_tracer->Start(std::move(shot), p.trace);
}

uint64 TraceSignature() const
{
    const auto& p=m_link.data;
    uint64 hash=1469598103934665603ull;
    auto add=[&](const void* data,size_t size)
    {
        const auto* b=static_cast<const uint8*>(data);
        for (size_t i=0;i<size;++i) hash=(hash^b[i])*1099511628211ull;
    };
    const auto& t=p.trace;
    add(&t.width,sizeof(t.width));add(&t.height,sizeof(t.height));add(&t.samples,sizeof(t.samples));
    add(&t.bounces,sizeof(t.bounces));add(&t.exposure,sizeof(t.exposure));add(&p.traceBackend,sizeof(p.traceBackend));
    for (size_t i=0;i<p.actors.size();++i)
    {
        const bool visible=p.actors[i].visible>=.5f;
        add(&visible,sizeof(visible));
        if (!visible) continue;
        const auto& actor=p.live[i];
        add(actor.key.c_str(),actor.key.length());add(actor.profile.surface,sizeof(actor.profile.surface));
        auto rig=m_live.find(int(i));
        if (rig==m_live.end()) continue;
        const auto& r=rig->second;
        add(r.dyes.data(),r.dyes.size()*sizeof(r.dyes[0]));
        for (const auto& page:r.pages)
        {
            const size_t sizes[]={page.corners.size(),page.topology.size(),page.slot};
            add(sizes,sizeof(sizes));
        }
    }
    return hash;
}

bool BeginLiveTrace(uint64 signature)
{
    using namespace CryPathTracing;
    Scene shot;
    if (!BuildTraceScene(shot,&m_traceGeometry)) return false;
    const auto& p=m_link.data;
    const auto support=ProbePathTracingDevices();
    auto open=[&](std::unique_ptr<IRealtimePathTracer> candidate,unsigned device,bool dynamicLights)
    {
        if (!candidate) return false;
        m_traceGeometry.dynamicLights=dynamicLights;
        if (!candidate->Open(shot,m_traceGeometry,p.trace)) return false;
        m_liveTracer=std::move(candidate);m_liveTraceDevice=device;
        m_traceLights=shot.lights;m_traceSignature=signature;
        CryLogAlways("[PathTracing] Studio live mode %u, %u deforming parts",device,unsigned(m_traceParts.size()));
        return true;
    };
    if (p.traceBackend==Backend::Auto)
    {
        if (support.dxr && open(CreateDxrRealtimePathTracer(),3,true)) return true;
        if (support.vulkan && open(CreateRealtimePathTracer(),4,true)) return true;
    }
    if (support.compute && open(CreateComputeRealtimePathTracer(),6,false)) return true;
    if (support.d3d12Compute && open(CreateD3D12ComputeRealtimePathTracer(),6,true)) return true;
    return support.vulkanCompute && open(CreateVulkanComputeRealtimePathTracer(),6,true);
}

bool UpdateLiveTrace()
{
    using namespace CryPathTracing;
    const uint64 signature=TraceSignature();
    if (!m_liveTracer || m_traceSignature!=signature)
    {
        StopTracing();
        if (!BeginLiveTrace(signature)) return false;
    }
    auto lights=TraceLights();
    if (lights.size()!=m_traceLights.size() ||
        (lights.size() && memcmp(lights.data(),m_traceLights.data(),lights.size()*sizeof(AreaLight))))
    {
        if (!m_liveTracer->SetLights(lights,false))
        {
            StopTracing();
            if (!BeginLiveTrace(signature)) return false;
        }
        m_traceLights=std::move(lights);
    }
    for (const auto& part:m_traceParts)
    {
        const auto it=m_live.find(int(part.actor));
        auto* entity=gEnv->pEntitySystem->GetEntity(m_actors[part.actor].id);
        if (it==m_live.end() || !entity || part.page>=it->second.pages.size()) return false;
        const auto& rig=it->second;
        const auto& page=rig.pages[part.page];
        if (page.corners.size()!=part.vertices) return false;
        const Matrix34 transform=entity->GetWorldTM();
        auto* output=m_traceGeometry.palette.data()+part.offset+4;
        for (const auto& c:page.corners)
        {
            const auto& v=rig.deformed[c.index];
            const Vec3 p=transform.TransformPoint(v.p)-m_center;
            const Vec3 n=transform.TransformVector(v.n).GetNormalizedSafe(Vec3(0,0,1));
            *output++={p.x,p.y,p.z,c.u};*output++={n.x,n.y,n.z,c.v};
        }
    }
    const auto* pixels=m_liveTracer->RenderMapped(TraceCamera(),m_traceGeometry.palette,true);
    if (!pixels) return false;
    const auto& t=m_link.data.trace;
    auto* renderer=gEnv->pRenderer;
    // The renderer's upload API predates const-correct source spans.
    // Flush before the live session can reuse this borrowed frame.
    auto* upload=const_cast<uint8_t*>(pixels);
    if (!m_traceTexture)
        m_traceTexture=renderer->UploadToVideoMemory(upload,t.width,t.height,eTF_R8G8B8A8,eTF_R8G8B8A8,1,false);
    else renderer->UpdateTextureInVideoMemory(m_traceTexture,upload,0,0,t.width,t.height,eTF_R8G8B8A8);
    renderer->FlushRTCommands(true,true,true);
    const auto& stats=m_liveTracer->Stats();
    m_link.feedback()={4,unsigned(m_link.seen),m_liveTraceDevice};
    m_link.page->spare[0]=float(stats.history);m_link.page->spare[1]=float(t.samples);
    m_traceSerial=unsigned(m_link.seen);
    if (m_traceTexture) IRenderAuxImage::Draw2dImage(0,0,800,600,m_traceTexture);
    return m_traceTexture!=0;
}

bool StoreFilm()
{
    auto &t = m_link.data.trace;
    char dir[MAX_PATH];
    auto len = GetTempPathA(MAX_PATH, dir);
    if (!len || len >= MAX_PATH)
        return false;
    stack_string file;
    file.Format("%sCryPath_%lu_%u.bmp", dir, GetCurrentProcessId(), m_traceSerial);
    BITMAPFILEHEADER head = {};
    BITMAPINFOHEADER info = {};
    info.biSize = sizeof(info);
    info.biWidth = t.width;
    info.biHeight = -LONG(t.height);
    info.biPlanes = 1;
    info.biBitCount = 32;
    info.biSizeImage = t.width * t.height * 4;
    head.bfType = 0x4D42;
    head.bfOffBits = sizeof(head) + sizeof(info);
    head.bfSize = head.bfOffBits + info.biSizeImage;
    auto pixels = m_film.rgba;
    for (size_t i = 0; i < pixels.size(); i += 4)
        std::swap(pixels[i], pixels[i + 2]);
    HANDLE h = CreateFileA(file.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    DWORD written = 0;
    auto write = [&](const void *p, DWORD n) { return WriteFile(h, p, n, &written, nullptr) && written == n; };
    bool ok = write(&head, sizeof(head)) && write(&info, sizeof(info)) && write(pixels.data(), info.biSizeImage);
    CloseHandle(h);
    return ok;
}

void TraceView()
{
    const auto &t = m_link.data.trace;
    if (t.samples && m_link.data.traceNative)
    {
        UpdateNativeTrace();
        return;
    }
    if (m_nativeTraceMode) StopNativeTrace();
    if (t.samples && m_link.data.traceLive)
    {
        if (m_liveTraceFailedSerial==unsigned(m_link.seen)) return;
        if (!UpdateLiveTrace())
        {
            m_link.page->errors|=512;
            StopTracing();
            m_liveTraceFailedSerial=unsigned(m_link.seen);
        }
        else m_liveTraceFailedSerial=0;
        return;
    }
    if (m_traceSerial != unsigned(m_link.seen))
    {
        StopTracing();
        m_traceSerial = m_link.seen;
        if (t.samples)
            m_link.page->spare[0] = m_link.page->spare[1] = 0;
        if (t.samples && !BeginTracing())
        {
            m_link.page->errors |= 512;
            StopTracing();
            return;
        }
    }
    if (!m_tracer)
        return;
    const unsigned previous = m_film.samples;
    if (!m_tracer->Poll(m_film))
    {
        m_link.page->errors |= 512;
        StopTracing();
        return;
    }
    if (m_film.samples != previous && m_film.samples)
    {
        using CryPathTracing::Device;
        const auto device = m_tracer->GetDevice();
        const unsigned mode = device==Device::Compute ? 6 : device==Device::Vulkan ? 4 :
                              device==Device::DXR ? 3 : device==Device::CPU ? 2 : 0;
        m_link.feedback() = {4,m_traceSerial,mode};
        if (!previous) CryLogAlways("[PathTracing] Studio output mode %u",mode);
        auto *r = gEnv->pRenderer;
        if (!m_traceTexture)
            m_traceTexture =
                r->UploadToVideoMemory(m_film.rgba.data(), t.width, t.height, eTF_R8G8B8A8, eTF_R8G8B8A8, 1, false);
        else
            r->UpdateTextureInVideoMemory(m_traceTexture, m_film.rgba.data(), 0, 0, t.width, t.height,
                                          eTF_R8G8B8A8);
        // The backend may defer creation and updates to its own thread.
        // Finish consuming this immutable pass before polling the next one.
        r->FlushRTCommands(true, true, true);
        CryLogAlways("[PathTracing] %u/%u", m_film.samples, t.samples);
        if (m_film.samples == t.samples && !StoreFilm())
            m_link.page->errors |= 512;
    }
    m_link.page->spare[0] = float(m_film.samples);
    m_link.page->spare[1] = float(t.samples);
    if (m_traceTexture)
        IRenderAuxImage::Draw2dImage(0, 0, 800, 600, m_traceTexture);
}
