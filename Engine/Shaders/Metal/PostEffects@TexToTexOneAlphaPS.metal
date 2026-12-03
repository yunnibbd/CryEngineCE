#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 g_vUITextureColor;
};

struct TexToTexOneAlphaPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TexToTexOneAlphaPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment TexToTexOneAlphaPS_out TexToTexOneAlphaPS(TexToTexOneAlphaPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> Tx2Tx_Source [[texture(0)]], sampler Tx2Tx_Sampler [[sampler(0)]])
{
    TexToTexOneAlphaPS_out out = {};
    float4 _33 = Tx2Tx_Source.sample(Tx2Tx_Sampler, in.in_var_TEXCOORD0) * PER_BATCH.g_vUITextureColor;
    float3 _36 = _33.xyz * _33.w;
    out.out_var_SV_Target0 = float4(_36.x, _36.y, _36.z, _33.w);
    return out;
}

