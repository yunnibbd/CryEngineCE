#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 texToTexParams0;
    float4 texToTexParams1;
};

struct Blur4TapsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Blur4TapsPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment Blur4TapsPS_out Blur4TapsPS(Blur4TapsPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> GaussB_Source [[texture(0)]], sampler GaussB_Sampler [[sampler(0)]])
{
    Blur4TapsPS_out out = {};
    out.out_var_SV_Target0 = (((GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams0.xy)) + GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams0.zw))) + GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams1.xy))) + GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams1.zw))) * 0.25;
    return out;
}

