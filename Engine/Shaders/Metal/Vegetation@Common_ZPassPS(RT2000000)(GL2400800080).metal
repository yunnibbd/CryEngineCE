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
    float _0CapOpacityFalloff_1_2_3;
    float4 TransmittanceColor;
    float2 _0NormalViewDependency_1BackDiffuseMultiplier_2_3;
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m8_pad[16];
    float _0VertexAlphaBlendFactor_1_2_3;
};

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
    float3 in_var_TEXCOORD4 [[user(locn5)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> detailTex [[texture(0)]], texture2d<float> opacityTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _106 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float _125 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _141 = (diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz;
    float3 _159 = (fast::normalize(fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * float3(_106.x, _106.y, float3(0.0, 0.0, 1.0).z)) - (fast::normalize(in.in_var_TEXCOORD4) * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x)) * 0.5) + float3(0.5);
    float4 _160 = float4(_159.x, _159.y, _159.z, float4(0.0).w);
    float3 _161 = sqrt(_141 + (_141 * _106.z));
    float4 _162 = float4(_161.x, _161.y, _161.z, float4(0.0).w);
    float4 _163;
    _163.x = _125 + (_125 * _106.w);
    float3 _166 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), sqrt(PER_MATERIAL.MatSpecColor.xyz)), _72, _72);
    float4 _167 = float4(_163.x, _166.x, _166.y, _166.z);
    _162.w = 0.0;
    float3 _169 = sqrt(PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, 0.0, 1.0));
    float _170 = dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _169);
    float3 _177 = float3(_170, (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _169) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _169) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    _160.w = (1.0 + (_170 * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _160;
    out.out_var_SV_Target1 = _162;
    out.out_var_SV_Target2 = float4(_167.x, _167.y, _177.y, _177.z);
    return out;
}

