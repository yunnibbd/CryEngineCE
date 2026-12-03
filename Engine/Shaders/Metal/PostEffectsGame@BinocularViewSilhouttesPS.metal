#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psParams[16];
    float4 PS_ScreenSize;
};

struct BinocularViewSilhouttesPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct BinocularViewSilhouttesPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment BinocularViewSilhouttesPS_out BinocularViewSilhouttesPS(BinocularViewSilhouttesPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> texBinocularView_1 [[texture(0)]], texture2d<float> texBinocularView_0 [[texture(1)]], sampler ssBinocularView_1 [[sampler(0)]], sampler ssBinocularView_0 [[sampler(1)]])
{
    BinocularViewSilhouttesPS_out out = {};
    float2 _46 = float2(in.in_var_TEXCOORD0.xy);
    out.out_var_SV_Target0 = (((texBinocularView_1.sample(ssBinocularView_1, _46) + texBinocularView_0.sample(ssBinocularView_0, _46)) * ((fract((in.in_var_TEXCOORD0.y * PER_BATCH.PS_ScreenSize.y) * 0.5) > 0.5) ? 1.19999992847442626953125 : 0.7999999523162841796875)) * fast::clamp(1.0 - length(in.in_var_TEXCOORD0.xy - float2(0.5)), 0.0, 1.0)) * PER_BATCH.psParams[0].w;
    return out;
}

