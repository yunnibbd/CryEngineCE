// Private D3D11 compute session. All mesh data, refit lists, reservoirs
// and history survive camera motion. Only palette deltas and the active
// camera are sent to the device. The returned film lives until SubmitFrame.
class ComputeLive final : public IRealtimePathTracer
{
    struct alignas(16) Constants
    {
        GpuData::Constants view;
        U frame, flags, dynamicBase, dynamicCount;
        float sun, radius, local, indirect;
        U traceOptions, firstNode, nodeCount, firstLine;
        U dirty[4];
    } k{};
    struct Previous
    {
        Float3 eye; float scale;
        Float3 forward; U width;
        Float3 right; U height;
        Float3 up; U samples;
        Float4 filter;
    } previous{};
    static_assert(sizeof(Constants)==160 && sizeof(Previous)==80 && sizeof(LiveVertex)==60);
    Compute gpu;
    LiveResolution resolution;
    LiveStats stats;
    LiveEnvironment lighting;
    Scene environment;
    Settings capacity;
    std::vector<LiveGeometry::Part> parts;
    std::vector<Float4> pose;
    std::vector<U> ends;
    std::vector<uint8_t> film;
    static constexpr U MaxLights = 16;
    ComPtr<ID3D11Buffer> poseBuffer, previousBuffer, lightBuffer;
    ComPtr<ID3D11Buffer> historyBuffer, counterReadback;
    ComPtr<ID3D11ComputeShader> skin, refit, spatial, detail, exportFilm;
    ID3D11Texture2D* destination = nullptr;
    struct SharedTexture
    {
        ComPtr<ID3D11Device> consumer;
        ComPtr<ID3D11Texture2D> source;
        ComPtr<ID3D11UnorderedAccessView> write;
        ComPtr<IDXGIKeyedMutex> producerKey, consumerKey;
        U width=0, height=0;
    } shared;
    bool shareFailed = false;
    ComPtr<ID3D11Query> afterGeometry, afterRays, afterResolve;
    std::array<ComPtr<ID3D11UnorderedAccessView>,8> writes;
    ComPtr<ID3D11ShaderResourceView> tracePrimitives, traceVertices;
    ComPtr<ID3D11UnorderedAccessView> updatedTriangles;
    bool attempted = false, valid = false, pending = false, filtered = false;
    bool sun = false, dynamicLights = false, lightsChanged = false, resetHistory = true, timing = false;
    std::atomic<bool> stop{false};

    // The two devices may run on different adapters. Keep the original packed
    // buffer intact for immediate fallback if an import or a fence fails.
    bool Share(ID3D11Texture2D& target)
    {
        D3D11_TEXTURE2D_DESC d{};
        target.GetDesc(&d);
        if (d.Width!=stats.width || d.Height!=stats.height || d.MipLevels!=1 || d.ArraySize!=1 ||
            d.SampleDesc.Count!=1 || d.Usage!=D3D11_USAGE_DEFAULT ||
            (stats.linearFilm ? (d.Format!=DXGI_FORMAT_R16G16B16A16_FLOAT && d.Format!=DXGI_FORMAT_R16G16B16A16_TYPELESS) :
             (d.Format!=DXGI_FORMAT_R8G8B8A8_UNORM && d.Format!=DXGI_FORMAT_R8G8B8A8_TYPELESS &&
              d.Format!=DXGI_FORMAT_R8G8B8A8_UNORM_SRGB))) return false;
        ComPtr<ID3D11Device> consumer;
        target.GetDevice(&consumer);
        if (shared.width!=d.Width || shared.height!=d.Height || shared.consumer.Get()!=consumer.Get())
        {
            SharedTexture next;
            next.consumer = consumer;
            next.width = d.Width;
            next.height = d.Height;
            d.Format = stats.linearFilm ? DXGI_FORMAT_R16G16B16A16_FLOAT : DXGI_FORMAT_R8G8B8A8_UNORM;
            d.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_RENDER_TARGET;
            d.MiscFlags = D3D11_RESOURCE_MISC_SHARED_KEYEDMUTEX;
            ComPtr<ID3D11Texture2D> producer;
            ComPtr<IDXGIResource> resource;
            HANDLE handle = nullptr;
            const BYTE* code=stats.linearFilm ? g_ComputeFilmHDR : g_ComputeFilm;
            const size_t codeSize=stats.linearFilm ? sizeof(g_ComputeFilmHDR) : sizeof(g_ComputeFilm);
            if ((!exportFilm && FAILED(gpu.dev->CreateComputeShader(code,codeSize,nullptr,&exportFilm))) ||
                FAILED(gpu.dev->CreateTexture2D(&d,nullptr,&producer)) ||
                FAILED(gpu.dev->CreateUnorderedAccessView(producer.Get(),nullptr,&next.write)) ||
                FAILED(producer.As(&resource)) || FAILED(resource->GetSharedHandle(&handle)) ||
                FAILED(consumer->OpenSharedResource(handle,IID_PPV_ARGS(&next.source))) ||
                FAILED(producer.As(&next.producerKey)) || FAILED(next.source.As(&next.consumerKey))) return false;
            shared = std::move(next);
        }
        if (shared.producerKey->AcquireSync(0,1000)!=S_OK) return false;
        gpu.ctx->CSSetUnorderedAccessViews(7,1,shared.write.GetAddressOf(),nullptr);
        gpu.ctx->CSSetShader(exportFilm.Get(),nullptr,0);
        gpu.ctx->Dispatch((stats.width+7)/8,(stats.height+7)/8,1);
        gpu.ctx->CSSetUnorderedAccessViews(7,1,writes[7].GetAddressOf(),nullptr);
        return shared.producerKey->ReleaseSync(1)==S_OK;
    }
    bool CopyShared(ID3D11Texture2D& target)
    {
        if (shared.consumerKey->AcquireSync(1,5000)!=S_OK) return false;
        ComPtr<ID3D11DeviceContext> graphics;
        shared.consumer->GetImmediateContext(&graphics);
        graphics->CopyResource(&target,shared.source.Get());
        graphics->Flush();
        return shared.consumerKey->ReleaseSync(0)==S_OK;
    }
    void Input(U slot, ComPtr<ID3D11Buffer>& buffer, size_t bytes, U stride)
    {
        buffer = gpu.Buffer(bytes,stride,D3D11_BIND_SHADER_RESOURCE);
        Check(gpu.dev->CreateShaderResourceView(buffer.Get(),nullptr,&gpu.inputs[slot]));
        gpu.ctx->CSSetShaderResources(slot,1,gpu.inputs[slot].GetAddressOf());
    }
    ComPtr<ID3D11Buffer> Output(U slot, size_t count, U stride, const void* data=nullptr)
    {
        const U bind = D3D11_BIND_UNORDERED_ACCESS | (slot==0 ? D3D11_BIND_SHADER_RESOURCE : 0);
        auto buffer = gpu.Buffer(std::max<size_t>(count,1)*stride,stride,bind,data);
        if (slot==0) Check(gpu.dev->CreateShaderResourceView(buffer.Get(),nullptr,&traceVertices));
        Check(gpu.dev->CreateUnorderedAccessView(buffer.Get(),nullptr,&writes[slot]));
        gpu.ctx->CSSetUnorderedAccessViews(slot,1,writes[slot].GetAddressOf(),nullptr);
        return buffer;
    }
    void Dispatch(ID3D11ComputeShader* shader, U x, U y)
    {
        gpu.ctx->UpdateSubresource(gpu.params.Get(),0,nullptr,&k,0,0);
        gpu.ctx->CSSetShader(shader,nullptr,0);
        gpu.ctx->Dispatch(x,y,1);
    }
    void Linear(ID3D11ComputeShader* shader, U count)
    {
        Dispatch(shader,(std::min(count,65536u)+127)/128,(count+65535)/65536);
    }
    void Trace(ID3D11ComputeShader* shader)
    {
        // Bound individual dispatches on low-end adapters. A strip starts on
        // a complete workgroup boundary and uses full-image pixel indices.
        const U strip = stats.width>1024 ? 8 : 16;
        for (U row=0;row<stats.height;row+=strip)
        {
            k.firstLine = row;
            Dispatch(shader,(stats.width+7)/8,(std::min(strip,stats.height-row)+3)/4);
            if (row%64==0) gpu.ctx->Flush();
        }
        k.firstLine = 0;
    }
    bool Partition(const Scene& scene, const LiveGeometry& live)
    {
        parts = live.parts;
        pose = live.palette;
        k.dynamicBase = U(scene.vertices.size()-live.bind.size());
        k.dynamicCount = U(live.bind.size());
        if (parts.empty() && k.dynamicCount)
            parts.push_back({U(scene.triangles.size())-live.staticTriangles,k.dynamicCount,U(pose.size())});
        U t = 0, v = 0, p = 0;
        for (;t<live.staticTriangles;++t)
            for (U index : scene.triangles[t].i) if (index>=k.dynamicBase) return false;
        for (auto part : parts)
        {
            if (!part.triangles || !part.vertices || !part.vectors || part.triangles>scene.triangles.size()-t ||
                part.vertices>k.dynamicCount-v || part.vectors>pose.size()-p) return false;
            for (U i=t;i<t+part.triangles;++i)
                for (U index : scene.triangles[i].i)
                    if (index-(k.dynamicBase+v)>=part.vertices) return false;
            for (U i=v;i<v+part.vertices;++i)
            {
                const auto& b = live.bind[i];
                const size_t end = p+part.vectors;
                if (b.palette<p || (b.deformed && (b.deformed<4 || b.deformed>part.vectors-2)) ||
                    size_t(b.palette)+b.Vectors()>end) return false;
            }
            t += part.triangles;
            v += part.vertices;
            p += part.vectors;
        }
        stats.parts = U(parts.size());
        return t==scene.triangles.size() && v==k.dynamicCount && p==pose.size();
    }
    void Prepare(const Scene& scene, const LiveGeometry& live, LiveTree& tree)
    {
        auto kernel = [&](const BYTE* code, size_t bytes, ComPtr<ID3D11ComputeShader>& cs)
        {
            Check(gpu.dev->CreateComputeShader(code,bytes,nullptr,&cs));
        };
#define LIVE_KERNEL(name,dst) kernel(g_Compute##name,sizeof(g_Compute##name),dst)
        LIVE_KERNEL(Skin,skin);
        LIVE_KERNEL(Refit,refit);
        LIVE_KERNEL(LiveTrace,gpu.trace);
        LIVE_KERNEL(LiveSpatial,spatial);
        LIVE_KERNEL(Resolve,gpu.resolve);
        LIVE_KERNEL(Detail,detail);
#undef LIVE_KERNEL
        GpuData::Packed packed;
        if (!packed.Pack(scene)) throw E_INVALIDARG;
        const size_t n = size_t(capacity.width)*capacity.height;
        stats.restirGI = live.restirGI && capacity.bounces>1;
        stats.lightReservoirs = (dynamicLights || scene.lights.size()>1) && scene.lights.size()<=MaxLights && capacity.bounces>1;
        // A replacement can coexist with the foreground producer. Include
        // both history banks and the staging film before committing VRAM.
        const size_t bytes = tree.nodes.size()*sizeof(ComputeNode) + tree.schedule.size()*sizeof(LiveTree::Job) +
            tree.order.size()*(sizeof(U)+sizeof(SoftwareFace)+sizeof(Triangle)) +
            live.bind.size()*(sizeof(LiveVertex)+16) + scene.vertices.size()*sizeof(Vertex) +
            live.palette.size()*sizeof(Float4) + packed.pixels.size()*4 +
            scene.materials.size()*sizeof(GpuData::GpuMaterial) + (dynamicLights ? MaxLights : scene.lights.size())*sizeof(AreaLight) +
            n*(140 + (stats.restirGI?128:0) + (stats.lightReservoirs?32:0));
        stats.linearFilm=live.linearFilm;
        stats.workingBytes = bytes + (stats.linearFilm ? n*8 : 0);
        ComPtr<IDXGIAdapter3> monitor;
        DXGI_QUERY_VIDEO_MEMORY_INFO memory{};
        if (SUCCEEDED(gpu.adapter.As(&monitor)) &&
            SUCCEEDED(monitor->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&memory)) &&
            memory.Budget && (memory.CurrentUsage>=memory.Budget || stats.workingBytes>memory.Budget-memory.CurrentUsage))
            throw E_OUTOFMEMORY;
        k.traceOptions = (capacity.samples==1?4u:0u) | (!dynamicLights && scene.lights.size()==1?8u:0u) |
                         (stats.lightReservoirs?16u:0u) | (stats.restirGI?32u:0u) |
                         (GpuData::HasOpticalShadows(scene)?128u:0u);
        gpu.Input(0,tree.order);
        gpu.Input(1,scene.triangles);
        gpu.Input(2,packed.materials);
        gpu.Input(3,packed.pixels);
        if (dynamicLights)
        {
            Input(4,lightBuffer,MaxLights*sizeof(AreaLight),sizeof(AreaLight));
            std::array<AreaLight,MaxLights> storage{};
            std::copy(scene.lights.begin(),scene.lights.end(),storage.begin());
            gpu.ctx->UpdateSubresource(lightBuffer.Get(),0,nullptr,storage.data(),0,0);
        }
        else gpu.Input(4,scene.lights);
        Input(5,previousBuffer,sizeof(Previous),sizeof(Previous));
        gpu.Input(6,live.bind);
        Input(7,poseBuffer,std::max<size_t>(pose.size(),1)*16,16);
        gpu.Input(8,tree.schedule);
        ends = std::move(tree.levelEnds);
        Output(0,scene.vertices.size(),sizeof(Vertex),scene.vertices.data());
        historyBuffer = Output(1,k.dynamicCount + n*((stats.lightReservoirs?2:0)+(stats.restirGI?8:0))+1,16);
        counterReadback = gpu.Buffer(16,0,0);
        for (U i=2;i<=4;++i) Output(i,n,16);
        Output(5,n*2,40);
        gpu.output = Output(6,n*(stats.linearFilm ? 2 : 1),4);
        Output(7,tree.nodes.size(),sizeof(ComputeNode),tree.nodes.data());
        auto primitives = gpu.Buffer(tree.order.size()*sizeof(SoftwareFace),sizeof(SoftwareFace),
            D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS);
        Check(gpu.dev->CreateShaderResourceView(primitives.Get(),nullptr,&tracePrimitives));
        Check(gpu.dev->CreateUnorderedAccessView(primitives.Get(),nullptr,&updatedTriangles));
        gpu.readback = gpu.Buffer(n*(stats.linearFilm ? 8 : 4),0,0);
        gpu.params = gpu.Buffer(sizeof(k),0,D3D11_BIND_CONSTANT_BUFFER);
        gpu.ctx->CSSetConstantBuffers(0,1,gpu.params.GetAddressOf());
        timing = gpu.Query(D3D11_QUERY_TIMESTAMP_DISJOINT,gpu.disjoint) &&
                 gpu.Query(D3D11_QUERY_TIMESTAMP,gpu.begin) &&
                 gpu.Query(D3D11_QUERY_TIMESTAMP,afterGeometry) &&
                 gpu.Query(D3D11_QUERY_TIMESTAMP,afterRays) &&
                 gpu.Query(D3D11_QUERY_TIMESTAMP,afterResolve) &&
                 gpu.Query(D3D11_QUERY_TIMESTAMP,gpu.end);
        stats.builds = 1;
    }

    bool PoseChanged(const std::vector<Float4>& next, U offset, U count) const
    {
        if (!stats.frame) return true;
        if (!std::memcmp(pose.data()+offset,next.data()+offset,count*sizeof(Float4))) return false;
        // Compare against the last upload, so sub-threshold deltas accumulate.
        for (U i=offset;i<offset+count;++i)
        {
            const auto& a=pose[i]; const auto& b=next[i];
            if (std::abs(a.x-b.x)>1.e-5f || std::abs(a.y-b.y)>1.e-5f ||
                std::abs(a.z-b.z)>1.e-5f || std::abs(a.w-b.w)>1.e-5f) return true;
        }
        return false;
    }

    void Update(const std::vector<Float4>& next)
    {
        stats.paletteBytes = stats.dirtyParts = stats.skinnedVertices = stats.updatedTriangles = 0;
        std::fill_n(k.dirty,4,0u);
        U v = 0, p = 0;
        for (U i=0;i<parts.size();++i)
        {
            const auto& part = parts[i];
            const U bytes = part.vectors*16;
            if (PoseChanged(next,p,part.vectors))
            {
                k.dirty[i>>5] |= 1u<<(i&31);
                ++stats.dirtyParts;
                stats.paletteBytes += bytes;
                stats.updatedTriangles += part.triangles;
                stats.skinnedVertices += part.vertices;
                std::copy_n(next.data()+p,part.vectors,pose.data()+p);
                D3D11_BOX range{p*16,0,0,p*16+bytes,1,1};
                gpu.ctx->UpdateSubresource(poseBuffer.Get(),0,&range,pose.data()+p,0,0);
                k.view.firstRow = v;
                k.dynamicCount = part.vertices;
                Linear(skin.Get(),part.vertices);
            }
            p += part.vectors;
            v += part.vertices;
        }
        if (stats.frame && !stats.dirtyParts) return;
        k.dynamicCount = v;
        k.view.firstRow = 0;
        k.firstNode = 0;
        for (U end : ends)
        {
            k.nodeCount = end-k.firstNode;
            Linear(refit.Get(),k.nodeCount);
            k.firstNode = end;
        }
        if (stats.dirtyParts) ++stats.refits;
    }

public:
    bool Open(const Scene& scene, const LiveGeometry& live, const Settings& s, const uint8_t* uuid, ISharedFilm* shared) override
    {
        if (attempted || uuid || shared || !s.width || !s.height || s.width>4096 || s.height>4096 ||
            !s.samples || s.samples>4 || !s.bounces || s.bounces>8 || scene.vertices.empty() ||
            scene.triangles.empty() || scene.triangles.size()>12000000 || scene.vertices.size()>12000000 ||
            live.staticTriangles>scene.triangles.size() || live.bind.size()>scene.vertices.size() ||
            live.palette.size()>0x7fffffffu/16 || live.parts.size()>128 ||
            (live.dynamicLights && scene.lights.size()>MaxLights)) return false;
        for (const auto& m : scene.materials)
            if (m.width>16384 || m.height>16384 || (!m.width!=!m.height) || m.rgba.size()!=size_t(m.width)*m.height*4)
                return false;
        attempted = true;
        try
        {
            ComputeStats info;
            if (!gpu.Open(info,true) || !Partition(scene,live)) return false;
            std::copy_n(info.adapter,std::min(sizeof(info.adapter),sizeof(stats.device.adapter)-1),stats.device.adapter);
            stats.device.vendor = info.vendor;
            stats.device.device = info.device;
            capacity = s;
            environment.sky = scene.sky;
            environment.lights = scene.lights;
            sun = live.hasSun;
            dynamicLights = live.dynamicLights;
            LiveTree tree;
            if (!BuildLiveTree(scene,live,tree)) return false;
            Prepare(scene,live,tree);
            valid = true;
            return true;
        }
        catch (HRESULT e) { stats.device.result = e; }
        catch (...) { stats.device.result = E_FAIL; }
        return false;
    }
    void Configure(const LiveOptions& options) override
    {
        resetHistory |= options.refineStill!=resolution.options.refineStill || options.spatialGI!=resolution.options.spatialGI;
        resolution.options = options;
    }
    void SetEnvironment(const LiveEnvironment& values) override
    {
        auto adjusted = values;
        adjusted.Visit([](float& f, float low, float high, const char*, const char*)
        {
            f = std::isfinite(f) ? std::clamp(f,low,high) : low;
        });
        resetHistory |= std::memcmp(&lighting,&adjusted,sizeof(adjusted))!=0;
        lighting = adjusted;
    }
    bool SetLights(const std::vector<AreaLight>& lights,bool hasSun) override
    {
        if (!valid || pending || !dynamicLights || lights.size()>MaxLights || (hasSun && lights.empty())) return false;
        const bool changed=sun!=hasSun || lights.size()!=environment.lights.size() ||
            (!lights.empty() && std::memcmp(lights.data(),environment.lights.data(),lights.size()*sizeof(AreaLight)));
        if (!changed) return true;
        std::array<AreaLight,MaxLights> storage{};
        std::copy(lights.begin(),lights.end(),storage.begin());
        gpu.ctx->UpdateSubresource(lightBuffer.Get(),0,nullptr,storage.data(),0,0);
        lightsChanged=true;
        // Match the hardware live path. A moving local emitter invalidates
        // light reservoirs but retains reprojected, luminance-clamped history.
        resetHistory|=sun!=hasSun || (hasSun && (environment.lights.empty() ||
            std::memcmp(lights.data(),environment.lights.data(),sizeof(AreaLight))!=0));
        sun=hasSun;
        environment.lights=lights;
        return true;
    }
    bool SubmitFrame(const Camera& camera, const std::vector<Float4>& next, bool denoise) override
    {
        if (!valid || pending || next.size()!=pose.size()) return false;
        const bool resized = resolution.Update(capacity,stats);
        Settings active = capacity;
        active.width = stats.width;
        active.height = stats.height;
        environment.camera = camera;
        k.view = GpuData::MakeConstants(environment,active);
        k.view.gain *= std::exp2(lighting.exposure);
        k.view.sky.x *= lighting.sky;
        k.view.sky.y *= lighting.sky;
        k.view.sky.z *= lighting.sky;
        k.view.pass = active.samples;
        k.sun = sun ? lighting.sun : lighting.local;
        k.radius = sun ? lighting.sunRadius : 1.f;
        k.local = lighting.local;
        k.indirect = lighting.indirect;
        k.frame = stats.frame;
        if (timing) { gpu.ctx->Begin(gpu.disjoint.Get()); gpu.ctx->End(gpu.begin.Get()); }
        ID3D11ShaderResourceView* unbind[2]{};
        gpu.ctx->CSSetShaderResources(9,2,unbind);
        gpu.ctx->CSSetUnorderedAccessViews(0,1,writes[0].GetAddressOf(),nullptr);
        gpu.ctx->CSSetUnorderedAccessViews(6,1,updatedTriangles.GetAddressOf(),nullptr);
        Update(next);
        ID3D11UnorderedAccessView* none = nullptr;
        gpu.ctx->CSSetUnorderedAccessViews(0,1,&none,nullptr);
        gpu.ctx->CSSetUnorderedAccessViews(6,1,writes[6].GetAddressOf(),nullptr);
        gpu.ctx->CSSetShaderResources(9,1,tracePrimitives.GetAddressOf());
        gpu.ctx->CSSetShaderResources(10,1,traceVertices.GetAddressOf());
        if (timing) gpu.ctx->End(afterGeometry.Get());
        const auto& a = previous.forward;
        const auto& b = camera.forward;
        const float dx = previous.eye.x-camera.eye.x, dy = previous.eye.y-camera.eye.y, dz = previous.eye.z-camera.eye.z;
        const bool reset = resetHistory || resized || !stats.frame || filtered!=denoise ||
            dx*dx+dy*dy+dz*dz>2.25f || a.x*b.x+a.y*b.y+a.z*b.z<.92f ||
            std::fabs(previous.scale-k.view.scale)>.05f*k.view.scale;
        const bool still = resolution.options.refineStill && !lightsChanged && !std::memcmp(&previous,&k.view,64);
        stats.history = still && denoise && !reset ? std::min(stats.history+1,U(lighting.history)) : 0;
        k.flags = (reset?1:0)|(stats.dirtyParts?2:0)|(denoise?4:0)|(still?8:0)|(stats.linearFilm?32:0)|(lightsChanged?64:0)|(U(lighting.historyDepth*100+.5f)<<16);
        if (reset) { ++stats.resets; std::memcpy(&previous,&k.view,64); }
        previous.filter = {resolution.options.refineStill?lighting.history:lighting.motionHistory,
                           lighting.motionHistory,lighting.denoise,lighting.detail};
        gpu.ctx->UpdateSubresource(previousBuffer.Get(),0,nullptr,&previous,0,0);
        const bool measure = resolution.options.measureReuse && stats.restirGI;
        k.traceOptions = (k.traceOptions & ~64u) | (measure ? 64u : 0u);
        const U offset = (k.dynamicCount+stats.width*stats.height*(stats.lightReservoirs?10:8))*16;
        D3D11_BOX counter{offset,0,0,offset+16,1,1};
        if (measure)
        {
            const U zero[4]{};
            gpu.ctx->UpdateSubresource(historyBuffer.Get(),0,&counter,zero,0,0);
        }
        Trace(gpu.trace.Get());
        if (stats.restirGI && resolution.options.spatialGI) Trace(spatial.Get());
        if (measure) gpu.ctx->CopySubresourceRegion(counterReadback.Get(),0,0,0,0,historyBuffer.Get(),0,&counter);
        if (timing) gpu.ctx->End(afterRays.Get());
        Dispatch(gpu.resolve.Get(),(stats.width+7)/8,(stats.height+7)/8);
        if (denoise && !still && lighting.detail>0 && lighting.denoise>0)
            Dispatch(detail.Get(),(stats.width+7)/8,(stats.height+7)/8);
        if (timing) gpu.ctx->End(afterResolve.Get());
        std::memcpy(&previous,&k.view,64);
        filtered = denoise;
        resetHistory = false;
        lightsChanged = false;
        pending = true;
        return true;
    }

    void SetComputeFilm(void* p) override
    {
        if (pending) destination = static_cast<ID3D11Texture2D*>(p);
    }
    bool FinishFrame(const uint8_t*& pixels) override
    {
        pixels = nullptr;
        if (!valid || !pending) return false;
        pending = false;
        try
        {
            using Clock = std::chrono::steady_clock;
            const auto start = Clock::now();
            auto* target = destination;
            destination = nullptr;
            auto read = [&]()
            {
                D3D11_BOX box{0,0,0,stats.width*stats.height*(stats.linearFilm?8u:4u),1,1};
                gpu.ctx->CopySubresourceRegion(gpu.readback.Get(),0,0,0,0,gpu.output.Get(),0,&box);
            };
            const bool exported = target && !shareFailed && Share(*target);
            if (!exported) read();
            if (timing) { gpu.ctx->End(gpu.end.Get()); gpu.ctx->End(gpu.disjoint.Get()); }
            gpu.ctx->Flush();
            stats.directOutput = exported && CopyShared(*target);
            if (!stats.directOutput)
            {
                if (target) { shareFailed = true; shared = SharedTexture{}; }
                if (exported) read();
                film.resize(size_t(stats.width)*stats.height*(stats.linearFilm?8:4));
                D3D11_MAPPED_SUBRESOURCE data{};
                Check(gpu.ctx->Map(gpu.readback.Get(),0,D3D11_MAP_READ,0,&data));
                std::memcpy(film.data(),data.pData,film.size());
                gpu.ctx->Unmap(gpu.readback.Get(),0);
                pixels = film.data();
            }
            stats.giReceivers = stats.temporalMerges = stats.spatialMerges = stats.visibilityChecks = 0;
            if (k.traceOptions & 64u)
            {
                D3D11_MAPPED_SUBRESOURCE counts{};
                Check(gpu.ctx->Map(counterReadback.Get(),0,D3D11_MAP_READ,0,&counts));
                const auto* values = static_cast<const U*>(counts.pData);
                stats.giReceivers = values[0];
                stats.temporalMerges = values[1];
                stats.spatialMerges = values[2];
                stats.visibilityChecks = values[3];
                gpu.ctx->Unmap(counterReadback.Get(),0);
            }
            stats.structureMs = stats.traceMs = stats.filterMs = stats.copyMs = 0;
            if (timing)
            {
                D3D11_QUERY_DATA_TIMESTAMP_DISJOINT clock{};
                UINT64 a,b,c,d,e;
                if (gpu.Wait(gpu.disjoint.Get(),clock,stop) && !clock.Disjoint && clock.Frequency &&
                    gpu.Wait(gpu.begin.Get(),a,stop) && gpu.Wait(afterGeometry.Get(),b,stop) &&
                    gpu.Wait(afterRays.Get(),c,stop) && gpu.Wait(afterResolve.Get(),d,stop) &&
                    gpu.Wait(gpu.end.Get(),e,stop) && a<=b && b<=c && c<=d && d<=e)
                {
                    const double factor = 1000./clock.Frequency;
                    stats.structureMs = (b-a)*factor;
                    stats.traceMs = (c-b)*factor;
                    stats.filterMs = (d-c)*factor;
                    stats.copyMs = (e-d)*factor;
                }
            }
            stats.waitMs = std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            ++stats.frame;
            return true;
        }
        catch (HRESULT e) { stats.device.result = e; }
        catch (...) { stats.device.result = E_FAIL; }
        valid = false;
        return false;
    }
    bool Render(const Camera& camera, const std::vector<Float4>& next, bool denoise, Image& out) override
    {
        if (stats.linearFilm || !RenderMapped(camera,next,denoise)) return false;
        out.rgba = film;
        out.samples = capacity.samples;
        return true;
    }
#ifdef CRY_PATH_TRACING_TEST_RAYS
    bool ReadTestHits(std::vector<Float4>& result)
    {
        if (pending || !valid || !stats.frame) return false;
        ComPtr<ID3D11ComputeShader> verify;
        Check(gpu.dev->CreateComputeShader(g_ComputeVerify,sizeof(g_ComputeVerify),nullptr,&verify));
        Dispatch(verify.Get(),(stats.width+7)/8,(stats.height+3)/4);
        result.resize(stats.width*stats.height);
        const U bytes=U(result.size()*sizeof(Float4));
        auto output=gpu.Buffer(bytes,0,0);
        ComPtr<ID3D11Resource> noisy;
        writes[2]->GetResource(&noisy);
        D3D11_BOX box{0,0,0,bytes,1,1};
        gpu.ctx->CopySubresourceRegion(output.Get(),0,0,0,0,noisy.Get(),0,&box);
        D3D11_MAPPED_SUBRESOURCE mapped{};
        Check(gpu.ctx->Map(output.Get(),0,D3D11_MAP_READ,0,&mapped));
        std::memcpy(result.data(),mapped.pData,bytes);
        gpu.ctx->Unmap(output.Get(),0);
        return true;
    }
#endif
    const LiveStats& Stats() const override { return stats; }
};
