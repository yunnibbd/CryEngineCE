// Optional live Vulkan session. Geometry and poses use copied values. A
// supported compositor can also consume the output through ISharedFilm.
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
enum class LiveDenoiser : uint32_t { BuiltIn, Reblur, Relax };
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
    bool restirGI = true; // resample indirect paths when per-pixel storage fits
    LiveDenoiser prewarm = LiveDenoiser::BuiltIn; // optional hint, no activation or history allocation
};
enum class DenoiserStatus { Ready, Preparing, Unavailable };

struct LiveStats
{
    uint32_t frame = 0, builds = 0, refits = 0, resets = 0;
    uint32_t parts = 0, dirtyParts = 0, updatedTriangles = 0, paletteBytes = 0;
    uint32_t candidateTriangles = 0, transmissiveTriangles = 0;
    uint32_t skinnedVertices = 0, updatedBlas = 0, opaquePromotions = 0;
    uint32_t sharedParts = 0;
    bool lightReservoirs = false;
    bool restirGI = false, computeOnly = false, earlyGeometry = false;
    double spatialMs = 0; // included in traceMs
    bool directOutput = false, sharedOutput = false;
    double structureMs = 0, traceMs = 0, filterMs = 0;
    double copyMs = 0, waitMs = 0;
    VulkanStats device;
};
// Optional renderer-owned consumer. Borrow these opaque Win32 handles only
// during Import. The consumer must outlive the session. One slot per in-flight
// graphics frame prevents the producer overwriting an outstanding copy.
struct ISharedFilm
{
    static constexpr uint32_t Slots = 3;
    struct Export
    {
        uint8_t device[16], driver[16];
        void* memory;
        void* ready[Slots];
        uint64_t allocationSize, stride;
        uint32_t memoryType;
    };
    // Optional Win64 renderer integration. The graphics owner reserves a
    // compute queue for one live session. No Vulkan types cross the SDK ABI.
    struct NativeQueue
    {
        void* instance;
        void* adapter;
        void* device;
        uint32_t family, index, graphicsFamily;
    };
    virtual ~ISharedFilm() = default;
    virtual const NativeQueue* GetNativeQueue() const { return nullptr; }
    virtual bool BindNativeFilm(void*, void* const*, uint64_t) { return false; }
    virtual bool Import(const Export&) = 0;
    virtual bool Recycle(uint32_t slot) = 0;
};
struct IRealtimePathTracer
{
    virtual ~IRealtimePathTracer() = default;
    // Fixed topology and resolution for a session. GPU resources are owned
    // until destruction. The owner can release the input scene after Open.
    virtual bool Open(const Scene&, const LiveGeometry&, const Settings&, const uint8_t* uuid = nullptr,
                      ISharedFilm* target = nullptr) = 0;
    virtual void SetEnvironment(const LiveEnvironment&) = 0;
    // Change only between completed frames. An unavailable choice keeps the
    // built-in filter available, without rebuilding scene geometry.
    virtual bool SetDenoiser(LiveDenoiser mode) { return mode == LiveDenoiser::BuiltIn; }
    // One outstanding submission per session. Consume the current frame at
    // composition time, without displaying a frame from an older camera pose.
    virtual bool SubmitFrame(const Camera&, const std::vector<Float4>& palette, bool denoise) = 0;
    // A successful shared submission has no host pointer. On the graphics
    // device wait on ready[Stats().frame % Slots] and copy that slot before
    // FinishFrame increments the completed frame count. A private host film
    // instead returns a borrowed pointer valid until the next submission.
    virtual bool FinishFrame(const uint8_t*& pixels) = 0;
    const uint8_t* WaitForFilm()
    {
        const uint8_t* pixels = nullptr;
        return FinishFrame(pixels) ? pixels : nullptr;
    }
    // Borrow a completed RGBA8 film until the next submission or destruction.
    const uint8_t* RenderMapped(const Camera& camera, const std::vector<Float4>& palette, bool denoise)
    {
        return SubmitFrame(camera,palette,denoise) ? WaitForFilm() : nullptr;
    }
    virtual bool Render(const Camera&, const std::vector<Float4>& palette, bool denoise, Image&) = 0;
    virtual const LiveStats& Stats() const = 0;
    // Poll between frames with the latest choice. Preparing keeps the
    // current filter active. SetDenoiser remains synchronous for offline use.
    virtual DenoiserStatus RequestDenoiser(LiveDenoiser mode)
    {
        return SetDenoiser(mode) ? DenoiserStatus::Ready : DenoiserStatus::Unavailable;
    }
};
// Independent sessions may reuse a loader and instance across recaptures.
// The renderer keeps its device alive until all borrowed queues are retired.
struct VulkanInstance;
class LivePathFactory
{
public:
    std::unique_ptr<IRealtimePathTracer> Create();
#ifdef _WIN64
    // The raster renderer uses older Vulkan headers. Do the optional 1.2
    // feature negotiation inside the ray-query library with its own SDK.
    static void* TryCreateDevice(void* instance, void* adapter, const void* info,
                                 const void* allocator, uint32_t& reservedFamily);
#endif
private:
    std::shared_ptr<VulkanInstance> m_instance;
};
std::unique_ptr<IRealtimePathTracer> CreateRealtimePathTracer();
}
