#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 clampTC;
    float4 psWeights[16];
};

struct GaussBlurBilinearPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct GaussBlurBilinearPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment GaussBlurBilinearPS_out GaussBlurBilinearPS(GaussBlurBilinearPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> GaussB_Source [[texture(0)]], sampler GaussB_Sampler [[sampler(0)]])
{
    GaussBlurBilinearPS_out out = {};
    float4 _48 = fast::clamp(in.in_var_TEXCOORD0, PER_BATCH.clampTC.xzxz, PER_BATCH.clampTC.ywyw);
    float4 _49 = fast::clamp(in.in_var_TEXCOORD1, PER_BATCH.clampTC.xzxz, PER_BATCH.clampTC.ywyw);
    float4 _50 = fast::clamp(in.in_var_TEXCOORD2, PER_BATCH.clampTC.xzxz, PER_BATCH.clampTC.ywyw);
    float4 _51 = fast::clamp(in.in_var_TEXCOORD3, PER_BATCH.clampTC.xzxz, PER_BATCH.clampTC.ywyw);
    out.out_var_SV_Target0 = (((((((GaussB_Source.sample(GaussB_Sampler, _48.xy) * PER_BATCH.psWeights[0].x) + (GaussB_Source.sample(GaussB_Sampler, _48.zw) * PER_BATCH.psWeights[1].x)) + (GaussB_Source.sample(GaussB_Sampler, _49.xy) * PER_BATCH.psWeights[2].x)) + (GaussB_Source.sample(GaussB_Sampler, _49.zw) * PER_BATCH.psWeights[3].x)) + (GaussB_Source.sample(GaussB_Sampler, _50.xy) * PER_BATCH.psWeights[4].x)) + (GaussB_Source.sample(GaussB_Sampler, _50.zw) * PER_BATCH.psWeights[5].x)) + (GaussB_Source.sample(GaussB_Sampler, _51.xy) * PER_BATCH.psWeights[6].x)) + (GaussB_Source.sample(GaussB_Sampler, _51.zw) * PER_BATCH.psWeights[7].x);
    return out;
}

