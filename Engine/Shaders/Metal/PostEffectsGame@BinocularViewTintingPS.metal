#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psParams[16];
    float4 PS_ScreenSize;
};

struct BinocularViewTintingPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct BinocularViewTintingPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment BinocularViewTintingPS_out BinocularViewTintingPS(BinocularViewTintingPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]])
{
    BinocularViewTintingPS_out out = {};
    out.out_var_SV_Target0 = mix(float4(1.0), float4(0.699999988079071044921875, 0.800000011920928955078125, 1.0, 1.0) * ((fast::clamp(1.0 - (length(in.in_var_TEXCOORD0.xy - float2(0.5)) * 0.60000002384185791015625), 0.0, 1.0) * ((fract((in.in_var_TEXCOORD0.y * PER_BATCH.PS_ScreenSize.y) * 0.25) > 0.5) ? 1.19999992847442626953125 : 0.7999999523162841796875)) * 1.5), float4(PER_BATCH.psParams[0].w));
    return out;
}

