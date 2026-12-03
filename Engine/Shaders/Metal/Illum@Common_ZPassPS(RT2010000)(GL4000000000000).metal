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

constant float4 _54 = {};
constant float _55 = {};

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> smoothnessTex [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _77 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    int _88 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _90 = (fast::normalize(in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * 0.5) + float3(0.5);
    float4 _91 = float4(_90.x, _90.y, _90.z, float4(0.0).w);
    float3 _92 = sqrt(_77.xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _93 = float4(_92.x, _92.y, _92.z, float4(0.0).w);
    float4 _94;
    _94.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _95 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _100 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _95), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _95) * 0.4980392158031463623046875) + 0.4980392158031463623046875, _55);
    float4 _101 = float4(_94.x, _100.x, _100.y, _100.z);
    float4 _112;
    if (_88 == 1)
    {
        _112 = float4(_101.x, _101.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
    }
    else
    {
        float4 _110;
        if (_88 == 2)
        {
            float4 _109 = _101;
            _109.z = 0.4980392158031463623046875;
            _110 = _109;
        }
        else
        {
            _110 = _101;
        }
        _112 = _110;
    }
    float _121 = fast::clamp(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w * PER_MATERIAL.MatDifColor.w, 0.0, 1.0);
    _91.w = _121;
    _93.w = _121;
    float4 _124 = _112;
    _124.w = _121;
    out.out_var_SV_Target0 = _91;
    out.out_var_SV_Target1 = _93;
    out.out_var_SV_Target2 = _124;
    return out;
}

