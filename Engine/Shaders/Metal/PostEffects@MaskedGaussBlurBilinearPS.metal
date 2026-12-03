#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psWeights[16];
};

struct MaskedGaussBlurBilinearPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct MaskedGaussBlurBilinearPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float2 in_var_TEXCOORD2 [[user(locn2)]];
    float2 in_var_TEXCOORD3 [[user(locn3)]];
    float2 in_var_TEXCOORD4 [[user(locn4)]];
    float2 in_var_TEXCOORD5 [[user(locn5)]];
    float2 in_var_TEXCOORD6 [[user(locn6)]];
    float2 in_var_TEXCOORD7 [[user(locn7)]];
};

fragment MaskedGaussBlurBilinearPS_out MaskedGaussBlurBilinearPS(MaskedGaussBlurBilinearPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> GaussB_Source [[texture(0)]], texture2d<float> GaussB_Mask [[texture(1)]], sampler GaussB_Sampler [[sampler(0)]])
{
    MaskedGaussBlurBilinearPS_out out = {};
    float4 _57 = GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD0.wz);
    float4 _69 = float4(GaussB_Mask.sample(GaussB_Sampler, in.in_var_TEXCOORD1.wz).x);
    out.out_var_SV_Target0 = (((((((mix(_57, GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD0.xy), _69) * PER_BATCH.psWeights[0].x) + (mix(_57, GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD1.xy), _69) * PER_BATCH.psWeights[1].x)) + (mix(_57, GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD2), _69) * PER_BATCH.psWeights[2].x)) + (mix(_57, GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD3), _69) * PER_BATCH.psWeights[3].x)) + (mix(_57, GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD4), _69) * PER_BATCH.psWeights[4].x)) + (mix(_57, GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD5), _69) * PER_BATCH.psWeights[5].x)) + (mix(_57, GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD6), _69) * PER_BATCH.psWeights[6].x)) + (mix(_57, GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD7), _69) * PER_BATCH.psWeights[7].x);
    return out;
}

