#pragma once
#include <CryRenderer/IPathTracer.h>
#include <atomic>
#include <functional>

namespace CryPathTracing
{
// First two Sobol dimensions, in the same 24-bit domain as the path RNG.
// The host computes one point per pass. Both kernels XOR a per-pixel
// digital shift into it, without changing any of the bounce samples.
struct CameraOffset
{
    uint32_t x = 0, y = 0;
};
inline CameraOffset CameraPoint(uint32_t index)
{
    CameraOffset point;
    uint32_t x = 1u << 23, y = x;
    while (index)
    {
        if (index & 1) { point.x ^= x; point.y ^= y; }
        index >>= 1;
        x >>= 1;
        y ^= y >> 1;
    }
    return point;
}

// Same leaf order, precomputed edges and original face IDs as the CPU BVH.
struct SoftwareFace
{
    Float3 p, d1, d2;
    uint32_t source;
};
struct ComputeNode
{
    Float3 lo;
    uint32_t link; // right child or first primitive
    Float3 hi;
    uint32_t tag;  // split axis or high bit + leaf size
};
static_assert(sizeof(SoftwareFace) == 40 && sizeof(ComputeNode) == 32);

struct LiveGeometry;
struct LiveTree
{
    struct Job { uint32_t node, part; };
    std::vector<ComputeNode> nodes;
    std::vector<uint32_t> order, levelEnds;
    std::vector<Job> schedule;
};
bool BuildLiveTree(const Scene& scene, const LiveGeometry& geometry, LiveTree& tree);

bool SupportsCompute();
bool RenderCompute(const Scene&, const Settings&, const std::vector<ComputeNode>&,
                   const std::vector<SoftwareFace>&, const std::atomic<bool>& stop,
                   std::atomic<Device>& device, const std::function<void(Image&&)>& publish,
                   ComputeStats&);
}
