// The vertex, material and push/root-constant ABI is shared with PathTracing.hlsl.
#pragma once
#include <CryRenderer/IPathTracer.h>
#include <cmath>
#include <cstddef>
#include <cstring>

namespace CryPathTracing::GpuData
{
using U = uint32_t;
struct GpuMaterial
{
    Float3 base; float roughness;
    Float3 emission; float metal;
    float specular, opacity, cutoff; U surface;
    U offset, width, height, linearColour;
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
static_assert(sizeof(GpuMaterial) == 64 && sizeof(Constants) == 96 && sizeof(AreaLight) == 28);
static_assert(sizeof(Vertex) == 32 && sizeof(Triangle) == 16 && offsetof(Vertex, position) == 0);

struct Packed
{
    std::vector<U> indices, pixels;
    std::vector<GpuMaterial> materials;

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
        for (const Material& m : scene.materials)
        {
            if (pixels.size() + m.rgba.size()/4 > 128u*1024*1024) return false;
            materials.push_back({m.albedo, m.roughness, m.emission, m.metal, m.specular, m.opacity, m.cutoff,
                                 U(m.surface), U(pixels.size()), m.width, m.height, U(m.linearColour)});
            if (!m.rgba.empty())
            {
                pixels.resize(pixels.size()+m.rgba.size()/4);
                std::memcpy(pixels.data()+materials.back().offset, m.rgba.data(), m.rgba.size());
            }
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
