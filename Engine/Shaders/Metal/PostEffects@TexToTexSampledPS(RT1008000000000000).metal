#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 texToTexParams0;
    float4 texToTexParams1;
    float4 PS_ScreenSize;
};

struct TexToTexSampledPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TexToTexSampledPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment TexToTexSampledPS_out TexToTexSampledPS(TexToTexSampledPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> Tx2Tx_Source [[texture(0)]], sampler Tx2Tx_Sampler [[sampler(0)]])
{
    TexToTexSampledPS_out out = {};
    float4 _60 = float4(Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + PER_BATCH.texToTexParams0.xy)).x, Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + PER_BATCH.texToTexParams0.zw)).x, Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + PER_BATCH.texToTexParams1.xy)).x, Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + PER_BATCH.texToTexParams1.zw)).x);
    float2 _63 = precise::min(_60.xy, _60.zw);
    out.out_var_SV_Target0 = float4(precise::min(_63.x, _63.y));
    return out;
}

