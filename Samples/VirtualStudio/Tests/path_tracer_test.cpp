// Engine-only API test. No Sandbox, D3D device, studio assets or Python.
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
    puts("PASS deterministic native samples, cancellation and restart");
}
