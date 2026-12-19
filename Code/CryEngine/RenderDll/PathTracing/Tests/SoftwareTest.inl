int TestLiveCompute()
{
    Scene scene;
    scene.materials.resize(2);
    scene.materials[0].emission={0,1,0};
    scene.materials[1].emission={1,0,0};
    LiveGeometry geo;
    for (U i=0;i<2;++i)
    {
        const float y = 2.f-i;
        Quad(scene,i,{-.4f,y,-1},{.4f,y,-1},{.4f,y,1},{-.4f,y,1});
        geo.parts.push_back({2,4,4});
        geo.palette.insert(geo.palette.end(),{{1,0,0,0},{0,1,0,0},{0,0,1,0},{}});
        for (U j=0;j<4;++j) geo.bind.push_back({scene.vertices[4*i+j].position,{},0,0,0,4*i});
    }
    auto live = CreateComputeRealtimePathTracer();
    Settings cfg{161,97,1,2};
    if (!live || !live->Open(scene,geo,cfg)) return 131;
    auto check = [&](bool green, U dirty)
    {
        const auto* pixels = live->RenderMapped(scene.camera,geo.palette,true);
        const auto& stats = live->Stats();
        const U mid = 4*((stats.height/2)*stats.width+stats.width/2);
        if (!pixels || stats.builds!=1 || stats.dirtyParts!=dirty || stats.paletteBytes!=dirty*64 ||
            stats.updatedTriangles!=2*dirty || pixels[mid+3]!=255) return false;
        return pixels[mid+int(green)]>pixels[mid+int(!green)];
    };
    if (!check(false,2) || !check(false,0)) return 132;
    geo.palette[4].w=2.f;
    if (!check(true,1) || !check(true,0)) return 133;
    LiveOptions options;
    options.spatialGI = false;
    options.adaptive = true;
    options.maxPercent = 50;
    live->Configure(options);
    if (!check(true,0) || live->Stats().width!=81 || live->Stats().resizes!=1) return 134;
    geo.palette[4].w=0;
    if (!check(false,1) || !check(false,0)) return 135;
    options.adaptive = false;
    live->Configure(options);
    if (!check(false,0) || live->Stats().width!=cfg.width || live->Stats().resizes!=2) return 136;
    std::fprintf(stderr,"PASS D3D11 live, partition refit, pose history, visibility and active extents on %s\n",live->Stats().device.adapter);
    if (int code=TestSparseSkinning(nullptr,true)) return code;
    if (int code=TestLiveTransform(nullptr,true)) return code;
    if (int code=TestDeformedHDRFilm(nullptr,true)) return code;
    return TestIndirectOcclusion(nullptr,true);
}

// Reuse the ordinary rooms and cutouts from the Vulkan test. Both software
// backends must trace the same rays, including secondary visibility tests.
int TestCompute(bool benchmark, bool expectCPU)
{
    Preset preset;
    if (preset.authored || preset.configured || preset.Mode()!=1 || preset.StillSamples()!=16) return 115;
    preset.device = Preset::EDevice::Compute;
    preset.stillSamples = 23;
    preset.quality = Preset::ESampling::Custom;
    if (preset.Mode()!=6 || preset.StillSamples()!=23) return 116;
    preset.live = true;
    preset.quality = Preset::ESampling::Cinematic;
    if (preset.Mode()!=5 || preset.StillSamples()!=64 || preset.samples!=1) return 117;
    preset.liveCompute = true;
    if (preset.Mode()!=7) return 130;
    preset.live = false;
    if (preset.Mode()!=6) return 118;
    if (Preset::TextureLimit(0)!=128 || Preset::TextureLimit(400)!=256 ||
        Preset::TextureLimit(512)!=512 || Preset::TextureLimit(4096)!=1024) return 121;
    const DeviceSupport devices = ProbePathTracingDevices();
    if (expectCPU ? (devices.compute || devices.dxr || devices.vulkan) : !devices.compute) return 111;
    if (!expectCPU && !benchmark)
        if (const int error = TestLiveCompute()) return error;
    Settings cfg{127, 73, 3, 4, 0, 79, -.35f};
    auto forced = CreatePathTracer(Backend::Compute);
    auto cpu = CreatePathTracer(Backend::CPU);
    auto automatic = CreatePathTracer(Backend::Auto);
    auto vkAuto = CreatePathTracer(Backend::VulkanAuto);
    Image result, reference, selected;
    if (!cpu->Start(Cutout(),cfg) || !Finish(*cpu,reference) ||
        !forced->Start(Cutout(),cfg)) return 90;
    const bool ok = Finish(*forced,result);
    if (expectCPU)
    {
        if (ok || forced->GetDevice()!=Device::NoCompute || !result.rgba.empty()) return 91;
        for (auto* test : { automatic.get(), vkAuto.get() })
        {
            selected = {};
            if (!test->Start(Cutout(),cfg) || !Finish(*test,selected) ||
                test->GetDevice()!=Device::CPU || selected.rgba!=reference.rgba) return 92;
        }
        std::puts("PASS strict Compute refused, both automatic modes match CPU");
        return 0;
    }
    if (!ok || forced->GetDevice()!=Device::Compute || !Match(reference,result,.5)) return 93;
    const auto stats = forced->GetComputeStats();
    std::printf("GPU Compute: %s %04x:%04x, %u dispatches\n",
                stats.adapter,stats.vendor,stats.device,stats.dispatches);
    if (!stats.dispatches || !stats.adapter[0] || stats.result) return 94;
    for (auto* test : { automatic.get(), vkAuto.get() })
    {
        selected = {};
        if (!test->Start(Cutout(),cfg) || !Finish(*test,selected)) return 95;
        const Device d = test->GetDevice();
        if (d == Device::Compute)
        {
            if (selected.rgba!=result.rgba) return 96;
        }
        else if (d!=Device::DXR && d!=Device::Vulkan) return 97;
        std::printf("Automatic device: %s\n",d==Device::Compute ? "Compute" : d==Device::DXR ? "DXR" : "Vulkan");
    }
    // Legacy glow maps use alpha independently of visibility. A masked
    // emitter must match a solid unlit surface, even on secondary paths.
    Scene plain = Cutout();
    plain.materials[0].emission = {};
    plain.materials[1].emission = {0,.5f,0};
    Scene masked = plain;
    for (U i=0; i<2; ++i)
    {
        auto& m = masked.materials[i];
        m.emission = {200,200,200};
        auto& glow = m.softwareEmittance;
        glow.enabled = true;
        glow.radiance = {.5f,.5f,.5f};
        glow.width = glow.height = 1;
        glow.rgba = {0,255,0,uint8_t(i ? 255 : 0)};
    }
    reference = {};
    if (!cpu->Start(std::move(plain),cfg) || !Finish(*cpu,reference)) return 108;
    for (auto* test : {cpu.get(),forced.get()})
    {
        selected = {};
        if (!test->Start(Scene(masked),cfg) || !Finish(*test,selected) ||
            !Match(reference,selected,test==cpu.get() ? 0. : .5)) return 109;
    }
    masked.materials[0].softwareEmittance.rgba.pop_back();
    if (forced->Start(std::move(masked),cfg)) return 110;
    Scene bad = Room();
    bad.triangles[0].i[1] = U(bad.vertices.size());
    if (!forced->Start(std::move(bad),cfg) || Finish(*forced,selected)) return 98;
    cfg.samples=4096;
    if (!forced->Start(Room(),cfg)) return 99;
    const auto deadline = Clock::now()+std::chrono::seconds(20);
    result = {};
    while (Clock::now()<deadline && !result.samples && forced->Poll(result))
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    forced->RequestCancel();
    if (!result.samples || result.samples==cfg.samples || Finish(*forced,result) || forced->IsRunning()) return 100;

    cfg.samples=4;
    Image diffuse;
    for (int test=0; test<6; ++test)
    {
        Scene s = Room();
        cfg.filterCPU = test!=0;
        cfg.stratifySoftwareCamera = test!=0;
        cfg.filterRadius = test==3 ? 1 : 2;
        cfg.filterStrength = test==3 ? .45f : 1.f;
        cfg.indirectGain = test==4 ? 0.f : test==5 ? 1.6f : 1.f;
        if (test==2)
        {
            s.materials[0].surface=Surface::Skin;
            s.materials[0].scattering=.56f;
            s.materials[1].surface=Surface::Hair;
            s.materials[2].surface=Surface::Textile;
        }
        reference = {};
        result = {};
        if (!cpu->Start(Scene(s),cfg) || !Finish(*cpu,reference) ||
            !forced->Start(std::move(s),cfg) || !Finish(*forced,result) ||
            result.samples!=cfg.samples || !Match(reference,result,2.)) return 101+test;
        if (cpu->GetCompletedSamples()!=cfg.samples || forced->GetCompletedSamples()!=cfg.samples) return 112;
        if (test==1) diffuse = reference;
        if (test>=3 && reference.rgba==diffuse.rgba) return 113;
    }
    cfg.indirectGain = 3.f;
    if (forced->Start(Room(),cfg)) return 114;
    cfg.indirectGain = 1.f;
    cfg.filterRadius = 3;
    if (cpu->Start(Room(),cfg) || forced->Start(Room(),cfg)) return 119;
    cfg.filterRadius = 1;
    cfg.filterStrength = -.01f;
    if (cpu->Start(Room(),cfg) || forced->Start(Room(),cfg)) return 120;
    std::puts("PASS software capabilities, progress, filter radius, strength and bounce lighting");
    std::puts("PASS non-aligned extent, cutouts, invalid index, in-flight cancel, restart, filtered/raw and surfaces");
    if (!benchmark) return 0;
    cfg = {640,360,8,4,0,37,-.35f};
    cfg.stratifySoftwareCamera = true;
    for (int round=0; round<4; ++round)
    {
        for (int i=0;i<2;++i)
        {
            const bool gpu = (round+i)%2!=0;
            IPathTracer& p = gpu ? *forced : *cpu;
            Scene room = Room();
            Image image;
            const auto start = Clock::now();
            if (!p.Start(std::move(room),cfg)) return 104;
            double first = 0;
            auto elapsed = [&]{return std::chrono::duration<double,std::milli>(Clock::now()-start).count();};
            while (p.IsRunning() && elapsed()<120000)
            {
                if (!image.samples && p.Poll(image) && image.samples) first = elapsed();
                std::this_thread::sleep_for(std::chrono::microseconds(250));
            }
            if (p.IsRunning() || !p.Poll(image) || image.samples!=cfg.samples ||
                p.GetDevice()!=(gpu ? Device::Compute : Device::CPU)) return 105;
            const double total = elapsed();
            auto info = p.GetComputeStats();
            std::printf("measure,%d,%s,%.4f,%.4f,%.4f,%.4f,%u\n",round,gpu?"compute":"cpu",first,total,
                        info.bvhMs,info.timestampsValid?info.gpuSpanMs:-1.,info.dispatches);
            std::fflush(stdout);
            if (round==0)
            {
                FILE* file = std::fopen(gpu ? "room-compute.rgba" : "room-cpu.rgba","wb");
                if (!file) return 106;
                auto count = std::fwrite(image.rgba.data(),1,image.rgba.size(),file);
                if (std::fclose(file) || count!=image.rgba.size()) return 107;
            }
            (gpu ? result : reference) = std::move(image);
        }
        if (!Match(reference,result,1.)) return 108;
    }
    return 0;
}
