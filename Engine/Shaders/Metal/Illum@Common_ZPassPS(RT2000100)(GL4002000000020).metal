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
    float4 in_var_COLOR0 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - in.in_var_TEXCOORD3.w) < 0.0)
    {
        discard_fragment();
    }
    float4 _96 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _97 = float3(_96.y, _96.x, _66.z);
    float2 _98 = _96.yx;
    _97.z = sqrt(fast::clamp(1.0 + dot(_98, -_98), 0.0, 1.0));
    int _133 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _135 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _97) * 0.5) + float3(0.5);
    float4 _136 = float4(_135.x, _135.y, _135.z, float4(0.0).w);
    _136.w = 0.0;
    float3 _138 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _139 = float4(_138.x, _138.y, _138.z, float4(0.0).w);
    _139.w = 0.0;
    float4 _141;
    _141.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _142 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _150 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _142), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _142) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _142) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _151 = float4(_141.x, _150.x, _150.y, _150.z);
    float4 _168;
    float4 _169;
    float4 _170;
    if (_133 == 1)
    {
        float4 _165 = _139;
        _165.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _166 = _136;
        _166.w = 0.0;
        _168 = _165;
        _169 = float4(_151.x, _151.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _170 = _166;
    }
    else
    {
        float4 _160;
        if (_133 == 2)
        {
            float4 _159 = _151;
            _159.z = 0.4980392158031463623046875;
            _160 = _159;
        }
        else
        {
            _160 = _151;
        }
        _168 = _139;
        _169 = _160;
        _170 = _136;
    }
    float4 _176 = _170;
    _176.w = (float(_133) + (_170.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _176;
    out.out_var_SV_Target1 = _168;
    out.out_var_SV_Target2 = _169;
    return out;
}

