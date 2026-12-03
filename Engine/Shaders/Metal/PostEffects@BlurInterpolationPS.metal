#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psParams[16];
};

struct BlurInterpolationPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct BlurInterpolationPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment BlurInterpolationPS_out BlurInterpolationPS(BlurInterpolationPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> blScreenTex [[texture(0)]], texture2d<float> blBlurredScreenScaledTex [[texture(1)]], sampler blLinearClampSampler [[sampler(0)]], sampler blPointClampSampler [[sampler(1)]])
{
    BlurInterpolationPS_out out = {};
    out.out_var_SV_Target0 = mix(blScreenTex.sample(blPointClampSampler, in.in_var_TEXCOORD0.xy, level(0.0)), blBlurredScreenScaledTex.sample(blLinearClampSampler, in.in_var_TEXCOORD0.xy, level(0.0)), float4(PER_BATCH.psParams[0].w));
    return out;
}

