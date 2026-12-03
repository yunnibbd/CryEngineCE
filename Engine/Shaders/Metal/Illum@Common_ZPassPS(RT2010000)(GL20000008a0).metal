#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[96];
    float4 CM_DetailTilingAndAlphaRef;
    char _m3_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m4_pad[48];
    float _0EmittanceMapGamma_1_2_3;
    char _m5_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m6_pad[48];
    float4 _0_1_2DecalFalloff_3DecalAlphaMult;
    float4 _0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity;
};

constant float3 _70 = {};
constant float4 _71 = {};
constant float _72 = {};

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_COLOR0 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> detailTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> DecalOpacityTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _89 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _90 = float3(_89.y, _89.x, _70.z);
    float2 _91 = _89.yx;
    _90.z = sqrt(fast::clamp(1.0 + dot(_91, -_91), 0.0, 1.0));
    float4 _117 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _120 = _90.xy + _117.xy;
    float _133 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _149 = (diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz;
    float3 _156 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * float3(_120.x, _120.y, _90.z)) * 0.5) + float3(0.5);
    float4 _157 = float4(_156.x, _156.y, _156.z, float4(0.0).w);
    float3 _158 = sqrt(_149 + (_149 * _117.z));
    float4 _159 = float4(_158.x, _158.y, _158.z, float4(0.0).w);
    float4 _160;
    _160.x = _133 + (_133 * _117.w);
    float3 _161 = sqrt(float3(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))));
    float3 _166 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _161), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _161) * 0.4980392158031463623046875) + 0.4980392158031463623046875, _72);
    float4 _167 = float4(_160.x, _166.x, _166.y, _166.z);
    float _193 = fast::clamp(fast::clamp(powr((((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w * PER_MATERIAL.MatDifColor.w) * in.in_var_COLOR0.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0), 0.0, 1.0);
    _157.w = _193 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.z;
    _159.w = _193 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.y;
    _167.w = _193 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.w;
    out.out_var_SV_Target0 = _157;
    out.out_var_SV_Target1 = _159;
    out.out_var_SV_Target2 = _167;
    return out;
}

