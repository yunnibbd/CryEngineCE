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
    float2 _0_1SSSIndex_2_3;
};

constant float3 _65 = {};
constant float4 _67 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - in.in_var_TEXCOORD3.w) < 0.0)
    {
        discard_fragment();
    }
    float4 _94 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _95 = float3(_94.y, _94.x, _65.z);
    float2 _96 = _94.yx;
    _95.z = sqrt(fast::clamp(1.0 + dot(_96, -_96), 0.0, 1.0));
    int _129 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _131 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _95) * 0.5) + float3(0.5);
    float4 _132 = float4(_131.x, _131.y, _131.z, float4(0.0).w);
    _132.w = 0.0;
    float3 _134 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _135 = float4(_134.x, _134.y, _134.z, float4(0.0).w);
    _135.w = 0.0;
    float4 _137;
    _137.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _138 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _146 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _138), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _138) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _138) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _147 = float4(_137.x, _146.x, _146.y, _146.z);
    float4 _164;
    float4 _165;
    float4 _166;
    if (_129 == 1)
    {
        float4 _161 = _135;
        _161.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _162 = _132;
        _162.w = 0.0;
        _164 = _161;
        _165 = float4(_147.x, _147.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _166 = _162;
    }
    else
    {
        float4 _156;
        if (_129 == 2)
        {
            float4 _155 = _147;
            _155.z = 0.4980392158031463623046875;
            _156 = _155;
        }
        else
        {
            _156 = _147;
        }
        _164 = _135;
        _165 = _156;
        _166 = _132;
    }
    float4 _172 = _166;
    _172.w = (float(_129) + (_166.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _172;
    out.out_var_SV_Target1 = _164;
    out.out_var_SV_Target2 = _165;
    return out;
}

