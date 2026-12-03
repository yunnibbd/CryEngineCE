#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 blurParams0;
};

struct AnisotropicVerticalBlurPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct AnisotropicVerticalBlurPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment AnisotropicVerticalBlurPS_out AnisotropicVerticalBlurPS(AnisotropicVerticalBlurPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> verticalBlurTex [[texture(0)]], sampler verticalBlurSampler [[sampler(0)]])
{
    AnisotropicVerticalBlurPS_out out = {};
    float2 _38 = float2(0.0, PER_BATCH.blurParams0.x);
    float2 _48 = float2(0.0, PER_BATCH.blurParams0.y);
    float2 _59 = float2(0.0, PER_BATCH.blurParams0.z);
    float2 _70 = float2(0.0, PER_BATCH.blurParams0.w);
    out.out_var_SV_Target0 = (((((((verticalBlurTex.sample(verticalBlurSampler, (in.in_var_TEXCOORD0.xy + ((_38 * 0.125) * 0.75)), level(0.0)) + verticalBlurTex.sample(verticalBlurSampler, (in.in_var_TEXCOORD0.xy + ((_48 * 0.125) * 0.75)), level(0.0))) + verticalBlurTex.sample(verticalBlurSampler, (in.in_var_TEXCOORD0.xy + ((_59 * 0.125) * 0.75)), level(0.0))) + verticalBlurTex.sample(verticalBlurSampler, (in.in_var_TEXCOORD0.xy + ((_70 * 0.125) * 0.75)), level(0.0))) + verticalBlurTex.sample(verticalBlurSampler, (in.in_var_TEXCOORD0.xy - (_38 * 0.75)), level(0.0))) + verticalBlurTex.sample(verticalBlurSampler, (in.in_var_TEXCOORD0.xy - (_48 * 0.75)), level(0.0))) + verticalBlurTex.sample(verticalBlurSampler, (in.in_var_TEXCOORD0.xy - (_59 * 0.75)), level(0.0))) + verticalBlurTex.sample(verticalBlurSampler, (in.in_var_TEXCOORD0.xy - (_70 * 0.75)), level(0.0))) * float4(0.125);
    return out;
}

