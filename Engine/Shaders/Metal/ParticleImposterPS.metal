#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    char _m1_pad[144];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float4 _0AnimSpeed_1AnimAmplitude_2AnimOffset_3BumpTilling;
    float4 _0BumpAnimSpeed_1BumpScale_2DiffuseRange_3SoftIntersectionFactor;
};

struct ParticleImposterPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct ParticleImposterPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float3 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment ParticleImposterPS_out ParticleImposterPS(ParticleImposterPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialTrilinearClamp [[sampler(0)]])
{
    ParticleImposterPS_out out = {};
    float4 _53 = fast::clamp(mix(diffuseTex.sample(ssMaterialTrilinearClamp, in.in_var_TEXCOORD0.xy), diffuseTex.sample(ssMaterialTrilinearClamp, in.in_var_TEXCOORD0.zw), float4(in.in_var_TEXCOORD1.z)), float4(0.0), float4(1.0));
    float4 _63 = float4(PER_MATERIAL.MatDifColor.xyz * _53.xyz, _53.w);
    float3 _70 = (_63.xyz * (PER_MATERIAL._0BumpAnimSpeed_1BumpScale_2DiffuseRange_3SoftIntersectionFactor.z * PER_MATERIAL._0BumpAnimSpeed_1BumpScale_2DiffuseRange_3SoftIntersectionFactor.z)).xyz * 1.0;
    out.out_var_SV_Target0 = float4(_70.x, _70.y, _70.z, _63.w);
    return out;
}

