#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct SkyHDRPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SkyHDRPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SkyHDRPS_out SkyHDRPS(SkyHDRPS_in in [[stage_in]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    SkyHDRPS_out out = {};
    out.out_var_SV_Target0 = float4(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0).xyz, 1.0);
    return out;
}

