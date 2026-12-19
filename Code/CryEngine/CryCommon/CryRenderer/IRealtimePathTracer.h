// Optional live Vulkan session. Geometry and poses use copied values. A
// supported compositor can also consume the output through ISharedFilm.
#pragma once
#include <CryRenderer/IPathTracer.h>
#include <algorithm>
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
    // A relative offset to two float4s containing the actual deformed
    // local position/UV and normal/UV. Zero uses the immutable bind mesh.
    uint32_t deformed = 0;
    uint32_t linear = 0;
    uint32_t extraWeights = 0, extraJoints01 = 0, extraJoints23 = 0;

    uint32_t Weight(uint32_t slot) const
    {
        return (((slot < 4 ? weights : extraWeights) >> (8 * (slot & 3))) & 255);
    }
    uint32_t Joint(uint32_t slot) const
    {
        const uint32_t pair = slot < 4 ? ((slot & 2) ? joints23 : joints01) :
                                       ((slot & 2) ? extraJoints23 : extraJoints01);
        return (pair >> (16 * (slot & 1))) & 65535;
    }
    uint32_t Vectors() const
    {
        uint32_t size = deformed ? std::max(4u, deformed + 2) : 4u;
        for (uint32_t j = 0; j < 8; ++j)
            if (Weight(j)) size = std::max(size, 6u + 2 * Joint(j));
        return size;
    }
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
    bool rigidInstances = false; // permit TLAS-only movement for independent rigid partitions
    bool linearFilm = false; // HDR RGBA16F for compositing before engine tone mapping
    bool dynamicLights = false; // renderer supplies the current view's emitters each frame
};
enum class DenoiserStatus { Ready, Preparing, Unavailable };
struct LiveOptions
{
    bool adaptive = false, refineStill = true, spatialGI = true;
    uint32_t fps = 60, minPercent = 50, maxPercent = 100;
    bool measureReuse = false; // opt-in diagnostics for the software integrator
    // Optional completed-frame interval from the engine compositor. Zero
    // retains the pure-GPU budget used by offline and standalone callers.
    double frameMs = 0;
};

struct LiveStats
{
    uint32_t width = 0, height = 0, history = 0, resizes = 0;
    uint32_t frame = 0, builds = 0, refits = 0, resets = 0;
    uint32_t parts = 0, dirtyParts = 0, updatedTriangles = 0, paletteBytes = 0;
    uint32_t candidateTriangles = 0, transmissiveTriangles = 0;
    uint32_t skinnedVertices = 0, updatedBlas = 0, opaquePromotions = 0;
    uint32_t rebuiltBlas = 0, rebuiltTriangles = 0;
    uint32_t sharedParts = 0;
    uint32_t movedInstances = 0;
    bool lightReservoirs = false;
    bool restirGI = false, computeOnly = false, earlyGeometry = false;
    double spatialMs = 0; // included in traceMs
    bool directOutput = false, sharedOutput = false, linearFilm = false;
    double structureMs = 0, traceMs = 0, filterMs = 0;
    double copyMs = 0, waitMs = 0;
    VulkanStats device;
    uint32_t giReceivers = 0, temporalMerges = 0, spatialMerges = 0, visibilityChecks = 0;
    uint64_t workingBytes = 0;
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
    // Optional desktop Vulkan renderer integration. The graphics owner reserves a
    // compute queue for one live session. No Vulkan types cross the SDK ABI.
    struct NativeQueue
    {
        void* instance;
        void* adapter;
        void* device;
        uint32_t family, index, graphicsFamily;
        void* pipelineCache = nullptr;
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
    // Optional live-only lighting update, between completed submissions.
    // Implementations without resident light storage retain their captured lights.
    virtual bool SetLights(const std::vector<AreaLight>&,bool) { return false; }
    virtual void Configure(const LiveOptions&) {}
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
    // Borrow a completed film (RGBA8 or RGBA16F according to Stats()) until the next submission or destruction.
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
    // Optional D3D11 destination, borrowed on the render thread until FinishFrame.
    // A failed import returns the normal host pixels for this same submission.
    virtual void SetComputeFilm(void*) {}
};
// Independent sessions may reuse a loader and instance across recaptures.
// The renderer keeps its device alive until all borrowed queues are retired.
struct VulkanInstance;
class LivePathFactory
{
public:
    std::unique_ptr<IRealtimePathTracer> Create();
    std::unique_ptr<IRealtimePathTracer> CreateSoftware();
#if defined(_WIN64) || (defined(__linux__) && !defined(__ANDROID__))
    // The raster renderer uses older Vulkan headers. Do the optional 1.2
    // feature negotiation inside the ray-query library with its own SDK.
    static void* TryCreateDevice(void* instance, void* adapter, const void* info,
                                 const void* allocator, uint32_t& reservedFamily);
#endif
private:
    std::shared_ptr<VulkanInstance> m_instance;
};
std::unique_ptr<IRealtimePathTracer> CreateRealtimePathTracer();
std::unique_ptr<IRealtimePathTracer> CreateComputeRealtimePathTracer();
std::unique_ptr<IRealtimePathTracer> CreateVulkanComputeRealtimePathTracer();
std::unique_ptr<IRealtimePathTracer> CreateDxrRealtimePathTracer();
std::unique_ptr<IRealtimePathTracer> CreateD3D12ComputeRealtimePathTracer();
}
