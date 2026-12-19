// Run identical correctness oracles and the same static/moving camera path
// on each live producer, independently of the graphics display backend.
using TestFactory = std::unique_ptr<IRealtimePathTracer>(*)();

int TestCrossLive(TestFactory create)
{
    Scene scene=Cutout();
    auto live=create();
    LiveGeometry geo;
    geo.staticTriangles=U(scene.triangles.size());
    Settings cfg{161,97,1,1};
    if (!live || !live->Open(scene,geo,cfg)) return 210;
    const auto* pixels=live->RenderMapped(scene.camera,{},false);
    if (!pixels || pixels[4*(48*cfg.width+20)]<180 || pixels[4*(48*cfg.width+140)+1]<180) return 211;
    std::fprintf(stderr,"PASS cutout and alpha on %s (%04x:%04x)\n",live->Stats().device.adapter,
        live->Stats().device.vendor,live->Stats().device.device);
    live.reset();

    scene.materials[1].rgba.clear();
    scene.materials[1].width=scene.materials[1].height=0;
    scene.materials[1].cutoff=0;
    geo.staticTriangles=2;
    geo.parts={{2,4,12}};
    geo.palette={{1,0,0,0},{0,1,0,0},{0,0,1,0},{}};
    for (U i=4;i<8;++i)
    {
        const auto& v=scene.vertices[i];
        LiveVertex vertex{v.position,v.normal,0,0,0,0};
        vertex.deformed=4+2*(i-4);
        geo.bind.push_back(vertex);
        geo.palette.push_back({v.position.x,v.position.y,v.position.z,v.u});
        geo.palette.push_back({v.normal.x,v.normal.y,v.normal.z,v.v});
    }
    for (bool hdr : {false,true})
    {
        geo.linearFilm=hdr;
        live=create();
        if (!live || !live->Open(scene,geo,cfg)) return 212;
        for (U step=0;step<5;++step)
        {
            const bool displaced=step==2 || step==3;
            // Edit streamed skin positions, UVs and visibility. The last
            // image must recover without another snapshot or tree build.
            geo.palette[0].w=displaced ? 4.f : 0.f;
            geo.palette[3].w=step==3 ? 1.f : 0.f;
            for (U i=4;i<12;i+=2) geo.palette[i].x=geo.bind[(i-4)/2].position.x+(step==2?.1f:0.f);
            pixels=live->RenderMapped(scene.camera,geo.palette,false);
            const auto& stats=live->Stats();
            if (!pixels || stats.builds!=1 || (step==1 && stats.dirtyParts) ||
                (step>=2 && stats.dirtyParts!=1)) return 213;
            const size_t mid=(cfg.height/2)*cfg.width+cfg.width/2;
            if (hdr)
            {
                uint16_t sample[4]{};
                std::memcpy(sample,pixels+mid*8,8);
                if (sample[3]!=0x3c00 || sample[displaced?0:1]<=sample[displaced?1:0]) return 214;
            }
            else if (pixels[mid*4+3]!=255 || pixels[mid*4+(displaced?0:1)]<=pixels[mid*4+(displaced?1:0)])
                return 215;
        }
    }
    std::fprintf(stderr,"PASS resident geometry, streamed deformation, alpha, visibility and HDR film\n");
    return 0;
}

int CrossBackend(int argc,char** argv)
{
    const char* api=argv[2];
    TestFactory create=nullptr;
    if (!std::strcmp(api,"vulkan")) create=CreateRealtimePathTracer;
    else if (!std::strcmp(api,"vulkan-software")) create=CreateVulkanComputeRealtimePathTracer;
    else if (!std::strcmp(api,"dxr")) create=CreateDxrRealtimePathTracer;
    else if (!std::strcmp(api,"d3d11-software")) create=CreateComputeRealtimePathTracer;
    else if (!std::strcmp(api,"d3d12-software")) create=CreateD3D12ComputeRealtimePathTracer;
    else return 2;
    const auto devices=ProbePathTracingDevices();
    const bool available=create==CreateRealtimePathTracer ? devices.vulkan :
        create==CreateVulkanComputeRealtimePathTracer ? devices.vulkanCompute :
        create==CreateDxrRealtimePathTracer ? devices.dxr :
        create==CreateD3D12ComputeRealtimePathTracer ? devices.d3d12Compute : devices.compute;
    if (!available)
    {
        std::fprintf(stderr,"NO_DEVICE %s\n",api);
        return 77;
    }
    if (int code=TestCrossLive(create)) return code;
    if (create==CreateDxrRealtimePathTracer)
    {
        if (int code=TestInstanceChanges(nullptr,create)) return code;
        if (int code=TestSparseSkinning(nullptr,false,create)) return code;
        if (int code=TestLiveTransform(nullptr,false,create)) return code;
    }
#ifdef CRY_PATH_TRACING_TEST_NATIVE_QUEUE
    if (create==CreateRealtimePathTracer)
    {
        const int result=TestNativeLiveQueue(Cutout(),Settings{161,97,1,1});
        if (result && result!=77) return result;
        std::fprintf(stderr,"%s same-device reserved compute queue and five film transfers\n",result ? "UNAVAILABLE" : "PASS");
    }
#endif
    U width=640;
    if (argc>3)
    {
        const char* end=argv[3]+std::strlen(argv[3]);
        const auto parsed=std::from_chars(argv[3],end,width);
        if (parsed.ec!=std::errc{} || parsed.ptr!=end) return 2;
    }
    if (width<64 || width>1920) return 2;
    const Settings cfg{width,(width*9+8)/16,1,4};
    auto scene=Room();
    LiveGeometry geo;
    geo.staticTriangles=U(scene.triangles.size());
    auto live=create();
    auto start=Clock::now();
    if (!live || !live->Open(scene,geo,cfg))
    {
        if (live) std::fprintf(stderr,"Open failure %d\n",live->Stats().device.result);
        return 216;
    }
    std::fprintf(stderr,"Open %s %ux%u, %zu triangles, %.3f ms, ReSTIR %d\n",api,cfg.width,cfg.height,
        scene.triangles.size(),std::chrono::duration<double,std::milli>(Clock::now()-start).count(),int(live->Stats().restirGI));
    std::vector<uint8_t> still, motion;
    for (U phase=0;phase<2;++phase)
    {
        double gpu=0, trace=0, filter=0, copy=0, wall=0;
        for (U i=0;i<16;++i)
        {
            auto camera=scene.camera;
            if (phase) camera.eye.x=.025f*(i+1);
            start=Clock::now();
            const auto* pixels=live->RenderMapped(camera,{},true);
            const double elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            if (!pixels) return 217;
            const auto& s=live->Stats();
            if (i>=4)
            {
                gpu+=s.structureMs+s.traceMs+s.filterMs+s.copyMs;
                trace+=s.traceMs; filter+=s.filterMs; copy+=s.copyMs; wall+=elapsed;
            }
            if (i==15) (phase?motion:still).assign(pixels,pixels+size_t(cfg.width)*cfg.height*4);
        }
        std::fprintf(stderr,"%s %s 12 frames: wall_fps %.3f gpu_ms %.3f trace_ms %.3f filter_ms %.3f copy_ms %.3f\n",
            api,phase?"motion":"static",12000./wall,gpu/12,trace/12,filter/12,copy/12);
    }
    if (argc==5 && !std::strcmp(argv[4],"--rgba"))
    {
#ifdef _WIN32
        _setmode(_fileno(stdout),_O_BINARY);
#endif
        for (const auto* image : {&still,&motion})
            if (std::fwrite(image->data(),1,image->size(),stdout)!=image->size()) return 218;
    }
    return 0;
}
