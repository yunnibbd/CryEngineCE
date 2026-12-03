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
    float4 in_var_COLOR0 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> detailTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _88 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _89 = float3(_88.y, _88.x, _69.z);
    float2 _90 = _88.yx;
    _89.z = sqrt(fast::clamp(1.0 + dot(_90, -_90), 0.0, 1.0));
    float4 _116 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _119 = _89.xy + _116.xy;
    float _132 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _148 = (diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz;
    int _155 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _157 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * float3(_119.x, _119.y, _89.z)) * 0.5) + float3(0.5);
    float4 _158 = float4(_157.x, _157.y, _157.z, float4(0.0).w);
    _158.w = 0.0;
    float3 _160 = sqrt(_148 + (_148 * _116.z));
    float4 _161 = float4(_160.x, _160.y, _160.z, float4(0.0).w);
    _161.w = 0.0;
    float4 _163;
    _163.x = _132 + (_132 * _116.w);
    float3 _164 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _172 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _164), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _164) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _164) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _173 = float4(_163.x, _172.x, _172.y, _172.z);
    float4 _190;
    float4 _191;
    float4 _192;
    if (_155 == 1)
    {
        float4 _187 = _161;
        _187.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _188 = _158;
        _188.w = 0.0;
        _190 = _187;
        _191 = float4(_173.x, _173.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _192 = _188;
    }
    else
    {
        float4 _182;
        if (_155 == 2)
        {
            float4 _181 = _173;
            _181.z = 0.4980392158031463623046875;
            _182 = _181;
        }
        else
        {
            _182 = _173;
        }
        _190 = _161;
        _191 = _182;
        _192 = _158;
    }
    float4 _198 = _192;
    _198.w = (float(_155) + (_192.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _198;
    out.out_var_SV_Target1 = _190;
    out.out_var_SV_Target2 = _191;
    return out;
}

