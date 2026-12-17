// Optional live Vulkan session. Only copied values cross the renderer boundary.
#pragma once
#include <CryRenderer/IPathTracer.h>

namespace CryPathTracing
{
struct Float4 { float x, y, z, w; };

// Dynamic vertices form a suffix of Scene::vertices. Palette offsets are in
// float4s: three world rows, a bind offset, then pairs of real/dual quaternions.
struct LiveVertex
{
    Float3 position, normal;
    uint32_t weights, joints01, joints23, palette;
};
struct LiveGeometry
{
    uint32_t staticTriangles = 0;
    std::vector<LiveVertex> bind;
    std::vector<Float4> palette;
};
struct LiveStats
{
    uint32_t frame = 0, builds = 0, refits = 0, resets = 0;
    double structureMs = 0, traceMs = 0, filterMs = 0;
    VulkanStats device;
};
struct IRealtimePathTracer
{
    virtual ~IRealtimePathTracer() = default;
    // Fixed topology and resolution for a session. GPU resources are owned
    // until destruction. The owner can release the input scene after Open.
    virtual bool Open(const Scene&, const LiveGeometry&, const Settings&, const uint8_t* uuid = nullptr) = 0;
    virtual bool Render(const Camera&, const std::vector<Float4>& palette, bool denoise, Image&) = 0;
    virtual const LiveStats& Stats() const = 0;
};
std::unique_ptr<IRealtimePathTracer> CreateRealtimePathTracer();
}
