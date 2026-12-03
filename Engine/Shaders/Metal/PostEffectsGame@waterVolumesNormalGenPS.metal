#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 waterVolumesParams;
};

constant float4 _32 = {};

struct waterVolumesNormalGenPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct waterVolumesNormalGenPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment waterVolumesNormalGenPS_out waterVolumesNormalGenPS(waterVolumesNormalGenPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> waterVolumeDisplacementTex [[texture(0)]], sampler waterVolumeDisplacementSampler [[sampler(0)]])
{
    waterVolumesNormalGenPS_out out = {};
    float4 _40 = waterVolumeDisplacementTex.sample(waterVolumeDisplacementSampler, in.in_var_TEXCOORD0.xy, level(0.0));
    float _41 = _40.z;
    float2 _46 = float2(PER_BATCH.waterVolumesParams.w);
    float3 _62 = fast::normalize(float3(_41 - waterVolumeDisplacementTex.sample(waterVolumeDisplacementSampler, (in.in_var_TEXCOORD0.xy + (float2(1.0, 0.0) / _46)), level(0.0)).z, _41 - waterVolumeDisplacementTex.sample(waterVolumeDisplacementSampler, (in.in_var_TEXCOORD0.xy + (float2(0.0, 1.0) / _46)), level(0.0)).z, 8.0));
    float4 _63 = float4(_62.x, _62.y, _62.z, _32.w);
    _63.w = _41 * 0.0500000007450580596923828125;
    out.out_var_SV_Target0 = _63;
    return out;
}

