// Linear, metre-based scene contract for progressive still rendering.
// The caller owns all authoring resources. Start takes a private snapshot.
// No engine object is accessed by the sampling threads.
#pragma once
#include <cstdint>
#include <cstddef>
#include <array>
#include <memory>
#include <vector>

namespace CryPathTracing
{
struct Float3
{
    float x = 0, y = 0, z = 0;
    float operator[](int i) const
    {
        return i == 0 ? x : i == 1 ? y : z;
    }
};
struct Vertex
{
    Float3 position, normal;
    float u = 0, v = 0;
};
struct Triangle
{
    uint32_t i[3], material;
};
enum class Surface : uint32_t
{
    Opaque,
    Skin,
    Eye,
    Cornea,
    Hair,
    Textile,
    Metal
};
// Optional renderer snapshot for the software integrators. RGB and the
// independent glow mask in A are linear. An empty map is a uniform emitter.
struct SoftwareEmittance
{
    Float3 radiance;
    bool enabled = false;
    uint32_t width = 0, height = 0;
    std::vector<uint8_t> rgba;
};
enum class CharacterMapSlot : uint32_t { Normal, Roughness, Specular, Metalness, Scattering, Count };
// The descriptor remains compatible with the existing scalar channel ABI.
// A Specular RGB map may represent absolute linear F0 or a multiplier of the
// surface's authored reflectance, as used by native CryEngine materials.
static constexpr uint32_t CharacterMapInvert = 8;
static constexpr uint32_t CharacterMapSpecularMultiplier = 16;
constexpr bool ValidCharacterMapChannel(CharacterMapSlot slot, uint32_t channel)
{
    if ((channel & 7u) > 4u) return false;
    const uint32_t flags = channel & ~7u;
    return flags == 0 || flags == CharacterMapInvert ||
           (slot == CharacterMapSlot::Specular && channel == (4u | CharacterMapSpecularMultiplier));
}
struct CharacterMap
{
    uint32_t width = 0, height = 0;
    // Linear RGBA. Scalar maps select R/G/B/A (0..3) or luminance (4).
    // CharacterMapInvert converts authored smoothness to roughness.
    // CharacterMapSpecularMultiplier with RGB scales the material's F0.
    uint32_t channel = 0;
    std::vector<uint8_t> rgba;
};
struct CharacterOptics
{
    bool enabled = false;
    // RGB normalized diffusion scale distances, in metres.
    Float3 scatteringDistance = {.0018f, .0008f, .00035f};
    float ior = 1.376f, anisotropy = .7f, sheen = .35f, normalStrength = 1.f;
    float transmission = .2f, thickness = .002f;
};
struct Material
{
    Surface surface = Surface::Opaque;
    Float3 albedo = {1, 1, 1}, emission = {};
    float roughness = .6f, specular = .04f, metal = 0, opacity = 1, cutoff = 0, scattering = 1;
    bool linearColour = false;
    uint32_t width = 0, height = 0;
    std::vector<uint8_t> rgba; // sRGB colour, linear opacity, top-down, tiled
    SoftwareEmittance softwareEmittance;
    CharacterOptics optics;
    std::array<CharacterMap, static_cast<size_t>(CharacterMapSlot::Count)> characterMaps;
    CharacterMap& Map(CharacterMapSlot slot) { return characterMaps[static_cast<size_t>(slot)]; }
    const CharacterMap& Map(CharacterMapSlot slot) const { return characterMaps[static_cast<size_t>(slot)]; }
};
struct AreaLight
{
    Float3 centre, radiance; // radiance multiplied by emitter area
    float radius = .4f;      // camera-facing spherical diffuser, metres
    float range = 0.f;       // finite influence radius, zero for unbounded emitters
};
struct Camera
{
    Float3 eye, right = {1, 0, 0}, forward = {0, 1, 0}, up = {0, 0, 1};
    float verticalFov = 38.f;
};
struct Scene
{
    Camera camera;
    Float3 sky = {.08f, .095f, .12f};
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    std::vector<Material> materials;
    std::vector<AreaLight> lights;
};
struct Settings
{
    uint32_t width = 1280, height = 720, samples = 32, bounces = 5, threads = 0, seed = 37;
    float exposure = 0; // stops above unity
    bool filterCPU = true; // shared edge-aware display filter for CPU and software compute
    bool stratifySoftwareCamera = false; // keep the original primary-ray sequence for reference tools
    uint32_t filterRadius = 2;
    float filterStrength = 1.f, indirectGain = 1.f; // software stills only
};
struct Image
{
    uint32_t samples = 0;
    std::vector<uint8_t> rgba;
};
// Explicit modes never change devices. Auto prefers DXR on Windows, VulkanAuto
// prefers Vulkan. Both try hardware before software compute and finally CPU.
enum class Backend : uint32_t { CPU, Auto, DXR, Vulkan, VulkanAuto, Compute };
enum class Device : uint32_t { Pending, CPU, DXR, NoDXR, DXRError, Vulkan, NoVulkan, VulkanError,
                               Compute, NoCompute, ComputeError };
struct ComputeStats
{
    char adapter[256] = {};
    uint32_t vendor = 0, device = 0, dispatches = 0;
    int32_t result = 0;
    double bvhMs = 0, gpuSpanMs = 0; // CPU build and GPU timestamp interval, including gaps
    bool timestampsValid = false;
};
struct VulkanStats
{
    char adapter[256] = {};
    uint8_t uuid[16] = {};
    uint32_t vendor = 0, device = 0, apiVersion = 0;
    int32_t result = 0;
    uint32_t dispatches = 0;
    double buildMs = 0, traceMs = 0; // GPU timestamps, zero if unavailable
};
struct IPathTracer
{
    virtual ~IPathTracer() = default;
    virtual bool Start(Scene &&scene, const Settings &settings) = 0;
    // Nonblocking. Only completed passes are visible. Returns false after cancellation.
    virtual bool Poll(Image &image) = 0;
    virtual Device GetDevice() const = 0;
    virtual VulkanStats GetVulkanStats() const = 0;
    // RequestCancel never waits for CPU workers or submitted GPU commands.
    virtual void RequestCancel() = 0;
    virtual bool IsRunning() const = 0;
    virtual void Cancel() = 0;
    virtual ComputeStats GetComputeStats() const { return {}; }
    // Includes completed passes which do not require a display readback.
    virtual uint32_t GetCompletedSamples() const { return 0; }
};
struct DeviceSupport
{
    bool compute = false, dxr = false, vulkan = false, nrd = false;
    bool vulkanCompute = false, d3d12Compute = false;
};
// Optional editor query. Never part of normal raster initialization.
DeviceSupport ProbePathTracingDevices();
// Optional exact physical-device UUID for multi-adapter render hosts.
std::unique_ptr<IPathTracer> CreatePathTracer(Backend backend = Backend::CPU, const uint8_t* vulkanUuid = nullptr);
} // namespace CryPathTracing
