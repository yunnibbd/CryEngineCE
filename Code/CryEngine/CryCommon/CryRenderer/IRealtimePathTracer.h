// Optional live Vulkan session. Only copied values cross the renderer boundary.
#pragma once
#include <CryRenderer/IPathTracer.h>
#include <CryRenderer/PathTracingEnvironment.h>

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
    // Optional contiguous, independent partitions of the dynamic suffix in
    // submission order. A triangle and its complete palette belong to one part.
    struct Part { uint32_t triangles, vertices, vectors; };
    uint32_t staticTriangles = 0;
    std::vector<LiveVertex> bind;
    std::vector<Float4> palette;
    std::vector<Part> parts;
    bool hasSun = false; // the first area light represents the solar disk
};
struct LiveStats
{
    uint32_t frame = 0, builds = 0, refits = 0, resets = 0;
    uint32_t parts = 0, dirtyParts = 0, updatedTriangles = 0, paletteBytes = 0;
    uint32_t candidateTriangles = 0, transmissiveTriangles = 0;
    bool directOutput = false;
    double structureMs = 0, traceMs = 0, filterMs = 0;
    double copyMs = 0, waitMs = 0;
    VulkanStats device;
};
struct IRealtimePathTracer
{
    virtual ~IRealtimePathTracer() = default;
    // Fixed topology and resolution for a session. GPU resources are owned
    // until destruction. The owner can release the input scene after Open.
    virtual bool Open(const Scene&, const LiveGeometry&, const Settings&, const uint8_t* uuid = nullptr) = 0;
    virtual void SetEnvironment(const LiveEnvironment&) = 0;
    // One outstanding submission per session. Consume the current frame at
    // composition time, without displaying a frame from an older camera pose.
    virtual bool SubmitFrame(const Camera&, const std::vector<Float4>& palette, bool denoise) = 0;
    virtual const uint8_t* WaitForFilm() = 0;
    // Borrow a completed RGBA8 film until the next submission or destruction.
    const uint8_t* RenderMapped(const Camera& camera, const std::vector<Float4>& palette, bool denoise)
    {
        return SubmitFrame(camera,palette,denoise) ? WaitForFilm() : nullptr;
    }
    virtual bool Render(const Camera&, const std::vector<Float4>& palette, bool denoise, Image&) = 0;
    virtual const LiveStats& Stats() const = 0;
};
std::unique_ptr<IRealtimePathTracer> CreateRealtimePathTracer();
}
