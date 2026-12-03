#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct DebugPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DebugPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn1)]];
};

fragment DebugPS_out DebugPS(DebugPS_in in [[stage_in]], texture2d<float> Debug_Tex0 [[texture(0)]], texture2d<float> Debug_Tex1 [[texture(1)]], sampler Debug_SamplerPClamp [[sampler(0)]])
{
    DebugPS_out out = {};
    out.out_var_SV_Target0 = Debug_Tex1.sample(Debug_SamplerPClamp, float2(0.0, Debug_Tex0.sample(Debug_SamplerPClamp, in.in_var_TEXCOORD0).x));
    return out;
}

