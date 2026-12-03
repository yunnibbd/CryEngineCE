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
    float _0CapOpacityFalloff_1_2_3;
    float4 TransmittanceColor;
    float2 _0NormalViewDependency_1BackDiffuseMultiplier_2_3;
    char _m6_pad[40];
    float _0VertexAlphaBlendFactor_1_2_3;
};

constant float3 _68 = {};
constant float4 _69 = {};
constant float _70 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> opacityTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - in.in_var_TEXCOORD3.w) < 0.0)
    {
        discard_fragment();
    }
    float4 _99 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _100 = float3(_99.y, _99.x, _68.z);
    float2 _101 = _99.yx;
    _100.z = sqrt(fast::clamp(1.0 + dot(_101, -_101), 0.0, 1.0));
    float3 _153 = (fast::normalize(fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _100) - (fast::normalize(in.in_var_TEXCOORD4) * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x)) * 0.5) + float3(0.5);
    float4 _154 = float4(_153.x, _153.y, _153.z, float4(0.0).w);
    float3 _155 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _156 = float4(_155.x, _155.y, _155.z, float4(0.0).w);
    float4 _157;
    _157.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _160 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), sqrt(PER_MATERIAL.MatSpecColor.xyz)), _70, _70);
    float4 _161 = float4(_157.x, _160.x, _160.y, _160.z);
    _156.w = 0.0;
    float3 _163 = sqrt(PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, 0.0, 1.0));
    float _164 = dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _163);
    float3 _171 = float3(_164, (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _163) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _163) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    _154.w = (1.0 + (_164 * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _154;
    out.out_var_SV_Target1 = _156;
    out.out_var_SV_Target2 = float4(_161.x, _161.y, _171.y, _171.z);
    return out;
}

