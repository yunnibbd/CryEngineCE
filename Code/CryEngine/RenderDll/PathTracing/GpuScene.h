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
    float transmission, thickness; U opticsEnabled, padding;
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
static_assert(sizeof(GpuMaterial) == 192 && offsetof(GpuMaterial, characterMaps) == 112 && sizeof(Constants) == 96 && sizeof(AreaLight) == 32);
static_assert(sizeof(Vertex) == 32 && sizeof(Triangle) == 16 && offsetof(Vertex, position) == 0);

struct Packed
{
    std::vector<U> indices, pixels;
    std::vector<GpuMaterial> materials;

    template<class Copy>
    static bool Describe(const Material& m, size_t& count, GpuMaterial& packed, Copy&& copy)
    {
        if (m.optics.enabled && (!(m.optics.ior>=1 && m.optics.ior<=3) ||
            !(m.optics.anisotropy>=0 && m.optics.anisotropy<=1) || !(m.optics.sheen>=0 && m.optics.sheen<=1) ||
            !(m.optics.normalStrength>=0 && m.optics.normalStrength<=4) || !(m.optics.transmission>=0 && m.optics.transmission<=1) ||
            !(m.optics.thickness>=0 && m.optics.thickness<=1) || !(m.scattering>=0 && std::isfinite(m.scattering)) ||
            !(m.optics.scatteringDistance.x>0 && m.optics.scatteringDistance.x<=1 && m.optics.scatteringDistance.y>0 &&
              m.optics.scatteringDistance.y<=1 && m.optics.scatteringDistance.z>0 && m.optics.scatteringDistance.z<=1))) return false;
        auto append = [&](const auto& map, U& offset) {
            if ((!map.width)!=(!map.height) || map.width>16384 || map.height>16384 ||
                map.rgba.size()!=size_t(map.width)*map.height*4 || count+map.rgba.size()/4>128u*1024*1024)
                return false;
            offset=U(count);
            copy(offset,map.rgba);
            count+=map.rgba.size()/4;
            return true;
        };
        packed = {m.albedo,m.roughness,m.emission,m.metal,m.specular,m.opacity,m.cutoff,U(m.surface),
                  0,m.width,m.height,U(m.linearColour),m.scattering,m.optics.ior,m.optics.anisotropy,m.optics.sheen,
                  m.optics.scatteringDistance,m.optics.normalStrength,m.optics.transmission,m.optics.thickness,U(m.optics.enabled),0,{}};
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
