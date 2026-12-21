// Scalar skin optics shared by the CPU integrator and its numerical tests.
// CharacterMaterial.hlsli implements the same equations on the GPU.
#pragma once

#include <CryRenderer/IPathTracer.h>
#include <algorithm>
#include <cmath>

namespace CryPathTracing::SkinOptics
{
constexpr float Pi = 3.14159265358979323846f;
constexpr float OilLobeWeight = .28f;
constexpr float MaximumDiffusionRadius = .05f; // Only project onto a local surface patch.

inline float Alpha(float roughness)
{
    const float r = std::clamp(roughness, .035f, .99f);
    return r * r;
}

inline float OilAlpha(float alpha)
{
    return std::max(.035f * .035f, .5f * alpha);
}

inline float Distribution(float alpha, float nh)
{
    const float a2 = alpha * alpha;
    const float d = nh * nh * (a2 - 1.f) + 1.f;
    return a2 / (Pi * d * d);
}

inline float Response(float alpha, float nl, float nv, float nh)
{
    if (nl <= 0.f) return 0.f;
    const float a2 = alpha * alpha;
    const float visibility = .5f * nl / std::max(1.e-5f,
        nl * std::sqrt(nv * nv * (1.f - a2) + a2) + nv * std::sqrt(nl * nl * (1.f - a2) + a2));
    return Distribution(alpha, nh) * visibility;
}

inline float LayeredResponse(float alpha, float nl, float nv, float nh)
{
    return (1.f - OilLobeWeight) * Response(alpha, nl, nv, nh) +
           OilLobeWeight * Response(OilAlpha(alpha), nl, nv, nh);
}

inline float LayeredPdf(float alpha, float nh, float vh)
{
    const float density = (1.f - OilLobeWeight) * Distribution(alpha, nh) +
                          OilLobeWeight * Distribution(OilAlpha(alpha), nh);
    return density * nh / std::max(4.f * vh, 1.e-5f);
}

inline Float3 Distances(Float3 d)
{
    return {std::clamp(d.x,.00005f,.025f),std::clamp(d.y,.00005f,.025f),std::clamp(d.z,.00005f,.025f)};
}

// Christensen-Burley normalized diffusion, expressed as the radial density
// 2*pi*r*R(r). Both exponential components integrate to their mixture weights.
inline float RadialDensity(float radius, float distance)
{
    return .25f / distance * (std::exp(-radius / distance) + std::exp(-radius / (3.f * distance)));
}

struct DiffusionSample
{
    float radius;
    Float3 weight;
};

inline DiffusionSample SampleDiffusion(Float3 distances, float choose, float sample)
{
    const auto d = Distances(distances);
    const float bandAndLobe = 3.f * std::clamp(choose,0.f,.999999f);
    const auto band = static_cast<uint32_t>(bandAndLobe);
    const float scale = d[band] * (bandAndLobe - float(band) < .25f ? 1.f : 3.f);
    const float radius = -std::log(std::max(1.e-6f,1.f-sample)) * scale;
    const Float3 density{RadialDensity(radius,d.x),RadialDensity(radius,d.y),RadialDensity(radius,d.z)};
    const float pdf = (density.x+density.y+density.z)/3.f;
    const float inversePdf = 1.f/std::max(1.e-12f,pdf);
    return {radius,{density.x*inversePdf,density.y*inversePdf,density.z*inversePdf}};
}
} // namespace CryPathTracing::SkinOptics
