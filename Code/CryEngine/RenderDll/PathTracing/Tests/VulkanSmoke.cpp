// No project, window, external assets or online services. Exercise the same
// public path tracer as the desktop renderers, including strict device checks.
#include <CryRenderer/IPathTracer.h>
#include <CryRenderer/PathTracingPreset.h>
#include <CryRenderer/IRealtimePathTracer.h>
#include "../SkinOptics.h"
#include "../CharacterTransport.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#ifdef CRY_PATH_TRACING_TEST_RAYS
namespace CryPathTracing { bool ReadComputeTestHits(IRealtimePathTracer&,std::vector<Float4>&); }
#endif
#ifdef CRY_PATH_TRACING_TEST_NATIVE_QUEUE
namespace CryPathTracing { int TestNativeLiveQueue(const Scene&,const Settings&); }
#endif
namespace
{
using namespace CryPathTracing;
using U = uint32_t;
using V = Float3;
using Clock = std::chrono::steady_clock;
LivePathFactory liveFactory;

void Quad(Scene& scene, U material, V a, V b, V c, V d, float tile = 1)
{
    U i = U(scene.vertices.size());
    scene.vertices.insert(scene.vertices.end(), {{a, {}, 0, 0}, {b, {}, tile, 0},
                                                 {c, {}, tile, tile}, {d, {}, 0, tile}});
    scene.triangles.push_back({{i, i+1, i+2}, material});
    scene.triangles.push_back({{i, i+2, i+3}, material});
}

void Sphere(Scene& scene, U material, V centre, float radius)
{
    constexpr U n = 80, m = 40;
    for (U row = 0; row <= m; ++row)
    {
        const float v = float(row)/m, phi = v*3.14159265f;
        for (U col = 0; col <= n; ++col)
        {
            const float u = float(col)/n, theta = u*6.28318531f;
            V normal{std::sin(phi)*std::cos(theta), std::sin(phi)*std::sin(theta), std::cos(phi)};
            V p{centre.x + radius*normal.x, centre.y + radius*normal.y, centre.z + radius*normal.z};
            U i = U(scene.vertices.size());
            scene.vertices.push_back({p, normal, u, v});
            if (row && col)
            {
                if (row > 1) scene.triangles.push_back({{i-n-2, i-1, i-n-1}, material});
                if (row < m) scene.triangles.push_back({{i-1, i, i-n-1}, material});
            }
        }
    }
}

Scene Room()
{
    Scene scene;
    scene.camera.eye = {0, -4.85f, 1.7f};
    scene.camera.forward = {0, .9945219f, -.1045285f};
    scene.camera.up = {0, .1045285f, .9945219f};
    scene.camera.verticalFov = 33;
    scene.sky = {.15f, .18f, .22f};
    scene.materials.resize(7);
    auto& m = scene.materials;
    m[0].albedo = {.68f, .68f, .68f};
    m[1].albedo = {.67f, .09f, .037f};
    m[2].albedo = {.025f, .38f, .40f};
    m[3].width = m[3].height = 2;
    m[3].rgba = {224,218,203,255, 96,99,109,255, 96,99,109,255, 224,218,203,255};
    m[3].roughness = .28f;
    m[4].albedo = {.95f, .67f, .32f};
    m[4].metal = 1;
    m[4].roughness = .16f;
    m[5].surface = Surface::Cornea;
    m[5].albedo = {};
    m[5].roughness = .09f;
    m[6].emission = {5, 4.3f, 3.6f};
    Quad(scene, 3, {-2,-2,0}, {2,-2,0}, {2,2,0}, {-2,2,0}, 6);
    Quad(scene, 0, {-2,2,0}, {2,2,0}, {2,2,2.6f}, {-2,2,2.6f});
    Quad(scene, 0, {-2,-2,2.6f}, {-2,2,2.6f}, {2,2,2.6f}, {2,-2,2.6f});
    Quad(scene, 1, {-2,-2,0}, {-2,2,0}, {-2,2,2.6f}, {-2,-2,2.6f});
    Quad(scene, 2, {2,2,0}, {2,-2,0}, {2,-2,2.6f}, {2,2,2.6f});
    Quad(scene, 6, {-.86f,.14f,2.58f}, {-.86f,1.14f,2.58f}, {.86f,1.14f,2.58f}, {.86f,.14f,2.58f});
    Sphere(scene, 0, {-1.18f,.66f,.63f}, .63f);
    Sphere(scene, 4, {0, .97f, .77f}, .77f);
    Sphere(scene, 5, {.89f, -.23f,.55f}, .55f);
    scene.lights.push_back({{0,.65f,2.46f}, {6.5f,5.8f,5.1f}, .58f});
    scene.lights.push_back({{-.85f,-1.8f,1.94f}, {1,1.2f,1.5f}, .4f});
    return scene;
}

// The front quad has a fully transparent left half. A successful run must
// see the red material behind it on the left and the green one on the right.
Scene Cutout()
{
    Scene s;
    s.materials.resize(2);
    s.materials[0].emission = {1,0,0};
    s.materials[1].emission = {0,1,0};
    s.materials[1].rgba = {255,255,255,0, 255,255,255,255};
    s.materials[1].width = 2;
    s.materials[1].height = 1;
    s.materials[1].cutoff = .5f;
    Quad(s, 0, {-4,2,-4}, {4,2,-4}, {4,2,4}, {-4,2,4});
    Quad(s, 1, {-1,1,-1}, {1,1,-1}, {1,1,1}, {-1,1,1});
    return s;
}

#ifdef CRY_TEST_NRD
// A textile swatch lit only by the sky. The left half alternates every
// two pixels, the right is uniform. The analytic projection lets us check
// signed contrast and newly exposed pixels without a golden image.
int TestReblurReconstruction(const uint8_t* uuid)
{
    Scene scene;
    scene.sky = {.5f,.5f,.5f};
    scene.camera.verticalFov = 53.130102f; // tan(fov/2) = 0.5
    scene.materials.resize(1);
    auto& cloth = scene.materials.front();
    cloth.surface = Surface::Textile;
    cloth.linearColour = true;
    cloth.specular = 0;
    cloth.roughness = .9f;
    cloth.width = 64;
    cloth.height = 1;
    for (U i=0; i<cloth.width; ++i)
    {
        const uint8_t value = i<32 ? ((i&1) ? 70 : 15) : 50;
        cloth.rgba.insert(cloth.rgba.end(),{value,value,value,255});
    }
    Quad(scene,0,{-2,3,-2},{2,3,-2},{2,3,2},{-2,3,2});
    LiveGeometry geo;
    geo.staticTriangles = 2;
    auto live = liveFactory.Create();
    const Settings options{160,96,1,2};
    const bool opened = live->Open(scene,geo,options,uuid);
    if (!opened || !live->SetDenoiser(LiveDenoiser::Reblur))
    {
        std::fprintf(stderr,"REBLUR reconstruction %s failed, VkResult=%d\n",
            opened ? "pipeline" : "open",int(live->Stats().device.result));
        return 79;
    }

    // At three metres one pixel is 1/32 m. Integrate one jitter cycle
    // after warm-up, then pan out and back by two pixels per frame.
    double contrast = 0, drift = 0;
    U edgeSamples = 0;
    std::array<uint8_t,40*56> last{};
    for (U frame=0; frame<88; ++frame)
    {
        const U shift = frame<64 ? 0 : 2*std::min(frame-63,87-frame);
        scene.camera.eye.x = float(shift)/32;
        const auto* film = live->RenderMapped(scene.camera,{},true);
        if (!film || live->Stats().resets!=1 || live->Stats().builds!=1) return 80;
        if (frame<47) continue;
        for (U y=20; y<76; ++y)
        {
            const auto* row = film+4*y*options.width;
            if (frame<64)
            {
                for (U x=0; x<40; ++x)
                {
                    auto& previous = last[(y-20)*40+x];
                    const auto current = row[4*(92+x)+1];
                    if (frame>=48)
                    {
                        drift += std::abs(int(current)-int(previous));
                        contrast += (x&2 ? 1 : -1)*int(row[4*(28+x)+1]);
                    }
                    previous = current;
                }
            }
            else
            {
                const U edge = 144-shift;
                const auto* inside = row+4*(edge-4);
                const auto* outside = row+4*(edge+3);
                if (inside[3]!=255 || outside[3]!=255 || inside[1]<20 || outside[1]<165 ||
                    int(outside[1])-int(inside[1])<40)
                {
                    std::fprintf(stderr,"REBLUR edge frame %u y %u: %u -> %u\n",frame,y,U(inside[1]),U(outside[1]));
                    return 81;
                }
                ++edgeSamples;
            }
        }
    }
    contrast /= 20*56*16;
    drift /= 40*56*16;
    std::fprintf(stderr,"REBLUR textile contrast=%.3f frame_delta=%.3f edge_pairs=%u\n",contrast,drift,edgeSamples);
    if (contrast<10 || drift>2) return 82;
    std::fprintf(stderr,"PASS REBLUR texture, temporal stability and two-way disocclusion\n");
    return 0;
}
#endif

bool Finish(IPathTracer& tracer, Image& out)
{
    const auto end = Clock::now() + std::chrono::seconds(60);
    while (tracer.IsRunning() && Clock::now() < end)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    return !tracer.IsRunning() && tracer.Poll(out);
}

bool Match(const Image& a, const Image& b, double tolerance)
{
    if (a.rgba.empty() || a.rgba.size() != b.rgba.size()) return false;
    double error = 0;
    for (size_t i = 0; i < a.rgba.size(); ++i)
    {
        if (i%4 == 3 && (b.rgba[i] != 255 || a.rgba[i] != 255)) return false;
        error += std::abs(int(a.rgba[i])-int(b.rgba[i]));
    }
    const double mae = error / (a.rgba.size()/4*3);
    std::fprintf(stderr, "mean_abs_rgb_error=%.3f/255\n", mae);
    return mae <= tolerance;
}

#include "LiveScenes.inl"
#include "SoftwareTest.inl"
#include "CrossBackendTest.inl"
#include "SkinMaterialTest.inl"
#include "CharacterTransportTest.inl"
} // namespace

int main(int argc, char** argv)
{
    using namespace CryPathTracing;
    // The shared test fixture owns a Vulkan loader and instance. Dispose of
    // them while the main thread and ordinary library lifetime are still
    // active, including on early assertion/test failures.
    struct ReleaseLiveFactory
    {
        ~ReleaseLiveFactory() { liveFactory = LivePathFactory{}; }
    } releaseLiveFactory;
    if (argc>=3 && !std::strcmp(argv[1],"--cross-live")) return CrossBackend(argc,argv);
    if (argc==2 && !std::strcmp(argv[1],"--skin-cpu")) return TestSkinMaterial(Backend::CPU,Device::CPU);
    if (argc==2 && !std::strcmp(argv[1],"--skin-compute")) return TestSkinMaterial(Backend::Compute,Device::Compute);
    if (argc==2 && !std::strcmp(argv[1],"--skin-vulkan")) return TestSkinMaterial(Backend::Vulkan,Device::Vulkan);
    if (argc==2 && !std::strcmp(argv[1],"--skin-dxr")) return TestSkinMaterial(Backend::DXR,Device::DXR);
    if (argc==2 && !std::strcmp(argv[1],"--optics-cpu")) return TestCharacterTransport(Backend::CPU,Device::CPU);
    if (argc==2 && !std::strcmp(argv[1],"--optics-compute")) return TestCharacterTransport(Backend::Compute,Device::Compute);
    if (argc==2 && !std::strcmp(argv[1],"--optics-vulkan")) return TestCharacterTransport(Backend::Vulkan,Device::Vulkan);
    if (argc==2 && !std::strcmp(argv[1],"--optics-dxr")) return TestCharacterTransport(Backend::DXR,Device::DXR);
    if (argc==2 && !std::strcmp(argv[1],"--compute")) return TestCompute(false,false);
    if (argc==2 && !std::strcmp(argv[1],"--compute-bench")) return TestCompute(true,false);
    if (argc==2 && !std::strcmp(argv[1],"--expect-cpu")) return TestCompute(false,true);
    bool fallback = false, write = false, high = false;
    std::array<uint8_t,16> id{};
    const uint8_t* uuid = nullptr;
    for (int i = 1; i < argc; ++i)
    {
        if (!std::strcmp(argv[i], "--expect-no-rt")) fallback = true;
        else if (!std::strcmp(argv[i], "--rgba")) write = true;
        else if (!std::strcmp(argv[i], "--quality")) high = true;
        else if (!std::strcmp(argv[i], "--uuid") && ++i < argc && std::strlen(argv[i]) == 32)
        {
            for (size_t j = 0; j < 32; ++j)
            {
                const char c = argv[i][j];
                const int v = c >= '0' && c <= '9' ? c-'0' : c >= 'A' && c <= 'F' ? c-'A'+10 :
                              c >= 'a' && c <= 'f' ? c-'a'+10 : -1;
                if (v < 0) return 2;
                id[j/2] = uint8_t((id[j/2] << 4) | v);
            }
            uuid = id.data();
        }
        else return 2;
    }
    Settings cfg{83, 49, 2, 1, 2};
    cfg.filterCPU = false;
    auto tracer = CreatePathTracer(Backend::Vulkan, uuid);
    auto automatic = CreatePathTracer(Backend::VulkanAuto, uuid);
    auto cpu = CreatePathTracer(Backend::CPU);
    Image reference, image, autoImage;
    if (!cpu->Start(Cutout(), cfg) || !Finish(*cpu, reference)) return 3;
    if (!tracer->Start(Cutout(), cfg)) return 4;
    const bool ok = Finish(*tracer, image);
    const auto info = tracer->GetVulkanStats();
    std::fprintf(stderr, "adapter=%s vendor=%04x device=%04x api=%u.%u.%u state=%u result=%d\n",
        info.adapter, info.vendor, info.device, info.apiVersion >> 22, (info.apiVersion >> 12) & 1023,
        info.apiVersion & 4095, U(tracer->GetDevice()), info.result);
    if (!automatic->Start(Cutout(), cfg) || !Finish(*automatic, autoImage)) return 5;
    if (fallback)
    {
        if (ok || tracer->GetDevice() != Device::NoVulkan || !image.rgba.empty()) return 6;
        const Device chosen = automatic->GetDevice();
        if (chosen == Device::CPU)
        {
            if (autoImage.rgba != reference.rgba) return 6;
        }
        else
        {
            if (uuid || (chosen != Device::Compute && chosen != Device::DXR)) return 6;
            auto check = CreatePathTracer(chosen == Device::Compute ? Backend::Compute : Backend::DXR);
            Image selected;
            if (!check->Start(Cutout(),cfg) || !Finish(*check,selected) || check->GetDevice()!=chosen ||
                autoImage.rgba!=selected.rgba || !Match(reference,selected,.5)) return 6;
        }
        auto live = liveFactory.Create();
        LiveGeometry geometry;
        geometry.staticTriangles = 4;
        if (live && live->Open(Cutout(), geometry, cfg, uuid)) return 26;
        std::fprintf(stderr, "PASS strict Vulkan rejected, verified automatic fallback to %s\n",
                     chosen == Device::Compute ? "GPU compute" : chosen == Device::DXR ? "DXR" : "CPU");
        return 0;
    }
    if (!ok || tracer->GetDevice() != Device::Vulkan || automatic->GetDevice() != Device::Vulkan ||
        info.result || !info.dispatches || (uuid && std::memcmp(uuid, info.uuid, 16)) ||
        image.rgba != autoImage.rgba || !Match(reference, image, .5)) return 7;
    if (image.rgba[4*cfg.width*20+4*10] < 180 || image.rgba[4*cfg.width*20+4*70+1] < 180) return 8;
    std::fprintf(stderr, "PASS automatic and strict Vulkan, non-aligned extent, cutout red/green hits\n");

    {
        // Interleave the primitives before packing. The new hit IDs must
        // still address the matching material and respect alpha cutouts.
        Scene scene = Cutout();
        std::swap(scene.triangles[0],scene.triangles[3]);
        // Rejected imports (e.g. the viewport uses another adapter) must
        // leave a usable mapped session, without attempting to reuse a slot.
        struct RejectFilm final : ISharedFilm
        {
            bool attempted = false, recycled = false;
            bool Import(const Export&) override { attempted = true; return false; }
            bool Recycle(uint32_t) override { recycled = true; return false; }
        } rejected;
        auto live = liveFactory.Create();
        LiveGeometry geo;
        geo.staticTriangles = 4;
        if (!live->Open(scene,geo,cfg,uuid,&rejected) || live->Stats().candidateTriangles!=2 ||
            live->Stats().sharedOutput) return 35;
        auto film = live->RenderMapped(scene.camera,{},false);
        if (!film || film[4*(20*cfg.width+10)]<180 || film[4*(20*cfg.width+70)+1]<180) return 36;
        LiveEnvironment dim;
        dim.exposure = -4;
        live->SetEnvironment(dim);
        film = live->RenderMapped(scene.camera,{},false);
        if (!film || film[4*(20*cfg.width+10)]>=120 || live->Stats().resets!=2) return 41;
        live->SetEnvironment(dim);
        if (!live->RenderMapped(scene.camera,{},false) || live->Stats().resets!=2) return 42;
        live->SetEnvironment({});
        film = live->RenderMapped(scene.camera,{},false);
        if (!film || film[4*(20*cfg.width+10)]<180 || live->Stats().builds!=1 || live->Stats().resets!=3) return 43;
        if (rejected.recycled) return 44;
        std::fprintf(stderr,"PASS mapped fallback, external import %s\n",rejected.attempted?"declined":"unavailable");
        // Primary rays see the receiver. An off-axis pane intersects only
        // the rays towards the light: it must not shadow the receiver.
        scene = {};
        scene.materials.resize(2);
        scene.materials[1].surface = Surface::Cornea;
        Quad(scene,0,{-3,2,-3},{3,2,-3},{3,2,3},{-3,2,3});
        Quad(scene,1,{.8f,1,-1},{1.2f,1,-1},{1.2f,1,1},{.8f,1,1});
        scene.lights.push_back({{2,0,0},{40,40,40},.01f});
        live = liveFactory.Create();
        if (!live->Open(scene,geo,cfg,uuid) || live->Stats().transmissiveTriangles!=2 ||
            live->Stats().candidateTriangles) return 37;
        const U center = 4*((cfg.height/2)*cfg.width+cfg.width/2);
        film = live->RenderMapped(scene.camera,{},false);
        if (!film || film[center]<160) return 38;
        LiveEnvironment unlit;
        unlit.local = 0;
        live->SetEnvironment(unlit);
        film = live->RenderMapped(scene.camera,{},false);
        if (!film || film[center]>5) return 44;
        geo.hasSun = true;
        live = liveFactory.Create();
        if (!live->Open(scene,geo,cfg,uuid)) return 45;
        live->SetEnvironment(unlit);
        film = live->RenderMapped(scene.camera,{},false);
        if (!film || film[center]<160) return 46;
        unlit.sun = 0;
        live->SetEnvironment(unlit);
        film = live->RenderMapped(scene.camera,{},false);
        if (!film || film[center]>5) return 47;
        std::fprintf(stderr,"PASS live environment exposure, local vs sun, reset and resident reuse\n");
        scene.materials[1].surface = Surface::Opaque;
        live = liveFactory.Create();
        if (!live->Open(scene,geo,cfg,uuid)) return 39;
        film = live->RenderMapped(scene.camera,{},false);
        if (!film || film[center]>5) return 40;
        std::fprintf(stderr,"PASS live interleaved cutout, transmissive shadow mask and opaque blocker\n");
    }

    // Keep one static and one moving mesh in distinct BLAS. A camera
    // change must not trigger a refit; a palette edit must reveal the rear quad.
    {
        auto live = liveFactory.Create();
        Scene scene = Cutout();
        // Remove stochastic coverage from the motion check. Cutouts are checked above.
        scene.materials[1].rgba[3] = 255;
        LiveGeometry geo;
        geo.staticTriangles = 2;
        geo.palette = {{1,0,0,0},{0,1,0,0},{0,0,1,0},{},{0,0,0,1},{}};
        for (size_t v = 4; v < scene.vertices.size(); ++v)
            geo.bind.push_back({scene.vertices[v].position,{},255,0,0,0});
        Image frame;
        cfg.samples = 1;
        const U p = 4*(20*cfg.width+70);
        if (!live || !live->Open(scene,geo,cfg,uuid))
        {
            std::fprintf(stderr, "live open failed result=%d\n",live?live->Stats().device.result:-1);
            return 21;
        }
        if (!live->Render(scene.camera,geo.palette,true,frame)) {
            std::fprintf(stderr, "live trace failed result=%d\n",live->Stats().device.result);
            return 21;
        }
        if (frame.rgba[p+1]<180) {
            for (unsigned x=0; x<cfg.width; ++x)
            {
                U j=4*(20*cfg.width+x);
                std::fprintf(stderr,"%c",frame.rgba[j+1]>180?'G':frame.rgba[j]>180?'R':'_');
            }
            std::fprintf(stderr,"\\n");
            std::fprintf(stderr, "unexpected live foreground pixel %d %d %d\n",frame.rgba[p],frame.rgba[p+1],frame.rgba[p+2]);
            return 21;
        }
        auto camera = scene.camera;
        camera.eye.x += .01f;
        if (!live->Render(camera,geo.palette,true,frame) || live->Stats().refits != 0 ||
            live->Stats().builds != 1 || live->Stats().resets != 1) return 22;
        geo.palette[5].x = 2.f; // dual quaternion translation by four metres
        if (!live->Render(camera,geo.palette,true,frame) || frame.rgba[p]<180 || frame.rgba[p+1]>25 ||
            live->Stats().refits != 1) return 23;
        camera.eye.z += 2;
        if (!live->Render(camera,geo.palette,true,frame) || live->Stats().resets!=2) return 24;
        if (!live->Render(camera,geo.palette,false,frame) || live->Stats().resets!=3) return 25;
        std::fprintf(stderr,"PASS live residency, BLAS/TLAS refit, disocclusion, camera cut, filter toggle\n");
    }
    {
        // Two independently moving draws. The first quad must keep its last
        // pose when the second moves, including through the borrowed-film API.
        auto live = liveFactory.Create();
        Scene scene = Cutout();
        scene.materials[1].rgba[3] = 255;
        LiveGeometry geo;
        geo.palette = {{1,0,0,0},{0,1,0,0},{0,0,1,0},{},{1,0,0,0},{0,1,0,0},{0,0,1,0},{}};
        geo.parts = {{2,4,4},{2,4,4}};
        for (U v=0;v<8;++v) geo.bind.push_back({scene.vertices[v].position,{},0,0,0,v<4 ? 0u : 4u});
        const U p = 4*(20*cfg.width+70);
        if (!live->Open(scene,geo,cfg,uuid)) return 27;
        auto render = [&]() {return live->RenderMapped(scene.camera,geo.palette,true);};
        const auto* initial = render();
        if (!initial || initial[p+1]<180 || live->Stats().parts!=2 || live->Stats().dirtyParts) return 28;
        geo.palette[4].w = 4;
        if (live->WaitForFilm() || !live->SubmitFrame(scene.camera,geo.palette,true) ||
            live->SubmitFrame(scene.camera,geo.palette,true)) return 34;
        const auto* moved = live->WaitForFilm();
        if (!moved || moved[p]<180 || moved[p+1]>25 || live->Stats().dirtyParts!=1 ||
            live->Stats().updatedTriangles!=2 || live->Stats().paletteBytes!=64) return 29;
        geo.palette[0].w = .01f;
        const auto* next = render();
        if (!next || next[p]<180 || live->Stats().dirtyParts!=1 || live->Stats().refits!=2) return 30;
        if (!render() || live->Stats().dirtyParts || live->Stats().paletteBytes || live->Stats().refits!=2) return 31;
        geo.palette[4].w = 0;
        geo.palette[0].w = 0;
        const auto* restored = render();
        if (!restored || restored[p+1]<180 || live->Stats().dirtyParts!=2 || live->Stats().refits!=3) return 32;
        // Crossing partition boundaries would give stale motion vectors.
        scene.triangles[0].i[0]=4;
        if (liveFactory.Create()->Open(scene,geo,cfg,uuid)) return 33;
        std::fprintf(stderr,"PASS borrowed output, zero/one/two dirty BLAS, invalid partition rejected\n");
    }
#ifdef CRY_TEST_NRD
    // Cold and prefetched paths must honour the same explicit selection.
    // The prefetch must never change the active filter or its history.
    for (auto hint : {LiveDenoiser::BuiltIn,LiveDenoiser::Reblur})
    {
        Scene room = Room();
        LiveGeometry geo;
        geo.prewarm = hint;
        geo.staticTriangles = U(room.triangles.size());
        auto live = liveFactory.Create();
        if (!live->Open(room,geo,{161,93,1,4,19},uuid)) return 70;
        auto draw = [&] { return live->RenderMapped(room.camera,{},true)!=nullptr; };
        if (!draw()) return 71;
        const U resets = live->Stats().resets;
        auto state = live->RequestDenoiser(LiveDenoiser::Reblur);
        if (state==DenoiserStatus::Preparing)
        {
            if (live->RequestDenoiser(LiveDenoiser::BuiltIn)!=DenoiserStatus::Ready ||
                !draw() || live->Stats().resets!=resets) return 72;
        }
        const auto timeout = Clock::now()+std::chrono::seconds(15);
        while (state==DenoiserStatus::Preparing)
        {
            if (Clock::now()>timeout || !draw() || live->Stats().resets!=resets) return 73;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            state = live->RequestDenoiser(LiveDenoiser::Reblur);
        }
        if (state!=DenoiserStatus::Ready || !draw() || live->Stats().resets!=resets+1) return 74;
        for (U i=0; i<4; ++i)
        {
            const auto next = (i&1) ? LiveDenoiser::Reblur : LiveDenoiser::BuiltIn;
            if (live->RequestDenoiser(next)!=DenoiserStatus::Ready || !draw() ||
                live->Stats().resets!=resets+i+2 || live->Stats().builds!=1) return 75;
        }
        if (live->RequestDenoiser(LiveDenoiser::Relax)==DenoiserStatus::Unavailable) return 76;
        live.reset(); // retire a device with a possible compile in progress
        std::fprintf(stderr,"PASS background NRD (prefetch %u), superseded request, warm reuse, history reset, teardown\n",unsigned(hint));
    }
    // Exercise the production SPIR-V and both SDK histories in one session.
    // Neither a camera cut nor changing the denoiser may rebuild the BLAS.
    for (U spp : {1u,4u})
    {
        Scene room = Room();
        LiveGeometry geo;
        geo.staticTriangles = U(room.triangles.size());
        auto live = liveFactory.Create();
        geo.prewarm = LiveDenoiser::Relax;
        const Settings options{161,93,spp,4,19};
        if (!live->Open(room,geo,options,uuid)) return 61;
        Camera camera = room.camera;
        for (auto mode : {LiveDenoiser::Reblur,LiveDenoiser::Relax,LiveDenoiser::BuiltIn})
        {
            if (!live->SetDenoiser(mode))
            {
                std::fprintf(stderr,"NRD selection %u failed: %d\n",U(mode),int(live->Stats().device.result));
                return 62;
            }
            const U old = live->Stats().resets;
            for (U f=0; f<36; ++f)
            {
                camera.eye.x = f>=24 ? .01f*float(f-23) : 0.f;
                if (!live->SubmitFrame(camera,{},true) || live->SetDenoiser(mode)) return 63;
                const auto* rgba = live->WaitForFilm();
                if (!rgba || live->Stats().resets!=old+1 || live->Stats().builds!=1) return 64;
                U sum = 0;
                for (U i=0; i<options.width*options.height; ++i)
                {
                    if (rgba[i*4+3]!=255) return 65;
                    sum += rgba[i*4]+rgba[i*4+1]+rgba[i*4+2];
                }
                const float avg = float(sum)/(options.width*options.height*3);
                if (f==23) std::fprintf(stderr,"mode %u spp %u mean %.2f filter %.3f ms\n",U(mode),spp,avg,live->Stats().filterMs);
                if (!(avg>12.f && avg<245.f)) return 66;
            }
            camera.eye.x = -2.f;
            if (!live->RenderMapped(camera,{},true) || live->Stats().resets!=old+2) return 67;
            if (!live->RenderMapped(camera,{},false) || live->Stats().resets!=old+3) return 68;
            if (mode==LiveDenoiser::Reblur)
            {
                // Turn away from the room. Check the sky-only path, including
                // partial edge tiles and the alpha that RGB captures discard.
                Camera sky = camera;
                sky.forward = {0,-1,0};
                sky.right = {-1,0,0};
                sky.up = {0,0,1};
                for (U step=0; step<3; ++step)
                {
                    sky.eye.x += .02f;
                    const auto* image = live->RenderMapped(sky,{},true);
                    if (!image || live->Stats().resets!=old+4) return 77;
                    for (U i=0; i<options.width*options.height; ++i)
                    {
                        const auto* pixel = image+4*i;
                        if (pixel[3]!=255 || !pixel[0] || pixel[0]>=pixel[1] || pixel[1]>=pixel[2])
                        {
                            std::fprintf(stderr,"Unexpected REBLUR sky at %u spp pixel %u: %u %u %u %u\n",
                                spp,i,U(pixel[0]),U(pixel[1]),U(pixel[2]),U(pixel[3]));
                            return 78;
                        }
                    }
                }
                std::fprintf(stderr,"PASS opaque REBLUR sky, camera cut and pan, %u spp\n",spp);
            }
        }
        std::fprintf(stderr,"PASS NRD REBLUR, RELAX, built-in, camera cut, %u spp, odd extent\n",spp);
    }
#endif
    // Check the shader input, not just the environment readback. The same
    // seed and cold frame must agree, then the two depth gates must give
    // different weights on the moving curved surfaces in the room.
    {
        Scene scene = Room();
        LiveGeometry geo;
        geo.staticTriangles = U(scene.triangles.size());
        const Settings cfg{127,69,1,2,19};
        const U pixels = cfg.width*cfg.height;
        auto strict = liveFactory.Create(), loose = liveFactory.Create();
        if (!strict->Open(scene,geo,cfg,uuid) || !loose->Open(scene,geo,cfg,uuid)) return 81;
        LiveEnvironment env;
        env.historyDepth = .25f;
        strict->SetEnvironment(env);
        env.historyDepth = 8.f;
        loose->SetEnvironment(env);
        auto camera = scene.camera;
        U changed = 0;
        for (U i=0; i<8; ++i)
        {
            camera.eye.x = scene.camera.eye.x + .019f*i;
            const auto* a = strict->RenderMapped(camera,{},true);
            const auto* b = loose->RenderMapped(camera,{},true);
            if (!a || !b || strict->Stats().resets!=1 || loose->Stats().resets!=1) return 82;
            for (U p=0; p<pixels; ++p)
                changed += std::memcmp(a+4*p,b+4*p,3)!=0;
            if (!i && changed) return 83;
        }
        if (!changed) return 84;
        strict->SetEnvironment(env);
        if (!strict->RenderMapped(camera,{},true) || strict->Stats().resets!=2 || strict->Stats().builds!=1) return 85;
        std::fprintf(stderr,"PASS history depth gates, identical cold frame, %u changed pixel samples on pan, one reset without rebuild\n",changed);
    }
    // Place the boundary just left of the centre ray (less than one 1/256
    // jitter step) to avoid a hit exactly on a triangle edge. Each complete
    // 16-frame jitter cycle then sees red and blue equally.
    // Half radiance maps to 205 after exposure, filmic mapping and gamma.
    {
        Scene scene;
        scene.materials.resize(2);
        scene.materials[0].emission = {1,0,0};
        scene.materials[1].emission = {0,0,1};
        Quad(scene,0,{-5,3,-5},{5,3,-5},{5,3,5},{-5,3,5});
        constexpr float split = -0.00003f;
        Quad(scene,1,{-5,2,-5},{split,2,-5},{split,2,5},{-5,2,5});
        LiveGeometry geo;
        geo.staticTriangles = 4;
        for (U samples : {1u,4u})
        {
            auto live = liveFactory.Create();
            const Settings options{83,49,samples,1,1};
            if (!live->Open(scene,geo,options,uuid)) return 57;
            const uint8_t* image = nullptr;
            for (U i=0; i<32; ++i)
            {
                image = live->RenderMapped(scene.camera,{},true);
                if (!image) return 58;
                if ((i+1)%16) continue;
                for (U y=0; y<options.height; ++y)
                {
                    const auto* edge = image+4*(y*options.width+options.width/2);
                    if (std::abs(int(edge[0])-205)>2 || edge[1] || std::abs(int(edge[2])-205)>2 ||
                        edge[-4] || edge[-2]<225 || edge[4]<225 || edge[6])
                    {
                        std::fprintf(stderr,"Unexpected edge at %u spp row %u: %u %u %u\n",samples,y,
                            U(edge[0]),U(edge[1]),U(edge[2]));
                        return 59;
                    }
                }
            }
            // A cut must start a new integral without a ghost of the boundary.
            auto camera = scene.camera;
            camera.eye.x = 2;
            image = live->RenderMapped(camera,{},true);
            if (!image || live->Stats().resets!=2 || image[4*(options.width/2)+2]) return 60;
        }
        std::fprintf(stderr,"PASS stationary half coverage, adjacent pixels, 1 and 4 spp, camera cut\n");
    }
    // The single-light specialization must agree with the general loop.
    // Use an inert second light on the last bounce and a non-power-of-two
    // map. The odd extent also exercises the partial filter tiles.
    for (U samples : {1u, 4u})
    {
        Scene scene;
        scene.materials.resize(1);
        auto& material = scene.materials.front();
        material.width = 3;
        material.height = 1;
        material.rgba = {210,115,92,255, 33,26,17,255, 104,91,34,255};
        Quad(scene,0,{-4,2,-4},{4,2,-4},{4,2,4},{-4,2,4},4);
        scene.lights.push_back({{0,-1,1},{16,14,13},.15f});
        const Settings options{83,49,samples,1,1};
        LiveGeometry geo;
        geo.staticTriangles = 2;
        auto specialized = liveFactory.Create();
        auto general = liveFactory.Create();
        if (!specialized->Open(scene,geo,options,uuid)) return 51;
        scene.lights.push_back({{3,-1,0},{0,0,0},.1f});
        if (!general->Open(scene,geo,options,uuid)) return 52;
        for (bool filter : {false,true,true})
        {
            const auto* a = specialized->RenderMapped(scene.camera,{},filter);
            const auto* b = general->RenderMapped(scene.camera,{},filter);
            if (!a || !b) return 53;
            U peak = 0;
            for (U i = 0; i < options.width*options.height*4; ++i)
            {
                if (std::abs(int(a[i])-int(b[i])) > 1) return 54;
                if ((i&3) == 3)
                {
                    if (a[i]!=255 || b[i]!=255) return 55;
                }
                else peak = std::max(peak,U(a[i]));
            }
            if (peak < 32) return 56;
        }
    }
    std::fprintf(stderr,"PASS single vs general lighting, odd extent, 1 and 4 spp, raw and filtered\n");
    cfg = {192,108,8,4,2};
    cfg.filterCPU = false;
    reference = {};
    image = {};
    if (!tracer->Start(Room(), cfg) || !Finish(*tracer, image) || !cpu->Start(Room(), cfg) ||
        !Finish(*cpu, reference) || !Match(reference, image, 2.0)) return 9;
    std::fprintf(stderr, "PASS textured room vs CPU, 192x108, 8 spp, 4 bounces\n");

    cfg = {960,540,4096,4,2};
    if (!tracer->Start(Room(), cfg)) return 10;
    Image partial;
    const auto limit = Clock::now() + std::chrono::seconds(15);
    while (tracer->IsRunning() && Clock::now() < limit && tracer->Poll(partial) && !partial.samples)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    tracer->RequestCancel();
    tracer->Cancel();
    if (!partial.samples || partial.samples == cfg.samples || tracer->Poll(partial) || tracer->IsRunning()) return 11;
    std::fprintf(stderr, "PASS cancel after %u spp\n", partial.samples);

    cfg.samples = high ? 1024 : 32;
    auto scene = Room();
    const size_t triangles = scene.triangles.size();
    const auto started = Clock::now();
    image = {};
    if (!tracer->Start(std::move(scene), cfg) || !Finish(*tracer, image) || tracer->GetDevice() != Device::Vulkan ||
        image.samples != cfg.samples || image.rgba.size() != 4*cfg.width*cfg.height) return 12;
    const double elapsed = std::chrono::duration<double, std::milli>(Clock::now()-started).count();
    const auto stats = tracer->GetVulkanStats();
    if (stats.result || stats.dispatches < cfg.samples || partial.rgba == image.rgba || (uuid && std::memcmp(uuid, stats.uuid, 16))) return 13;
    std::fprintf(stderr, "PASS restart %ux%u %u spp %u bounces %zu triangles %u dispatches build_ms=%.3f trace_ms=%.3f wall_ms=%.3f\n",
        cfg.width, cfg.height, cfg.samples, cfg.bounces, triangles, stats.dispatches, stats.buildMs, stats.traceMs, elapsed);
    // Adjacent-pixel differences on the flat back wall should fall as the
    // progressive sum converges. This also catches a reset between GPU passes.
    auto noise = [&](const Image& sample) {
        double error = 0;
        for (U y = 90; y < 145; ++y)
            for (U x = 268; x < 360; ++x)
            {
                const U p = 4*(y*cfg.width+x);
                error += std::abs(int(sample.rgba[p+1])-int(sample.rgba[p+5]));
            }
        return error/(55*92);
    };
    std::fprintf(stderr, "wall_neighbor_delta start=%.3f final=%.3f\n", noise(partial), noise(image));
    if (noise(image) >= noise(partial)) return 15;
    if (const int error = TestAlphaFootprints(uuid)) return error;
    if (const int error = TestInstanceChanges(uuid)) return error;
    if (const int error = TestLiveTransform(uuid,false)) return error;
    if (const int error = TestDeformedHDRFilm(uuid,false)) return error;
    if (const int error = TestSparseSkinning(uuid)) return error;
    if (const int error = TestLightSampling(uuid)) return error;
    if (const int error = TestLiveLightChanges(uuid)) return error;
    if (const int error = TestIndirectOcclusion(uuid)) return error;
#ifdef CRY_TEST_NRD
    if (const int error = TestReblurReconstruction(uuid)) return error;
#endif
    if (write)
    {
#ifdef _WIN32
        _setmode(_fileno(stdout), _O_BINARY);
#endif
        if (std::fwrite(image.rgba.data(), 1, image.rgba.size(), stdout) != image.rgba.size()) return 14;
    }
    return 0;
}
