#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psWeights[16];
};

constant float4 _42 = {};

struct GaussAlphaBlurPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct GaussAlphaBlurPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float2 in_var_TEXCOORD1 [[user(locn1)]];
    float2 in_var_TEXCOORD2 [[user(locn2)]];
    float2 in_var_TEXCOORD3 [[user(locn3)]];
    float2 in_var_TEXCOORD4 [[user(locn4)]];
    float2 in_var_TEXCOORD5 [[user(locn5)]];
    float2 in_var_TEXCOORD6 [[user(locn6)]];
    float2 in_var_TEXCOORD7 [[user(locn7)]];
};

fragment GaussAlphaBlurPS_out GaussAlphaBlurPS(GaussAlphaBlurPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> GaussB_Source [[texture(0)]], sampler GaussB_Sampler [[sampler(0)]])
{
    GaussAlphaBlurPS_out out = {};
    float4 _128 = GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD0.zw);
    float4 _129 = float4(_128.x, _128.y, _128.z, _42.w);
    _129.w = (((((((GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD0.xy).w * PER_BATCH.psWeights[0].x) + (GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD1).w * PER_BATCH.psWeights[1].x)) + (GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD2).w * PER_BATCH.psWeights[2].x)) + (GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD3).w * PER_BATCH.psWeights[3].x)) + (GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD4).w * PER_BATCH.psWeights[4].x)) + (GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD5).w * PER_BATCH.psWeights[5].x)) + (GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD6).w * PER_BATCH.psWeights[6].x)) + (GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD7).w * PER_BATCH.psWeights[7].x);
    out.out_var_SV_Target0 = _129;
    return out;
}

