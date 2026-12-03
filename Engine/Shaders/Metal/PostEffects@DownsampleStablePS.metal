#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PS_ScreenSize;
};

struct DownsampleStablePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DownsampleStablePS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DownsampleStablePS_out DownsampleStablePS(DownsampleStablePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> Tx2Tx_Source [[texture(0)]], sampler Tx2Tx_Sampler [[sampler(0)]])
{
    DownsampleStablePS_out out = {};
    float2 _59 = PER_BATCH.PS_ScreenSize.xy * 2.0;
    float3 _74 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(0.0, -2.0) / _59))).xyz;
    float3 _90 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(-2.0, 0.0) / _59))).xyz;
    float3 _96 = Tx2Tx_Source.sample(Tx2Tx_Sampler, in.in_var_TEXCOORD0).xyz;
    float3 _106 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(2.0, 0.0) / _59))).xyz;
    float3 _123 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(0.0, 2.0) / _59))).xyz;
    float3 _172 = ((((((Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(-1.0) / _59))).xyz + Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(1.0, -1.0) / _59))).xyz) + Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(1.0) / _59))).xyz) + Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(-1.0, 1.0) / _59))).xyz) * float3(0.25)) * 0.5) + ((float3(0.25) * ((((((Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(-2.0) / _59))).xyz + _74) + _90) + _96) + (((_74 + Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(2.0, -2.0) / _59))).xyz) + _96) + _106)) + (((_96 + _106) + _123) + Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(2.0) / _59))).xyz)) + (((_90 + _96) + Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(-2.0, 2.0) / _59))).xyz) + _123))) * 0.125)).xyz;
    float3 _178 = select(float3(0.0), _172, bool3(all((as_type<uint3>(_172) & uint3(2139095040u)) != uint3(2139095040u))));
    out.out_var_SV_Target0 = float4(_178.x, _178.y, _178.z, float4(0.0).w);
    return out;
}

