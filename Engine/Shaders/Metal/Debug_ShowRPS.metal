#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct Debug_ShowRPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Debug_ShowRPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment Debug_ShowRPS_out Debug_ShowRPS(Debug_ShowRPS_in in [[stage_in]], texture2d<float> texBaseMap [[texture(0)]], sampler smpBaseMap [[sampler(0)]])
{
    Debug_ShowRPS_out out = {};
    out.out_var_SV_Target0 = float4(texBaseMap.sample(smpBaseMap, in.in_var_TEXCOORD0).x);
    return out;
}

