#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    char _m1_pad[144];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
};

struct ReferenceImagePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct ReferenceImagePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment ReferenceImagePS_out ReferenceImagePS(ReferenceImagePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    ReferenceImagePS_out out = {};
    float4 _45 = diffuseTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
    float3 _46 = _45.xyz;
    float3 _52 = select((powr(_46, float3(0.4166666567325592041015625)) * 1.05499994754791259765625) - float3(0.054999999701976776123046875), _46 * 12.9200000762939453125, _46 < float3(0.003130800090730190277099609375));
    float4 _53 = float4(_52.x, _52.y, _52.z, _45.w);
    _53.w = _45.w * PER_MATERIAL.MatDifColor.w;
    out.out_var_SV_Target0 = _53;
    return out;
}

