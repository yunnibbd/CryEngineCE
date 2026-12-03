#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[464];
    float4 MatSpecColor;
    char _m1_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float4 _0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount;
    float4 SecondaryHighlightColor;
    float4 _0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold;
};

constant float4 _41 = {};

struct ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment ZPassPS_out ZPassPS(ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    ZPassPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - in.in_var_TEXCOORD0.w) < 0.0)
    {
        discard_fragment();
    }
    float3 _68 = (fast::normalize(cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * 0.5) + float3(0.5);
    float4 _69 = float4(_68.x, _68.y, _68.z, float4(0.0).w);
    float4 _70;
    _70.x = PER_MATERIAL.MatSpecColor.w;
    _69.w = 0.0;
    out.out_var_SV_Target0 = _69;
    out.out_var_SV_Target1 = float4(0.707106769084930419921875, 0.707106769084930419921875, 0.707106769084930419921875, 0.0);
    out.out_var_SV_Target2 = float4(_70.x, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).x, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
    return out;
}

