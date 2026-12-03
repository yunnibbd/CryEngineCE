#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    char _m1_pad[112];
    float4 CM_DetailTilingAndAlphaRef;
    char _m2_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float _0EmittanceMapGamma_1_2_3;
    char _m4_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m5_pad[48];
    float4 _0_1_2DecalFalloff_3DecalAlphaMult;
    float4 _0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity;
};

struct Common_SG_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
};

struct Common_SG_PS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float3 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment Common_SG_PS_out Common_SG_PS(Common_SG_PS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    Common_SG_PS_out out = {};
    float3 _44 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0).xyz * PER_MATERIAL.MatDifColor.xyz;
    float4 _45 = float4(_44.x, _44.y, _44.z, float4(0.0).w);
    _45.w = 1.0;
    float3 _49 = (fast::normalize(in.in_var_TEXCOORD1) * 0.5) + float3(0.5);
    float4 _50 = float4(_49.x, _49.y, _49.z, float4(0.0).w);
    _50.w = 1.0;
    out.out_var_SV_Target0 = _45;
    out.out_var_SV_Target1 = _50;
    return out;
}

