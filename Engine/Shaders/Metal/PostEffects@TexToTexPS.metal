#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct TexToTexPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TexToTexPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment TexToTexPS_out TexToTexPS(TexToTexPS_in in [[stage_in]], texture2d<float> Tx2Tx_Source [[texture(0)]], sampler Tx2Tx_Sampler [[sampler(0)]])
{
    TexToTexPS_out out = {};
    out.out_var_SV_Target0 = Tx2Tx_Source.sample(Tx2Tx_Sampler, in.in_var_TEXCOORD0);
    return out;
}

