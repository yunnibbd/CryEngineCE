#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct AuxTextPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct AuxTextPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_COLOR0 [[user(locn1)]];
};

fragment AuxTextPS_out AuxTextPS(AuxTextPS_in in [[stage_in]], texture2d<float> texFont [[texture(0)]], sampler smpFont [[sampler(0)]])
{
    AuxTextPS_out out = {};
    out.out_var_SV_Target0 = float4(in.in_var_COLOR0.zyx, texFont.sample(smpFont, in.in_var_TEXCOORD0).w);
    return out;
}

