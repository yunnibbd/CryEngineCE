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

constant float4 _68 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> detailTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _100 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float _113 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _127 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz;
    int _134 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _136 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * float3(_100.x, _100.y, float3(0.0, 0.0, 1.0).z)) * 0.5) + float3(0.5);
    float4 _137 = float4(_136.x, _136.y, _136.z, float4(0.0).w);
    _137.w = 0.0;
    float3 _139 = sqrt(_127 + (_127 * _100.z));
    float4 _140 = float4(_139.x, _139.y, _139.z, float4(0.0).w);
    _140.w = 0.0;
    float4 _142;
    _142.x = _113 + (_113 * _100.w);
    float3 _143 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _151 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _143), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _143) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _143) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _152 = float4(_142.x, _151.x, _151.y, _151.z);
    float4 _169;
    float4 _170;
    float4 _171;
    if (_134 == 1)
    {
        float4 _166 = _140;
        _166.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _167 = _137;
        _167.w = 0.0;
        _169 = _166;
        _170 = float4(_152.x, _152.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _171 = _167;
    }
    else
    {
        float4 _161;
        if (_134 == 2)
        {
            float4 _160 = _152;
            _160.z = 0.4980392158031463623046875;
            _161 = _160;
        }
        else
        {
            _161 = _152;
        }
        _169 = _140;
        _170 = _161;
        _171 = _137;
    }
    float4 _177 = _171;
    _177.w = (float(_134) + (_171.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _177;
    out.out_var_SV_Target1 = _169;
    out.out_var_SV_Target2 = _170;
    return out;
}

