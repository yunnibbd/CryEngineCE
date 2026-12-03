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

constant float3 _70 = {};
constant float4 _72 = {};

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
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - in.in_var_TEXCOORD3.w) < 0.0)
    {
        discard_fragment();
    }
    float4 _99 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _100 = float3(_99.y, _99.x, _70.z);
    float2 _101 = _99.yx;
    _100.z = sqrt(fast::clamp(1.0 + dot(_101, -_101), 0.0, 1.0));
    float4 _127 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _130 = _100.xy + _127.xy;
    float _143 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float4 _157 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _163 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz;
    int _170 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _172 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * float3(_130.x, _130.y, _100.z)) * 0.5) + float3(0.5);
    float4 _173 = float4(_172.x, _172.y, _172.z, float4(0.0).w);
    _173.w = 0.0;
    float3 _175 = sqrt(_163 + (_163 * _127.z));
    float4 _176 = float4(_175.x, _175.y, _175.z, float4(0.0).w);
    _176.w = 0.0;
    float4 _178;
    _178.x = _143 + (_143 * _127.w);
    float3 _179 = sqrt(PER_MATERIAL.MatSpecColor.xyz * _157.xyz);
    float3 _187 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _179), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _179) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _179) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _188 = float4(_178.x, _187.x, _187.y, _187.z);
    float4 _205;
    float4 _206;
    float4 _207;
    if (_170 == 1)
    {
        float4 _202 = _176;
        _202.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _203 = _173;
        _203.w = 0.0;
        _205 = _202;
        _206 = float4(_188.x, _188.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _207 = _203;
    }
    else
    {
        float4 _197;
        if (_170 == 2)
        {
            float4 _196 = _188;
            _196.z = 0.4980392158031463623046875;
            _197 = _196;
        }
        else
        {
            _197 = _188;
        }
        _205 = _176;
        _206 = _197;
        _207 = _173;
    }
    float4 _213 = _207;
    _213.w = (float(_170) + (_207.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _213;
    out.out_var_SV_Target1 = _205;
    out.out_var_SV_Target2 = _206;
    return out;
}

