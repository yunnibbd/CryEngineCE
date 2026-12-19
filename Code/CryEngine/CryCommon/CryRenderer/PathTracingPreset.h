// Shared by the .env serializer, the editor and the optional path tracing stage.
#pragma once
#include <CryRenderer/PathTracingEnvironment.h>
#include <cstdint>

namespace CryPathTracing
{
struct Preset
{
    enum class ESampling { Performance, Balanced, Quality, Custom, Cinematic };
    enum class EDevice { Auto = 1, CPU = 2, DXR = 3, Vulkan = 4, Compute = 6 };
    enum class EFilter { Off, Compact, EdgeAware };

    // The original live sampling and lighting fields of older files.
    ESampling sampling = ESampling::Balanced;
    int samples = 1;
    bool reuseGI = true, custom = false;
    LiveEnvironment values;

    // Activation belongs to the viewport, never to a level load.
    // An old asset inherits the console. A deliberately disabled override
    // keeps its last authored values, including after a save and reload.
    bool configured = false, live = false, authored = false;
    EDevice device = EDevice::Auto;
    ESampling quality = ESampling::Balanced;
    int stillSamples = 16, bounces = 4, width = 640, textureLimit = 512;
    EFilter filter = EFilter::EdgeAware;
    bool liveDenoise = true;
    int liveFilter = 0;

    bool liveCompute = false, liveDXR = false, adaptive = false, refineStill = true, spatialGI = true;
    int targetFPS = 60, minScale = 50, maxScale = 100;

    int Mode() const { return live ? (liveCompute ? 7 : liveDXR ? 8 : 5) : int(device); }
    static int TextureLimit(int size)
    {
        return size >= 1024 ? 1024 : size >= 512 ? 512 : size >= 256 ? 256 : 128;
    }
    int StillSamples() const
    {
        switch (quality)
        {
        case ESampling::Performance: return 8;
        case ESampling::Balanced:    return 16;
        case ESampling::Quality:     return 32;
        case ESampling::Cinematic:   return 64;
        default:                    return stillSamples;
        }
    }
};

enum class PreviewPhase { Off, Waiting, Capturing, Building, Sampling, Complete, Live, Failed };
struct PreviewStatus
{
    // Bits match r_PathTracing mode numbers. Requested only by the editor.
    uint32_t modes = 0;
    bool nrd = false;
    PreviewPhase phase = PreviewPhase::Off;
    uint32_t device = 0, width = 0, height = 0, completed = 0, target = 0;
    float remainingSeconds = -1;
    uint32_t internalWidth = 0, internalHeight = 0, historyFrames = 0;
    float liveFPS = 0;
    char adapter[256] = {};
    int32_t deviceError = 0;
    bool hostTransfer = false;
};
}
