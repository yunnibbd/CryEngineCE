#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float3 _0EmittanceMapGamma_1_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[64];
    float4 _0_1_2DecalFalloff_3DecalAlphaMult;
    float4 _0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity;
};

constant float3 _64 = {};
constant float4 _65 = {};
constant float _66 = {};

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
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> DecalOpacityTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _82 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _83 = float3(_82.y, _82.x, _64.z);
    float2 _84 = _82.yx;
    _83.z = sqrt(fast::clamp(1.0 + dot(_84, -_84), 0.0, 1.0));
    float3 _117 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _83) * 0.5) + float3(0.5);
    float4 _118 = float4(_117.x, _117.y, _117.z, float4(0.0).w);
    float3 _119 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _120 = float4(_119.x, _119.y, _119.z, float4(0.0).w);
    float4 _121;
    _121.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _122 = sqrt(float3(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))));
    float3 _127 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _122), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _122) * 0.4980392158031463623046875) + 0.4980392158031463623046875, _66);
    float4 _128 = float4(_121.x, _127.x, _127.y, _127.z);
    float _151 = fast::clamp(fast::clamp(powr(((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w * PER_MATERIAL.MatDifColor.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0), 0.0, 1.0);
    _118.w = _151 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.z;
    _120.w = _151 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.y;
    _128.w = _151 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.w;
    out.out_var_SV_Target0 = _118;
    out.out_var_SV_Target1 = _120;
    out.out_var_SV_Target2 = _128;
    return out;
}

