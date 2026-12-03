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
    float _0EmittanceMapGamma_1_2_3;
    char _m4_pad[88];
    float2 _0_1SSSIndex_2_3;
};

constant float3 _66 = {};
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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> specularTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - in.in_var_TEXCOORD3.w) < 0.0)
    {
        discard_fragment();
    }
    float4 _95 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _96 = float3(_95.y, _95.x, _66.z);
    float2 _97 = _95.yx;
    _96.z = sqrt(fast::clamp(1.0 + dot(_97, -_97), 0.0, 1.0));
    float4 _126 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    int _136 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _138 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _96) * 0.5) + float3(0.5);
    float4 _139 = float4(_138.x, _138.y, _138.z, float4(0.0).w);
    _139.w = 0.0;
    float3 _141 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _142 = float4(_141.x, _141.y, _141.z, float4(0.0).w);
    _142.w = 0.0;
    float4 _144;
    _144.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _145 = sqrt(PER_MATERIAL.MatSpecColor.xyz * _126.xyz);
    float3 _153 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _145), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _145) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _145) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _154 = float4(_144.x, _153.x, _153.y, _153.z);
    float4 _171;
    float4 _172;
    float4 _173;
    if (_136 == 1)
    {
        float4 _168 = _142;
        _168.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _169 = _139;
        _169.w = 0.0;
        _171 = _168;
        _172 = float4(_154.x, _154.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _173 = _169;
    }
    else
    {
        float4 _163;
        if (_136 == 2)
        {
            float4 _162 = _154;
            _162.z = 0.4980392158031463623046875;
            _163 = _162;
        }
        else
        {
            _163 = _154;
        }
        _171 = _142;
        _172 = _163;
        _173 = _139;
    }
    float4 _179 = _173;
    _179.w = (float(_136) + (_173.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _179;
    out.out_var_SV_Target1 = _171;
    out.out_var_SV_Target2 = _172;
    return out;
}

