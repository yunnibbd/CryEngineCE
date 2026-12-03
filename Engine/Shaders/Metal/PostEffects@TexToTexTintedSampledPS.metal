#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 texToTexParams0;
    float4 texToTexParams1;
    float4 PS_ScreenSize;
    float4 texToTexParams2;
};

struct TexToTexTintedSampledPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TexToTexTintedSampledPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment TexToTexTintedSampledPS_out TexToTexTintedSampledPS(TexToTexTintedSampledPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> Tx2Tx_Source [[texture(0)]], sampler Tx2Tx_Sampler [[sampler(0)]])
{
    TexToTexTintedSampledPS_out out = {};
    out.out_var_SV_Target0 = (((((Tx2Tx_Source.sample(Tx2Tx_Sampler, in.in_var_TEXCOORD0) + Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + PER_BATCH.texToTexParams0.xy))) + Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + PER_BATCH.texToTexParams0.zw))) + Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + PER_BATCH.texToTexParams1.xy))) + Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + PER_BATCH.texToTexParams1.zw))) * 0.20000000298023223876953125) * PER_BATCH.texToTexParams2;
    return out;
}

