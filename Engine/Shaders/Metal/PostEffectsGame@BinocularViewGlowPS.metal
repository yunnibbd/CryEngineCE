#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct BinocularViewGlowPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct BinocularViewGlowPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment BinocularViewGlowPS_out BinocularViewGlowPS(BinocularViewGlowPS_in in [[stage_in]], texture2d<float> texBinocularView_1 [[texture(0)]], texture2d<float> texBinocularView_0 [[texture(1)]], sampler ssBinocularView_1 [[sampler(0)]], sampler ssBinocularView_0 [[sampler(1)]])
{
    BinocularViewGlowPS_out out = {};
    float2 _30 = float2(in.in_var_TEXCOORD0.xy);
    out.out_var_SV_Target0 = precise::max(texBinocularView_1.sample(ssBinocularView_1, _30) - (texBinocularView_0.sample(ssBinocularView_0, _30) * 0.20000000298023223876953125), float4(0.0));
    return out;
}

