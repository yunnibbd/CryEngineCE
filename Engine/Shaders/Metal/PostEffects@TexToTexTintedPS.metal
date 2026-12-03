#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PS_ScreenSize;
    float4 texToTexParams2;
};

struct TexToTexTintedPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TexToTexTintedPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment TexToTexTintedPS_out TexToTexTintedPS(TexToTexTintedPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> Tx2Tx_Source [[texture(0)]], sampler Tx2Tx_Sampler [[sampler(0)]])
{
    TexToTexTintedPS_out out = {};
    out.out_var_SV_Target0 = Tx2Tx_Source.sample(Tx2Tx_Sampler, in.in_var_TEXCOORD0) * PER_BATCH.texToTexParams2;
    return out;
}

