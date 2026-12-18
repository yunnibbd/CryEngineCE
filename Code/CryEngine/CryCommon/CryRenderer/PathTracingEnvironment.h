// Environment multipliers for live ray tracing only. The preset never
// selects a renderer or changes the base values used by raster lighting.
#pragma once

namespace CryPathTracing
{
struct LiveEnvironment
{
    float exposure = 0, sky = 1, sun = 1, sunRadius = 1, local = 1, indirect = 1;
    float history = 48, motionHistory = 12, denoise = 1, detail = .82f;

    float historyDepth = 3.5f; // relative depth mismatch in percent

    // Share names, limits and units between the .env property tree and
    // render-thread CVars. Defaults preserve the captured daylight.
    template<class Visitor>
    void Visit(Visitor visit)
    {
        visit(exposure,      -4.f,  4.f, "r_PathTracingEnvExposure",      "Exposure compensation (EV)");
        visit(sky,            0.f,  4.f, "r_PathTracingEnvSky",           "Sky intensity");
        visit(sun,            0.f,  4.f, "r_PathTracingEnvSun",           "Sun intensity");
        visit(sunRadius,     .1f,  10.f, "r_PathTracingEnvSunRadius",     "Sun disc radius scale");
        visit(local,          0.f,  4.f, "r_PathTracingEnvLocal",         "Local light intensity");
        visit(indirect,       0.f,  2.f, "r_PathTracingEnvIndirect",      "Indirect light intensity");
        visit(denoise,        0.f,  1.f, "r_PathTracingEnvDenoise",       "Denoising strength");
        visit(detail,         0.f,  1.f, "r_PathTracingEnvDetail",        "Moving texture detail");
        visit(history,        0.f, 64.f, "r_PathTracingEnvHistory",       "Still history weight");
        visit(motionHistory,  0.f, 32.f, "r_PathTracingEnvMotionHistory", "Moving history weight");
        visit(historyDepth,  .25f,  8.f, "r_PathTracingEnvHistoryDepth",  "Moving history depth tolerance (%)");
    }
};
}
