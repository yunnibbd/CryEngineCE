// The vertex, material and push/root-constant ABI is shared with PathTracing.hlsl.
#pragma once
#include <CryRenderer/IPathTracer.h>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <algorithm>

namespace CryPathTracing::GpuData
{
using U = uint32_t;
struct MapDesc { U offset, width, height, channel; };
struct GpuMaterial
{
    Float3 base; float roughness;
    Float3 emission; float metal;
    float specular, opacity, cutoff; U surface;
    U offset, width, height, linearColour;
    float scattering, ior, anisotropy, sheen;
    Float3 scatteringDistance; float normalStrength;
    float transmission, thickness; U opticsEnabled, model;
    Float3 absorption; float fiberDiameter;
    float azimuthRoughness, cuticleTilt, fiberScatter, sheenRoughness;
    float coatWeight, coatRoughness, innerIor, irisDepth;
    float pupilScale, detailStrength; U strandRibbon; float outerIor;
    MapDesc characterMaps[static_cast<size_t>(CharacterMapSlot::Count)];
};
struct Constants
{
    Float3 eye; float scale;
    Float3 forward; U width;
    Float3 right; U height;
    Float3 up; U pass;
    Float3 sky; U bounces;
    U lightCount, seed; float gain; U firstRow;
};
// Still and live interfaces have separate extension fields. The live push
// constant block must stay within Vulkan's guaranteed 128-byte limit.
struct StillConstants
{
    Constants view;
    U opticalShadows, reserved[3];
};
static_assert(sizeof(GpuMaterial) == 352 && offsetof(GpuMaterial, characterMaps) == 176 && sizeof(Constants) == 96 && sizeof(AreaLight) == 32);
static_assert(sizeof(Vertex) == 32 && sizeof(Triangle) == 16 && offsetof(Vertex, position) == 0);
static_assert(sizeof(StillConstants)==112);

inline bool ValidOptics(const Material& m)
{
    if (!m.optics.enabled) return true;
    const auto& o=m.optics;
    auto range=[](float v,float lo,float hi) { return v>=lo && v<=hi; };
    return U(o.model)<=U(CharacterModel::Eyelash) && range(o.ior,1,3) && range(o.innerIor,1,3) && range(o.outerIor,1,3) &&
        (o.model==CharacterModel::Automatic || CharacterSurface(o.model,m.surface)==m.surface) &&
        range(o.anisotropy,0,1) && range(o.sheen,0,1) && range(o.normalStrength,0,4) &&
        range(o.transmission,0,1) && range(o.thickness,0,1) && m.scattering>=0 && std::isfinite(m.scattering) &&
        range(o.scatteringDistance.x,.000001f,1) && range(o.scatteringDistance.y,.000001f,1) &&
        range(o.scatteringDistance.z,.000001f,1) && range(o.absorption.x,0,1.e7f) &&
        range(o.absorption.y,0,1.e7f) && range(o.absorption.z,0,1.e7f) &&
        range(o.fiberDiameter,.000001f,.01f) && range(o.azimuthRoughness,.035f,1) &&
        range(o.cuticleTilt,-.25f,.25f) && range(o.fiberScatter,0,1) &&
        range(o.sheenRoughness,.035f,1) && range(o.coatWeight,0,1) && range(o.coatRoughness,.025f,1) &&
        range(o.irisDepth,0,.02f) && range(o.pupilScale,.25f,4) && range(o.detailStrength,0,4);
}

inline bool OpticalShadows(const Material& m)
{
    if (!m.optics.enabled) return false;
    const auto model=ResolveCharacterModel(m.surface,m.optics.model);
    return IsCharacterInterface(model) || (IsCharacterTextile(model) && m.optics.transmission>0);
}

inline bool HasOpticalShadows(const Scene& scene)
{
    return std::any_of(scene.materials.begin(),scene.materials.end(),OpticalShadows);
}

struct Packed
{
    std::vector<U> indices, pixels;
    std::vector<GpuMaterial> materials;

    template<class Copy>
    static bool Describe(const Material& m, size_t& count, GpuMaterial& packed, Copy&& copy)
    {
        if (!ValidOptics(m)) return false;
        auto append = [&](const auto& map, U& offset) {
            if ((!map.width)!=(!map.height) || map.width>16384 || map.height>16384 ||
                map.rgba.size()!=size_t(map.width)*map.height*4 || count+map.rgba.size()/4>128u*1024*1024)
                return false;
            offset=U(count);
            copy(offset,map.rgba);
            count+=map.rgba.size()/4;
            return true;
        };
        const auto& o=m.optics;
        const auto model=ResolveCharacterModel(m.surface,o.model);
        packed = {m.albedo,m.roughness,m.emission,m.metal,m.specular,m.opacity,m.cutoff,U(m.surface),
                  0,m.width,m.height,U(m.linearColour),m.scattering,m.optics.ior,m.optics.anisotropy,m.optics.sheen,
                  o.scatteringDistance,o.normalStrength,o.transmission,o.thickness,U(o.enabled),U(model),
                  o.absorption,o.fiberDiameter,o.azimuthRoughness,o.cuticleTilt,o.fiberScatter,o.sheenRoughness,
                  o.coatWeight,o.coatRoughness,o.innerIor,o.irisDepth,o.pupilScale,o.detailStrength,U(o.strandRibbon),o.outerIor,{}};
        if (!append(m,packed.offset)) return false;
        for (size_t i=0;i<m.characterMaps.size();++i)
        {
            const auto& map=m.characterMaps[i];
            if (!ValidCharacterMapChannel(static_cast<CharacterMapSlot>(i),map.channel)) return false;
            auto& desc=packed.characterMaps[i];
            desc={0,map.width,map.height,map.channel};
            if (!append(map,desc.offset)) return false;
        }
        return true;
    }

    bool Pack(const Scene& scene)
    {
        indices.reserve(scene.triangles.size()*3);
        for (const Triangle& face : scene.triangles)
        {
            if (face.material >= scene.materials.size()) return false;
            for (U index : face.i)
            {
                if (index >= scene.vertices.size()) return false;
                indices.push_back(index);
            }
        }
        size_t count=pixels.size();
        for (const Material& m : scene.materials)
        {
            GpuMaterial packed{};
            if (!Describe(m,count,packed,[&](U offset,const std::vector<uint8_t>& data){
                if (data.empty()) return;
                pixels.resize(size_t(offset)+data.size()/4);
                std::memcpy(pixels.data()+offset,data.data(),data.size());
            })) return false;
            materials.push_back(packed);
        }
        return true;
    }
};

inline Constants MakeConstants(const Scene& scene, const Settings& s)
{
    const Camera& c = scene.camera;
    return {c.eye, 2.f*std::tan(c.verticalFov * .00872664626f)/s.height, c.forward, s.width,
                c.right, s.height, c.up, 1, scene.sky, s.bounces, U(scene.lights.size()), s.seed,
                std::exp2(s.exposure), 0};
}
} // namespace CryPathTracing::GpuData
