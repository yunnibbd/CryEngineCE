#pragma once
#include <CryRenderer/IRealtimePathTracer.h>
#include <algorithm>

namespace CryPathTracing
{
// Use completed GPU intervals and, when available, the engine's completed
// frame cadence. Geometry, history and film allocations
// retain their maximum capacity. The compositor scales the active rectangle.
struct LiveResolution
{
    LiveOptions options;
    unsigned percent = 100, cooldown = 0, slow = 0, fast = 0;
    double smoothed = 0;

    bool Update(const Settings& capacity, LiveStats& stats)
    {
        const unsigned maximum = options.adaptive ? std::clamp(options.maxPercent,25u,100u) : 100u;
        const unsigned minimum = options.adaptive ? std::clamp(options.minPercent,25u,maximum) : 100u;
        const unsigned old = percent;
        percent = std::clamp(percent,minimum,maximum);
        const double tracedMs = stats.traceMs + stats.filterMs + stats.structureMs + stats.copyMs;
        const double ms = options.frameMs>0 && options.frameMs<5000 ? std::max(tracedMs,options.frameMs) : tracedMs;
        const double target = 1000. / std::clamp(options.fps,15u,240u);
        if (!options.adaptive || percent != old || !stats.frame)
        {
            slow = fast = cooldown = 0;
            smoothed = 0;
        }
        else if (ms > 0 && ms < 10000)
        {
            smoothed = smoothed ? smoothed*.8 + ms*.2 : ms;
            if (cooldown) --cooldown;
            else
            {
                slow = smoothed > target*1.03 && stats.traceMs+stats.filterMs > target*.5 ? slow+1 : 0;
                fast = smoothed < target*.72 ? fast+1 : 0;
                if (slow >= 4) percent = std::max(minimum,percent - (smoothed>2*target ? 15u : 5u));
                if (fast >= 24) percent = std::min(maximum,percent + 5);
            }
        }
        const unsigned width = std::max(1u,(capacity.width*percent+50)/100);
        const unsigned height = std::max(1u,(capacity.height*percent+50)/100);
        if (stats.width == width && stats.height == height) return false;
        if (stats.frame) ++stats.resizes;
        stats.width = width;
        stats.height = height;
        slow = fast = 0;
        cooldown = 12;
        smoothed = 0;
        return true;
    }
};
}
