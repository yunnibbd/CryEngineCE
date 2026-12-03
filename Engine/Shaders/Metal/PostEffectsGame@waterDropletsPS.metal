#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 waterDropletsParams;
};

constant float4 _42 = {};

struct waterDropletsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct waterDropletsPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment waterDropletsPS_out waterDropletsPS(waterDropletsPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> wdWaterDropletsBumpTex [[texture(0)]], texture2d<float> wdScreenTex [[texture(1)]], sampler wdTrilinearWrapSampler [[sampler(0)]], sampler wdPointClampSampler [[sampler(1)]])
{
    waterDropletsPS_out out = {};
    float4 _50 = wdWaterDropletsBumpTex.sample(wdTrilinearWrapSampler, in.in_var_TEXCOORD1.xy);
    float4 _64;
    _64.z = (((_50.z * 2.0) - 1.0) * 0.5) + ((2.0 * wdWaterDropletsBumpTex.sample(wdTrilinearWrapSampler, in.in_var_TEXCOORD1.zw).w) - 1.0);
    float2 _67 = (_50.xy * 2.0) - float2(1.0);
    float3 _69 = float4(_67.x, _67.y, _64.z, _64.w).xyz;
    float3 _92 = wdScreenTex.sample(wdPointClampSampler, (in.in_var_TEXCOORD0 - ((fast::normalize(_69 * float3(0.00999999977648258209228515625, 0.00999999977648258209228515625, 1.0)).xy * 0.25) * PER_BATCH.waterDropletsParams.w)), level(0.0)).xyz + float3(fast::clamp(powr(abs(fast::normalize(_69 * float3(0.02500000037252902984619140625, 0.02500000037252902984619140625, 1.0)).x), 9.0) * 0.5, 0.0, 1.0) * PER_BATCH.waterDropletsParams.w);
    float4 _93 = float4(_92.x, _92.y, _92.z, _42.w);
    _93.w = 1.0;
    out.out_var_SV_Target0 = _93;
    return out;
}

