#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psParams[16];
    float4 PS_ScreenSize;
};

struct BinocularViewFinalPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct BinocularViewFinalPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment BinocularViewFinalPS_out BinocularViewFinalPS(BinocularViewFinalPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> texBinocularView_1 [[texture(0)]], texture2d<float> texBinocularView_0 [[texture(1)]], texture2d<float> texBinocularView_2 [[texture(2)]], sampler ssBinocularView_2 [[sampler(0)]], sampler ssBinocularView_1 [[sampler(1)]], sampler ssBinocularView_0 [[sampler(2)]])
{
    BinocularViewFinalPS_out out = {};
    float2 _53 = float2(in.in_var_TEXCOORD0.xy);
    float4 _55 = texBinocularView_0.sample(ssBinocularView_0, _53);
    float _75 = (abs((fract((in.in_var_TEXCOORD0.y * PER_BATCH.PS_ScreenSize.y) * 0.25) * 2.0) - 1.0) * 0.5) + 0.5;
    out.out_var_SV_Target0 = mix(_55, (((_55 * float4(0.699999988079071044921875, 0.800000011920928955078125, 1.0, 1.0)) * (_75 * 1.5)) + ((texBinocularView_2.sample(ssBinocularView_2, _53) + ((texBinocularView_1.sample(ssBinocularView_1, _53) * fast::clamp((_75 * 2.0) - 1.0, 0.0, 1.0)) * 1.5)) * 0.66600000858306884765625)) * fast::clamp(1.0 - (length(in.in_var_TEXCOORD0.xy - float2(0.5)) * 0.60000002384185791015625), 0.0, 1.0), float4(PER_BATCH.psParams[0].w));
    return out;
}

