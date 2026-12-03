#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct SkyPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SkyPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SkyPS_out SkyPS(SkyPS_in in [[stage_in]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    SkyPS_out out = {};
    out.out_var_SV_Target0 = float4(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0).xyz, 1.0);
    return out;
}

