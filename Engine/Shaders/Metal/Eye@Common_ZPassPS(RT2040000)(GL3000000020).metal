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
    float4 _0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing;
    float4 IrisColor;
    float2 _0CorneaRefraction_1CorneaSmoothness_2_3;
};

constant float3 _65 = {};
constant float4 _66 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _83 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _84 = float3(_83.y, _83.x, _65.z);
    float2 _85 = _83.yx;
    _84.z = sqrt(fast::clamp(1.0 + dot(_85, -_85), 0.0, 1.0));
    float3 _124 = fast::normalize(((((fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _84) * 0.5) + float3(0.5)).xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _125 = abs(_124);
    float _126 = _125.z;
    float _128 = _125.y;
    float _130 = precise::max(_126, precise::max(_125.x, _128));
    float2 _139 = select(_125.xy, select(_125.xz, _125.yz, bool2(_128 < _130)), bool2(_126 < _130));
    float2 _145 = select(_139, _139.yx, bool2(_139.x < _139.y));
    float _146 = _145.x;
    float3 _162 = (((_124 / float3(_130)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_146, _145.y / _146, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _163 = float4(_162.x, _162.y, _162.z, float4(0.0).w);
    float3 _164 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _165 = float4(_164.x, _164.y, _164.z, float4(0.0).w);
    _165.w = 0.0;
    float4 _167;
    _167.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _168 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _176 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _168), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _168) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _168) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    _163.w = 0.0;
    out.out_var_SV_Target0 = _163;
    out.out_var_SV_Target1 = _165;
    out.out_var_SV_Target2 = float4(_167.x, _176.x, _176.y, _176.z);
    return out;
}

