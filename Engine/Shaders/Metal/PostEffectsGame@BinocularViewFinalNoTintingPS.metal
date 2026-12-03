#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psParams[16];
    float4 PS_ScreenSize;
};

struct BinocularViewFinalNoTintingPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct BinocularViewFinalNoTintingPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment BinocularViewFinalNoTintingPS_out BinocularViewFinalNoTintingPS(BinocularViewFinalNoTintingPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> texBinocularView_1 [[texture(0)]], texture2d<float> texBinocularView_0 [[texture(1)]], texture2d<float> texBinocularView_2 [[texture(2)]], sampler ssBinocularView_2 [[sampler(0)]], sampler ssBinocularView_1 [[sampler(1)]], sampler ssBinocularView_0 [[sampler(2)]])
{
    BinocularViewFinalNoTintingPS_out out = {};
    float2 _44 = float2(in.in_var_TEXCOORD0.xy);
    float4 _46 = texBinocularView_0.sample(ssBinocularView_0, _44);
    out.out_var_SV_Target0 = mix(_46, _46 + ((texBinocularView_2.sample(ssBinocularView_2, _44) * 0.5) + float4(dot(texBinocularView_1.sample(ssBinocularView_1, _44).xyz, float3(0.3300000131130218505859375)) * 0.100000001490116119384765625)), float4(PER_BATCH.psParams[0].w));
    return out;
}

