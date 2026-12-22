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
// Surface retains the legacy material class (including its visibility rules).
// Explicit optical models refine that class without changing the raster shader.
enum class CharacterModel : uint32_t
{
    Automatic, Hair, Eye, Iris, Sclera, Pupil, Cornea, TearFilm,
    Cotton, Satin, Velvet, Leather, Sheer, Knit, Denim, Eyelash
};
enum class CharacterMapSlot : uint32_t
{
    Normal, Roughness, Specular, Metalness, Scattering,
    Flow, DetailNormal, Transmission, EyeMask, CorneaNormal, Height, Count
};
static constexpr size_t LegacyCharacterMapCount = 5;
// The descriptor remains compatible with the existing scalar channel ABI.
// A Specular RGB map may represent absolute linear F0 or a multiplier of the
// surface's authored reflectance, as used by native CryEngine materials.
static constexpr uint32_t CharacterMapInvert = 8;
static constexpr uint32_t CharacterMapSpecularMultiplier = 16;
constexpr bool ValidCharacterMapChannel(CharacterMapSlot slot, uint32_t channel)
{
    if (slot==CharacterMapSlot::Flow || slot==CharacterMapSlot::DetailNormal ||
        slot==CharacterMapSlot::EyeMask || slot==CharacterMapSlot::CorneaNormal)
        return channel==0;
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
    CharacterModel model = CharacterModel::Automatic;
    // RG flow maps use signed tangent-space U,V. On individual ribbons,
    // U spans the fiber diameter. Cards integrate an unresolved cross section.
    bool strandRibbon = false;
    float azimuthRoughness = .3f, cuticleTilt = .035f; // radians
    Float3 absorption = {}; // extinction in inverse metres, zero selects color-derived extinction
    float fiberDiameter = .00007f, fiberScatter = .15f;
    float sheenRoughness = .65f, coatWeight = .25f, coatRoughness = .09f;
    // Corneal layer between the outside and inside media. The two
    // interfaces can be represented as a thin layer on one mesh.
    float innerIor = 1.336f, outerIor = 1.f, irisDepth = .0018f, pupilScale = 1.f;
    float detailStrength = 1.f;
};
constexpr CharacterModel ResolveCharacterModel(Surface surface, CharacterModel model)
{
    if (model != CharacterModel::Automatic) return model;
    switch (surface)
    {
    case Surface::Hair: return CharacterModel::Hair;
    case Surface::Eye: return CharacterModel::Eye;
    case Surface::Cornea: return CharacterModel::Cornea;
    case Surface::Textile: return CharacterModel::Cotton;
    default: return CharacterModel::Automatic;
    }
}
constexpr bool IsCharacterHair(CharacterModel model)
{
    return model == CharacterModel::Hair || model == CharacterModel::Eyelash;
}
constexpr bool IsCharacterInterface(CharacterModel model)
{
    return model == CharacterModel::Cornea || model == CharacterModel::TearFilm;
}
constexpr bool IsCharacterTextile(CharacterModel model)
{
    return model >= CharacterModel::Cotton && model <= CharacterModel::Denim;
}
constexpr Surface CharacterSurface(CharacterModel model, Surface fallback)
{
    if (IsCharacterHair(model)) return Surface::Hair;
    if (IsCharacterInterface(model)) return Surface::Cornea;
    if (IsCharacterTextile(model)) return Surface::Textile;
    if (model >= CharacterModel::Eye && model <= CharacterModel::Pupil) return Surface::Eye;
    return fallback;
}
// Defaults are keyed by the material model, independent of any actor or level.
inline CharacterOptics DefaultCharacterOptics(CharacterModel model)
{
    CharacterOptics o;
    o.enabled = true;
    o.model = model;
    if (IsCharacterHair(model))
    {
        o.ior = 1.55f; o.transmission = 1.f;
        o.fiberScatter = .22f;
    }
    else if (IsCharacterInterface(model))
    {
        o.ior = model == CharacterModel::TearFilm ? 1.336f : 1.376f;
        o.innerIor = 1.336f; o.thickness = model == CharacterModel::TearFilm ? .000008f : .00055f;
        o.coatRoughness = .035f; o.transmission = 1.f;
    }
    else if (model >= CharacterModel::Eye && model <= CharacterModel::Pupil)
    {
        o.coatWeight = model == CharacterModel::Eye || model == CharacterModel::Sclera ? 1.f : 0.f;
        o.coatRoughness = .075f; o.transmission = 0;
    }
    else if (IsCharacterTextile(model))
    {
        o.ior = 1.5f; o.anisotropy = .35f; o.transmission = .025f;
        o.coatWeight = 0; o.thickness = .001f;
        switch (model)
        {
        case CharacterModel::Satin: o.anisotropy = .82f; o.sheen = .12f; break;
        case CharacterModel::Velvet: o.sheen = .85f; o.sheenRoughness = .6f; break;
        case CharacterModel::Leather: o.anisotropy = .08f; o.sheen = 0; o.coatWeight = .35f; o.transmission = 0; break;
        case CharacterModel::Sheer: o.transmission = .65f; o.thickness = .00018f; o.anisotropy = .65f; break;
        case CharacterModel::Knit: o.sheen = .55f; o.thickness = .002f; break;
        case CharacterModel::Denim: o.sheen = .45f; o.anisotropy = .45f; break;
        default: break;
        }
    }
    return o;
}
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
