// Engine-only API test. Works with both the standalone CPU build and
// CryRenderPathTracing.lib, without Sandbox, studio assets or Python.
#include <CryRenderer/IPathTracer.h>
#include <chrono>
#include <thread>
#include <cstdio>
using namespace CryPathTracing;
Scene Example()
{
    Scene s;
    s.materials.emplace_back();
    s.materials[0].albedo = {.64f, .22f, .13f};
    s.vertices = {{{-2, 2, -2}, {0, -1, 0}}, {{2, 2, -2}, {0, -1, 0}}, {{0, 2, 2}, {0, -1, 0}}};
    s.triangles.push_back({{0, 1, 2}, 0});
    s.lights.push_back({{0, 0, 1}, {6, 6, 6}, .12f});
    return s;
}
int main()
{
    auto p = CreatePathTracer();
    Settings settings = {160, 90, 4, 3, 1, 19, 0};
    if (p->Start({}, settings))
        return 1;
    Image previous;
    for (unsigned threads : {1u, 3u})
    {
        Image film;
        settings.threads = threads;
        if (!p->Start(Example(), settings))
            return 2;
        for (int i = 0; film.samples != settings.samples && i < 5000; ++i)
        {
            if (!p->Poll(film))
                return 3;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        if (film.rgba.size() != 160 * 90 * 4 || film.samples != 4)
            return 4;
        auto c = &film.rgba[(160 * 45 + 80) * 4];
        if (c[0] <= c[1] || c[1] <= c[2] || c[3] != 255)
            return 5;
        if (threads > 1 && film.rgba != previous.rgba)
            return 6;
        previous = film;
    }
    settings.samples = 400;
    if (!p->Start(Example(), settings))
        return 7;
    p->Cancel();
    if (p->Poll(previous))
        return 8;
    settings.samples = 4;
    const auto wait = [](IPathTracer& tracer)
    {
        for (int i = 0; i < 10000 && tracer.IsRunning(); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        return !tracer.IsRunning();
    };
    auto automatic = CreatePathTracer(Backend::Auto);
    Image detected;
    if (!automatic->Start(Example(), settings) || !wait(*automatic) ||
        !automatic->Poll(detected) || detected.samples != settings.samples)
        return 9;
#ifdef _WIN32
    constexpr Backend strictMode = Backend::DXR;
    constexpr Device gpu = Device::DXR, unavailable = Device::NoDXR;
    const char* label = "DXR";
#else
    constexpr Backend strictMode = Backend::Vulkan;
    constexpr Device gpu = Device::Vulkan, unavailable = Device::NoVulkan;
    const char* label = "Vulkan";
#endif
    auto hardware = CreatePathTracer(strictMode);
    Image strict;
    if (!hardware->Start(Example(), settings) || !wait(*hardware))
        return 10;
    if (automatic->GetDevice() == Device::CPU)
    {
        if (detected.rgba != previous.rgba || hardware->GetDevice() != unavailable ||
            hardware->Poll(strict) || strict.samples)
            return 11;
        std::printf("PASS automatic CPU fallback matches CPU, strict %s rejected\n", label);
    }
    else if (automatic->GetDevice() != gpu)
    {
        const Device device = automatic->GetDevice();
        if (device != Device::Compute && device != Device::Vulkan) return 16;
        auto selected = CreatePathTracer(device == Device::Compute ? Backend::Compute : Backend::Vulkan);
        if (!selected->Start(Example(),settings) || !wait(*selected) || !selected->Poll(strict) ||
            selected->GetDevice()!=device || strict.rgba!=detected.rgba) return 17;
        std::printf("PASS automatic fallback matches strict %s\n",device==Device::Compute ? "GPU compute" : "Vulkan");
    }
    else
    {
        if (automatic->GetDevice() != gpu || hardware->GetDevice() != gpu ||
            !hardware->Poll(strict) || strict.samples != settings.samples ||
            strict.rgba.size() != previous.rgba.size() || strict.rgba != detected.rgba)
            return 12;
        const auto* c = &strict.rgba[(160 * 45 + 80) * 4];
        if (c[0] <= c[1] || c[1] <= c[2] || c[3] != 255)
            return 13;
        std::printf("PASS %s hardware, automatic and strict images match\n", label);
    }
    settings.samples = 4096;
    if (!automatic->Start(Example(), settings))
        return 14;
    automatic->RequestCancel();
    if (!wait(*automatic) || automatic->Poll(detected))
        return 15;
    puts("PASS deterministic native samples, cancellation and restart");
}
