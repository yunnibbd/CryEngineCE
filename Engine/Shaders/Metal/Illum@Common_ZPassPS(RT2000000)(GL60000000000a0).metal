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
    float2 _0_1SSSIndex_2_3;
};

constant float3 _69 = {};
constant float4 _71 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> specularTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> detailTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _87 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _88 = float3(_87.y, _87.x, _69.z);
    float2 _89 = _87.yx;
    _88.z = sqrt(fast::clamp(1.0 + dot(_89, -_89), 0.0, 1.0));
    float4 _115 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _118 = _88.xy + _115.xy;
    float _131 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float4 _145 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _151 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz;
    int _158 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _160 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * float3(_118.x, _118.y, _88.z)) * 0.5) + float3(0.5);
    float4 _161 = float4(_160.x, _160.y, _160.z, float4(0.0).w);
    _161.w = 0.0;
    float3 _163 = sqrt(_151 + (_151 * _115.z));
    float4 _164 = float4(_163.x, _163.y, _163.z, float4(0.0).w);
    _164.w = 0.0;
    float4 _166;
    _166.x = _131 + (_131 * _115.w);
    float3 _167 = sqrt(PER_MATERIAL.MatSpecColor.xyz * _145.xyz);
    float3 _175 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _167), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _167) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _167) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _176 = float4(_166.x, _175.x, _175.y, _175.z);
    float4 _193;
    float4 _194;
    float4 _195;
    if (_158 == 1)
    {
        float4 _190 = _164;
        _190.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _191 = _161;
        _191.w = 0.0;
        _193 = _190;
        _194 = float4(_176.x, _176.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _195 = _191;
    }
    else
    {
        float4 _185;
        if (_158 == 2)
        {
            float4 _184 = _176;
            _184.z = 0.4980392158031463623046875;
            _185 = _184;
        }
        else
        {
            _185 = _176;
        }
        _193 = _164;
        _194 = _185;
        _195 = _161;
    }
    float4 _201 = _195;
    _201.w = (float(_158) + (_195.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _201;
    out.out_var_SV_Target1 = _193;
    out.out_var_SV_Target2 = _194;
    return out;
}

