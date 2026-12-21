// Programmatic scenes for the public live API. Metres, linear lights and
// projected test points, with no dependency on renderer assets or the editor.
using LiveTestFactory = std::unique_ptr<IRealtimePathTracer>(*)();

Scene TransmissionBoard()
{
    Scene scene;
    scene.sky = {};
    scene.materials.resize(2);
    scene.materials[0].surface = Surface::Cornea;
    scene.materials[0].specular = 0;
    scene.materials[1].albedo = {.55f,.55f,.55f};
    scene.materials[1].specular = 0;
    Quad(scene,0,{-4,1,-4},{4,1,-4},{4,1,4},{-4,1,4});
    Quad(scene,1,{-4,3,-4},{4,3,-4},{4,3,4},{-4,3,4});
    return scene;
}

// A non-degenerate distribution with all eight emitters enabled. Compare
// 64 unfiltered frames to the progressive integrator, independent of NRD.
// Report time and display-space error without hardware-specific time gates.
int TestLightDistribution(const uint8_t* uuid, bool room)
{
    Scene s = room ? Room() : TransmissionBoard();
    if (room)
    {
        for (int i=0; i<6; ++i)
            s.lights.push_back({{-1.6f+.61f*i,-.68f+.18f*i,1.87f},{.15f,.08f,.067f},.09f});
    }
    else
    {
        for (int i=0; i<8; ++i)
        {
            const float intensity = i==6 ? 1.f : .011f*(i+1);
            s.lights.push_back({{-.85f+.22f*i,.04f*i,.15f*(i%3)},{intensity,intensity*.7f,intensity*.43f},.07f});
        }
    }
    Settings cfg{320,180,256,room ? 4u : 2u};
    auto reference = CreatePathTracer(Backend::Vulkan, uuid);
    Image image;
    if (!reference->Start(Scene(s),cfg) || !Finish(*reference,image) || image.samples!=cfg.samples ||
        image.rgba.size()!=4*cfg.width*cfg.height) return 97;
    auto rt = liveFactory.Create();
    LiveGeometry geometry;
    geometry.staticTriangles = U(s.triangles.size());
    cfg.samples = 1;
    if (!rt->Open(s,geometry,cfg,uuid) || !rt->Stats().lightReservoirs) return 98;

    constexpr int frames = 64;
    std::vector<double> mean(cfg.width*cfg.height*3,0), squares(mean);
    double mse=0, error=0, bias=0, time=0, signal=0;
    U hash = 2166136261u;
    for (uint8_t x : image.rgba) hash=(hash^x)*16777619u;
    for (int j=-12; j<frames; ++j)
    {
        const auto* pixels = rt->RenderMapped(s.camera,{},false);
        if (!pixels) return 99;
        if (j<0) continue;
        time += rt->Stats().traceMs;
        for (U i=0; i<cfg.width*cfg.height; ++i)
        {
            if (pixels[4*i+3]!=255) return 100;
            for (U k=0; k<3; ++k)
            {
                const double x = pixels[i*4+k];
                const double delta = x-image.rgba[i*4+k];
                signal += image.rgba[i*4+k];
                error += std::abs(delta);
                mse += delta*delta;
                bias += delta;
                mean[3*i+k] += x/frames;
                squares[3*i+k] += x*x/frames;
            }
        }
    }
    double variance=0;
    for (size_t i=0; i<squares.size(); ++i) variance+=squares[i]-mean[i]*mean[i];
    const double n=double(frames)*mean.size();
    std::fprintf(stderr,"Eight lights %s hash %08x MAE %.5f RMSE %.5f bias %.5f rms_noise %.5f trace_ms %.6f\n",
        room ? "room" : "glass",hash,error/n,std::sqrt(mse/n),bias/n,std::sqrt(variance/mean.size()),time/frames);
    return error<signal ? 0 : 101;
}

// A transmissive front pane puts the first illuminated surface at bounce one.
// A very dim emitter aligned with a glossy reflection has a much smaller
// proposal than a bright off-axis emitter. Selecting it must not produce the
// rare, unbounded HDR contribution of the old probability correction.
// Check the raw linear film, independently of tone mapping and denoising.
int TestIndirectEmitterLimit(const uint8_t* uuid)
{
    Scene scene = TransmissionBoard();
    scene.camera.verticalFov = 3.f;
    auto& mirror = scene.materials[1];
    mirror.albedo = {.9f,.9f,.9f};
    mirror.roughness = .075f;
    mirror.metal = 1.f;
    scene.lights = {{{0,0,0},{.004f,.004f,.004f},0},
                    {{2,0,0},{5.f,5.f,5.f},0}};
    LiveGeometry geo;
    geo.staticTriangles = U(scene.triangles.size());
    geo.restirGI = false;
    geo.linearFilm = true;
    const Settings cfg{192,108,1,2};
    auto live = CreateRealtimePathTracer();
    if (!live->Open(scene,geo,cfg,uuid) || !live->Stats().lightReservoirs || !live->Stats().linearFilm) return 190;
    uint16_t peak = 0;
    U illuminated = 0;
    for (U frame=0;frame<80;++frame)
    {
        const auto* film = live->RenderMapped(scene.camera,{},false);
        if (!film) return 191;
        for (U i=0;i<cfg.width*cfg.height;++i)
        {
            uint16_t rgba[4]{};
            std::memcpy(rgba,film+8*i,sizeof(rgba));
            if (rgba[3]!=0x3c00) return 192;
            peak = std::max(peak,std::max(rgba[0],std::max(rgba[1],rgba[2])));
            if (rgba[0]>0x3000) ++illuminated; // 0.125 in positive half-float encoding.
        }
    }
    std::fprintf(stderr,"Glossy indirect HDR peak 0x%04x, illuminated samples %u\n",unsigned(peak),illuminated);
    if (!illuminated || peak>0x3c00) return 193;
    return 0;
}

// A straight-through pane moves illumination to bounce one. Seven dark
// emitters must not change the energy of the same single visible light.
// Compare the unfiltered films, including a pan and a lighting reset.
int TestLightSampling(const uint8_t* uuid)
{
    Scene scene = TransmissionBoard();
    LiveGeometry geo;
    geo.staticTriangles = 4;
    scene.lights.push_back({{0,0,0},{1,.6f,.25f},0});
    const Settings cfg{83,49,1,2};
    auto single = liveFactory.Create();
    if (!single->Open(scene,geo,cfg,uuid)) return 83;
    scene.lights.resize(8);
    std::swap(scene.lights[0],scene.lights[6]);
    auto multi = liveFactory.Create();
    if (!multi->Open(scene,geo,cfg,uuid) || !multi->Stats().lightReservoirs || single->Stats().lightReservoirs) return 84;
    double error = 0, sum = 0, ref = 0;
    for (U frame=0;frame<32;++frame)
    {
        if (frame>=16) scene.camera.eye.x+=.015f;
        const auto* a = single->RenderMapped(scene.camera,{},false);
        const auto* b = multi->RenderMapped(scene.camera,{},false);
        if (!a || !b) return 85;
        for (U i=0; i<cfg.width*cfg.height; ++i)
        {
            error += std::abs(int(a[4*i])-int(b[4*i]));
            ref += a[4*i];
            sum += b[4*i];
        }
    }
    error /= cfg.width*cfg.height*32;
    std::fprintf(stderr,"lighting single vs eight raw red MAE=%.4f ratio=%.5f\n",error,sum/ref);
    if (!(ref>0 && std::abs(sum/ref-1.)<.025 && error<1.)) return 86;
    LiveEnvironment off;
    off.local=0;
    multi->SetEnvironment(off);
    const auto* dark=multi->RenderMapped(scene.camera,{},false);
    if (!dark || dark[(cfg.width*cfg.height/2)*4]>1 || multi->Stats().resets!=2) return 87;
    single.reset();
    multi.reset();
    if (const int errorCode=TestIndirectEmitterLimit(uuid)) return errorCode;
    if (const int errorCode=TestLightDistribution(uuid,false)) return errorCode;
    if (const int errorCode=TestLightDistribution(uuid,true)) return errorCode;
    std::fprintf(stderr,"PASS multi-light raw radiance, reprojection, light reset\n");
    return 0;
}

int TestLiveLightChanges(const uint8_t* uuid)
{
    Scene scene;
    scene.sky={};
    scene.materials.resize(1);
    scene.materials[0].specular=0;
    Quad(scene,0,{-3,2,-3},{3,2,-3},{3,2,3},{-3,2,3});
    const AreaLight red{{0,0,0},{30,0,0},0};
    const AreaLight green{{0,0,0},{0,30,0},0};
    scene.lights={red};
    LiveGeometry geometry;
    geometry.staticTriangles=2;
    geometry.dynamicLights=true;
    const Settings config{65,49,1,1};
    auto live=liveFactory.Create();
    if (!live->Open(scene,geometry,config,uuid)) return 170;
    const size_t center=4*(config.width*(config.height/2)+config.width/2);
    const auto* image=live->RenderMapped(scene.camera,{},false);
    if (!image || image[center]<100 || image[center+1]>5) return 171;
    if (!live->SetLights({red,green},false)) return 172;
    image=live->RenderMapped(scene.camera,{},false);
    if (!image || image[center]<100 || image[center+1]<100) return 172;
    if (!live->SetLights({},false)) return 173;
    image=live->RenderMapped(scene.camera,{},false);
    if (!image || image[center]>5 || image[center+1]>5) return 173;
    if (!live->SetLights({green},false)) return 174;
    image=live->RenderMapped(scene.camera,{},false);
    if (!image || image[center]>5 || image[center+1]<100 || live->Stats().builds!=1 || live->Stats().refits) return 174;
    AreaLight limited=green;
    limited.range=1.f;
    if (!live->SetLights({limited},false)) return 175;
    image=live->RenderMapped(scene.camera,{},false);
    if (!image || image[center+1]>5) return 175;
    limited.range=3.f;
    if (!live->SetLights({limited},false)) return 175;
    image=live->RenderMapped(scene.camera,{},false);
    if (!image || image[center+1]<100 || live->Stats().builds!=1) return 175;
    std::fprintf(stderr,"PASS resident lights added, removed, replaced and clipped to finite influence without rebuilding geometry\n");
    return 0;
}

// Negative, wrapped NPOT UVs. A completely solid island in a cutout
// texture can skip the candidate loop, while its seam must still reject.
int TestAlphaFootprints(const uint8_t* uuid)
{
    Scene s=Cutout();
    auto& cloth=s.materials[1];
    cloth.width=43;
    cloth.height=29;
    cloth.rgba.assign(cloth.width*cloth.height*4,255);
    for (U y=0;y<cloth.height;++y)
        for (U x=0;x<4;++x) cloth.rgba[(y*cloth.width+x)*4+3]=0;
    for (U i=4;i<8;++i)
    {
        s.vertices[i].u=-.5f;
        s.vertices[i].v=1.5f;
    }
    LiveGeometry geo;
    geo.staticTriangles=4;
    const Settings cfg{81,51,1,1};
    const U mid=4*(cfg.width*cfg.height/2);
    auto test=[&](U promoted, U candidates, U channel)
    {
        auto live=liveFactory.Create();
        if (!live->Open(s,geo,cfg,uuid) || live->Stats().candidateTriangles!=candidates ||
            live->Stats().opaquePromotions!=promoted) return false;
        const auto* image=live->RenderMapped(s.camera,{},false);
        return image && image[mid+channel]>180 && image[mid+1-channel]<20;
    };
    if (!test(2,0,1)) return 88;
    for (U i=4;i<8;++i) s.vertices[i].u=-.97f;
    if (!test(0,2,0)) return 89;
    for (U i=4;i<8;++i) s.vertices[i].u=-.5f;
    s.vertices[4].u=-1.02f; // range straddles the seam on both triangles
    if (!test(0,2,1)) return 90;
    std::fprintf(stderr,"PASS conservative alpha coverage, NPOT wrapping, seam fallback\n");
    return 0;
}

// An opaque quad and an alpha-tested quad share one user's partition.
// Only the top vertices of the latter have a moving bone. Compare with
// the same analytically transformed scene after the pan and after it stops.
int TestSparseSkinning(const uint8_t* uuid, bool software=false, LiveTestFactory factory=nullptr)
{
    Scene s=Cutout();
    auto& m=s.materials[1];
    m.rgba[3]=255;
    m.rgba[7]=0;
    for (U i=4; i<8; ++i)
    {
        s.vertices[i].u=.25f;
        s.vertices[i].position.x*=.25f;
        s.vertices[i].position.z*=.6f;
    }
    LiveGeometry geo;
    geo.palette={{1,0,0,0},{0,1,0,0},{0,0,1,0},{},
                 {1,0,0,0},{0,1,0,0},{0,0,1,0},{},
                 {1,0,0,0},{0,1,0,0},{0,0,1,0},{},{0,0,0,1},{}};
    for (U i=0;i<8;++i)
        geo.bind.push_back({s.vertices[i].position,{},i>=6 ? 255u : 0u,0,0,i<4 ? 0u : i<6 ? 4u : 8u});
    // Emission only. Indirect spill from the backdrop would invalidate the colour oracle.
    const Settings cfg{161,97,1,1};
    const U mid=4*(48*cfg.width+80);
    for (auto mode : { LiveDenoiser::BuiltIn
#ifdef CRY_TEST_NRD
        , LiveDenoiser::Reblur, LiveDenoiser::Relax
#endif
    })
    {
        if ((software || factory) && mode!=LiveDenoiser::BuiltIn) continue;
        auto live=factory ? factory() : software ? CreateComputeRealtimePathTracer() : liveFactory.Create();
        if (!live->Open(s,geo,cfg,uuid) || !live->SetDenoiser(mode)) return 91;
        for (U frame=0;frame<57;++frame)
        {
            // The centre sees green for the first pose and red when the
            // top edge has moved to the right. End at the initial pose.
            float t = frame<16 ? 0.f : frame<24 ? (frame-15)/8.f :
                      frame<36 ? 1.f : frame<44 ? (43-frame)/8.f : 0.f;
            s.camera.eye.x = .04f*t;
            geo.palette[13]={.5f*t,.1f*t,0,0};
            const auto* image=live->RenderMapped(s.camera,geo.palette,true);
            const auto& work=live->Stats();
            if (!image || work.resets!=1 || work.builds!=1 || work.parts!=1) return 92;
            const bool moved=(frame>=16 && frame<24) || (frame>=36 && frame<44);
            if (software)
            {
                const bool changed = moved || !frame;
                if (work.skinnedVertices!=(changed?8:0) || work.updatedTriangles!=(changed?4:0) ||
                    work.paletteBytes!=(changed?224:0)) return 93;
            }
            else if (work.skinnedVertices!=(moved ? 2 : 0) || work.updatedTriangles!=(moved ? 2 : 0) ||
                work.updatedBlas!=U(moved) || work.paletteBytes!=(moved ? 96 : 0)) return 93;
            if ((frame==15 || frame==35 || frame==56) &&
                (image[mid+(frame==35 ? 0 : 1)]<165 || image[mid+(frame==35 ? 1 : 0)]>50))
            {
                std::fprintf(stderr,"deforming edge mode %u frame %u: %u %u\n",
                    U(mode),frame,U(image[mid]),U(image[mid+1]));
                return 94;
            }
        }
        if (!software && mode==LiveDenoiser::BuiltIn)
        {
            U rebuilt=0;
            for (U frame=0;frame<65;++frame)
            {
                const float t=(frame&1) ? 0.f : 1.f;
                geo.palette[13]={.5f*t,.1f*t,0,0};
                const auto* image=live->RenderMapped(s.camera,geo.palette,false);
                if (!image || live->Stats().builds!=1) return 176;
                rebuilt+=live->Stats().rebuiltBlas;
            }
            if (!rebuilt) return 176;
            geo.palette[13]={};
            std::fprintf(stderr,"PASS aged dynamic BLAS rebuilt in existing storage\n");
        }
        if (software) std::fprintf(stderr,"PASS Compute: pan, bend and recovery with a live palette\n");
        else std::fprintf(stderr,"PASS sparse skinning mode %u: 2/8 vertices, 1/2 BLAS, pan, bend and recovery\n",U(mode));
    }
    return 0;
}

// Identical instances can share traversal until one pose changes. When
// the previous representative leaves, a stationary follower has to refit
// before becoming visible, even with an unchanged palette on this frame.
int TestInstanceChanges(const uint8_t* uuid,LiveTestFactory factory=nullptr)
{
    Scene s;
    s.materials.resize(2);
    s.materials[0].emission={0,1,0};
    s.materials[1].emission={1,0,0};
    LiveGeometry g;
    for (U i=0;i<3;++i)
    {
        Quad(s,i==2 ? 1 : 0,{-.2f,2,-1},{.2f,2,-1},{.2f,2,1},{-.2f,2,1});
        g.parts.push_back({2,4,4});
        g.palette.insert(g.palette.end(),{{1,0,0,0},{0,1,0,0},{0,0,1,0},{}});
        for (U j=0;j<4;++j) g.bind.push_back({s.vertices[4*i+j].position,{},0,0,0,4*i});
    }
    auto live=factory ? factory() : liveFactory.Create();
    const Settings cfg{161,97,1,1};
    if (!live->Open(s,g,cfg,uuid) || live->Stats().sharedParts!=1) return 95;
    g.palette[8].w=-.65f;
    auto verify=[&](float x,float y,U shared,U updated,bool centre,bool right)
    {
        g.palette[0].w=x;
        g.palette[4].w=y;
        const auto* image=live->RenderMapped(s.camera,g.palette,false);
        const auto& work=live->Stats();
        if (!image || work.sharedParts!=shared || work.updatedBlas!=updated || work.builds!=1) return false;
        const auto* row=image+4*48*cfg.width;
        return row[4*34]>180 && (row[4*80+1]>180)==centre && (row[4*126+1]>180)==right;
    };
    if (!verify(0,0,1,1,true,false) || !verify(.65f,.65f,1,1,false,true) ||
        !verify(0,.65f,0,2,true,true) || !verify(0,0,1,0,true,false) ||
        !verify(.65f,0,0,2,true,true) || !verify(.65f,0,0,0,true,true)) return 96;
    std::fprintf(stderr,"PASS shared instances, divergent motion, stationary split, material separation\n");
    return 0;
}

// Compare each incrementally updated image against a newly built scene
// with the same camera, visibility layers and palette. Compare the centre
// and background away from silhouettes where frame jitter changes coverage.
// Exercise final deformed vertices, hide/show, extra weight skinning and
// the untone-mapped HDR film contract on both live backends.
int TestDeformedHDRFilm(const uint8_t* uuid,bool software)
{
    Scene s;
    s.materials.resize(2);
    s.materials[0].emission={0,3,0};
    s.materials[1].emission={4,0,0};
    Quad(s,0,{-4,3,-3},{4,3,-3},{4,3,3},{-4,3,3});
    Quad(s,1,{-.25f,1,-1},{.25f,1,-1},{.25f,1,1},{-.25f,1,1});
    Settings cfg{161,97,1,1};
    auto create=[&](){return software ? CreateComputeRealtimePathTracer() : liveFactory.Create();};
    for (bool streamed:{true,false})
    {
        LiveGeometry g;
        g.staticTriangles=2;
        g.rigidInstances=true;
        g.linearFilm=true;
        g.parts={{2,4,streamed ? 12u : 8u}};
        g.palette={{1,0,0,0},{0,1,0,0},{0,0,1,0},{}};
        if (!streamed)
            g.palette.insert(g.palette.end(),{{0,0,0,1},{},{0,0,0,1},{}});
        for (U i=4;i<8;++i)
        {
            const auto& v=s.vertices[i];
            LiveVertex next{v.position,v.normal,0,0,0,0};
            if (streamed)
            {
                next.deformed=4+2*(i-4);
                g.palette.push_back({v.position.x,v.position.y,v.position.z,v.u});
                g.palette.push_back({v.normal.x,v.normal.y,v.normal.z,v.v});
            }
            else
            {
                next.linear=1;
                next.extraWeights=255;
                next.extraJoints01=1;
            }
            g.bind.push_back(next);
        }
        auto rt=create();
        if (!rt || !rt->Open(s,g,cfg,uuid) || !rt->Stats().linearFilm) return 201;
        auto check=[&](bool red)
        {
            const auto* film=rt->RenderMapped(s.camera,g.palette,false);
            if (!film || rt->Stats().builds!=1) return false;
            uint16_t sample[4]{};
            std::memcpy(sample,film+8*(cfg.width*(cfg.height/2)+cfg.width/2),sizeof(sample));
            // Positive half floats preserve ordering; 0x3c00 is 1.0.
            return sample[3]==0x3c00 && sample[red?0:1]>0x3c00 && sample[red?0:1]>sample[red?1:0];
        };
        if (!check(true)) return 202;
        if (streamed)
            for (U j=4;j<12;j+=2) g.palette[j].x+=2;
        else g.palette[7].x=1;
        if (!check(false)) return 203;
        if (streamed)
            for (U j=4;j<12;j+=2) g.palette[j].x-=2;
        else g.palette[7].x=0;
        if (!check(true)) return 204;
        g.palette[3].w=1;
        if (!check(false)) return 205;
        g.palette[3].w=0;
        if (!check(true)) return 206;
    }
    std::fprintf(stderr,"PASS streamed deformation, eighth-weight skinning, visibility and RGBA16F HDR film\n");
    return 0;
}

int TestLiveTransform(const uint8_t* uuid,bool software,LiveTestFactory factory=nullptr)
{
    Scene s;
    s.materials.resize(2);
    s.materials[0].emission={0,1,0};
    s.materials[1].emission={1,0,0};
    Quad(s,0,{-4,3,-3},{4,3,-3},{4,3,3},{-4,3,3});
    Quad(s,1,{-.25f,1,-1},{.25f,1,-1},{.25f,1,1},{-.25f,1,1});
    LiveGeometry g;
    g.staticTriangles=2;
    g.rigidInstances=true;
    g.parts={{2,4,4}};
    g.palette={{1,0,0,0},{0,1,0,0},{0,0,1,0},{}};
    for (U i=4;i<8;++i) g.bind.push_back({s.vertices[i].position,{},0,0,0,0});
    const Settings cfg{161,97,1,1};
    auto create=[&](){return factory ? factory() : software ? CreateComputeRealtimePathTracer() : liveFactory.Create();};
    auto live=create();
    if (!live || !live->Open(s,g,cfg,uuid)) return 139;
    LiveOptions options;
#ifdef CRY_PATH_TRACING_TEST_RAYS
    U rays=0,ties=0;
#endif
    for (U f=0;f<7;++f)
    {
        const float shift[]={0,.8f,1.1f,.1f,0,.8f,0};
        g.palette[0].w=shift[f];
        g.palette[0].x=f>=4 ? .75f : 1.f;
        options.adaptive=f==2 || f==3;
        options.maxPercent=70;
        live->Configure(options);
        const auto* a=live->RenderMapped(s.camera,g.palette,false);
        const auto& work=live->Stats();
        if (!a || work.width!=(options.adaptive?113:161) || work.builds!=1) return 140;
        if (!software && f && (work.updatedBlas!=U(f==4) || work.movedInstances!=U(f!=4))) return 141;
        auto full=create();
        if (!full->Open(s,g,cfg,uuid)) return 142;
        full->Configure(options);
        const auto* b=full->RenderMapped(s.camera,g.palette,false);
        if (!b) return 143;
        U mid=4*((work.height/2)*work.width+work.width/2);
        if (a[mid+(shift[f]>.4f?1:0)]<180 || std::memcmp(a+mid,b+mid,4) || std::memcmp(a,b,4)) return 144;
#ifdef CRY_PATH_TRACING_TEST_RAYS
        if (software)
        {
            std::vector<Float4> refit, rebuilt;
            if (!ReadComputeTestHits(*live,refit) || !ReadComputeTestHits(*full,rebuilt) ||
                refit.size()!=rebuilt.size() || refit.size()!=work.width*work.height) return 145;
            for (size_t i=0;i<refit.size();++i)
            {
                const auto& u=refit[i]; const auto& v=rebuilt[i];
                if (u.x!=v.x || u.z!=v.z || !(std::abs(u.y-v.y)<=1.e-5f)) return 146;
                // Adjacent triangles on the same planar quad own its edge jointly.
                if (u.w!=v.w)
                {
                    if (U(u.w)/2!=U(v.w)/2) return 147;
                    ++ties;
                }
                ++rays;
            }
        }
#endif
    }
#ifdef CRY_PATH_TRACING_TEST_RAYS
    if (software) std::fprintf(stderr,"PASS %u fixed rays, visibility/distance/material, coplanar ties %u\n",rays,ties);
#endif
    std::fprintf(stderr,"PASS %s transform, scale rebase and 70%% active extent vs fresh acceleration structure\n",
                 factory?"DXR TLAS":software?"Compute":"Vulkan TLAS");
    return 0;
}

// With no explicit lights the only possible path is receiver -> emissive
// panel behind the camera. Move an opaque blocker across that segment
// without moving the visible surface. Neither temporal nor spatial reuse
// may transport radiance through the blocker, even on its first frame.
int TestIndirectOcclusion(const uint8_t* uuid, bool software = false)
{
    Scene scene;
    scene.sky = {};
    scene.materials.resize(3);
    scene.materials[0].albedo = {.55f,.5f,.45f};
    scene.materials[1].emission = {1,.5f,.2f};
    scene.materials[2].albedo = {};
    auto panel = [&](U material, float y, float size)
    {
        Quad(scene,material,{-size,y,-size},{size,y,-size},{size,y,size},{-size,y,size});
    };
    panel(0,2.f,5.f);
    panel(1,-1.f,10.f);
    panel(2,-.25f,14.f);
    const Settings cfg{127,69,1,2};
    LiveGeometry geo;
    geo.staticTriangles = 4;
    geo.palette = {{1,0,0,40},{0,1,0,0},{0,0,1,0},{}};
    for (U i=8; i<12; ++i)
        geo.bind.push_back({scene.vertices[i].position,{},0,0,0,0});
    // The reference snapshot has the blocker at the same initial offset.
    Scene referenceScene=scene;
    for (U i=8;i<12;++i) referenceScene.vertices[i].position.x+=geo.palette[0].w;
    Image oracle;
    auto progressive = CreatePathTracer(software ? Backend::Compute : Backend::Vulkan,uuid);
    Settings quality=cfg;
    quality.filterCPU = false;
    quality.samples=256;
    if (!progressive->Start(std::move(referenceScene),quality) || !Finish(*progressive,oracle) ||
        oracle.samples!=quality.samples || oracle.rgba.size()!=cfg.width*cfg.height*4) return 109;
    progressive.reset();
    auto control = software ? CreateComputeRealtimePathTracer() : liveFactory.Create();
    geo.restirGI = false;
    if (!control->Open(scene,geo,cfg,uuid) || control->Stats().restirGI) return 102;
    auto live = software ? CreateComputeRealtimePathTracer() : liveFactory.Create();
    geo.restirGI = true;
    if (!live->Open(scene,geo,cfg,uuid) || !live->Stats().restirGI ||
        live->Stats().lightReservoirs) return 103;
    auto temporal = software ? CreateComputeRealtimePathTracer() : nullptr;
    if (software)
    {
        if (!temporal || !temporal->Open(scene,geo,cfg,uuid)) return 137;
        LiveOptions diagnostic;
        diagnostic.measureReuse = true;
        live->Configure(diagnostic);
        diagnostic.spatialGI = false;
        temporal->Configure(diagnostic);
    }
    const U modes = software ? 3 : 2;
    uint64_t eligible[3]{}, reused[3]{}, spatial[3]{}, checks[3]{};
    double rms[3]{}, energy[3]{}, error[3]{}, targetMean=0;
    std::vector<double> sum[3], squares[3];
    const U n = cfg.width*cfg.height;
    for (U j=0;j<modes;++j)
    {
        sum[j].resize(n);
        squares[j].resize(n);
    }
    for (U i=0;i<n;++i) targetMean+=double(oracle.rgba[i*4])/n;
    constexpr U samples = 32;
    for (U frame=0;frame<samples+16;++frame)
    {
        const bool block = frame>=samples && frame<samples+4;
        geo.palette[0].w = block ? 0.f : 40.f;
        scene.camera.eye.x = frame>=samples ? (frame-samples)*.008f : 0;
        for (U j=0; j<modes; ++j)
        {
            auto& path = j==2 ? temporal : j ? live : control;
            const auto* image = path->RenderMapped(scene.camera,geo.palette,false);
            if (frame<samples)
            {
                const auto& s = path->Stats();
                eligible[j]+=s.giReceivers;
                reused[j]+=s.temporalMerges;
                spatial[j]+=s.spatialMerges;
                checks[j]+=s.visibilityChecks;
            }
            if (!image) return 104;
            double frameMean=0;
            for (U i=0;i<n;++i)
            {
                const double red=image[4*i];
                if (image[4*i+3]!=255 || (block && red!=0)) return 105;
                frameMean+=red/n;
                if (frame<samples)
                {
                    error[j]+=std::abs(red-oracle.rgba[i*4])/(samples*n);
                    sum[j][i]+=red/samples;
                    squares[j][i]+=red*red/samples;
                }
            }
            if (!block && frameMean<80.) return 106;
            if (frame<samples) energy[j]+=frameMean/samples;
        }
    }
    for (U j=0;j<modes;++j)
    {
        for (U i=0;i<n;++i) rms[j]+=squares[j][i]-sum[j][i]*sum[j][i];
        rms[j]=std::sqrt(rms[j]/n);
    }
    std::fprintf(stderr,"Indirect panel red mean %.4f -> %.4f temporal RMS %.4f -> %.4f\n",
                 energy[0],energy[1],rms[0],rms[1]);
    std::fprintf(stderr,"Indirect panel 256 spp mean %.4f red MAE %.4f -> %.4f\n",
                 targetMean,error[0],error[1]);
    if (error[1]>=error[0]) return 110;
    if (rms[1]>=rms[0] || std::abs(energy[1]/energy[0]-1.)>.10) return 107;
    if (software)
    {
        for (U i : {2u,1u})
        {
            if (!eligible[i] || !reused[i] || !checks[i] || bool(spatial[i])!=(i==1) ||
                rms[i]>=rms[0] || error[i]>=error[0]) return 138;
            std::fprintf(stderr,"GI spatial=%d, eligible=%llu, temporal=%llu, spatial=%llu, visibility=%llu, RMS %.4f MAE %.4f\n",
                i==1,eligible[i],reused[i],spatial[i],checks[i],rms[i],error[i]);
        }
    }
    LiveEnvironment off;
    off.indirect=0;
    live->SetEnvironment(off);
    const auto* dark = live->RenderMapped(scene.camera,geo.palette,false);
    if (!dark || dark[(n/2)*4] || live->Stats().resets!=2) return 108;
    std::fprintf(stderr,"PASS zero-light indirect paths, moving blocker, disocclusion and reset\n");
    return 0;
}
