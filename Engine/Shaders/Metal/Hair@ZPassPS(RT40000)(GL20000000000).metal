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

constant float4 _44 = {};

struct ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct ZPassPS_in
{
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment ZPassPS_out ZPassPS(ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsFittingTex [[texture(0)]], sampler ssPointClamp [[sampler(0)]])
{
    ZPassPS_out out = {};
    float3 _64 = fast::normalize(((((fast::normalize(cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * 0.5) + float3(0.5)).xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _65 = abs(_64);
    float _66 = _65.z;
    float _68 = _65.y;
    float _70 = precise::max(_66, precise::max(_65.x, _68));
    float2 _79 = select(_65.xy, select(_65.xz, _65.yz, bool2(_68 < _70)), bool2(_66 < _70));
    float2 _85 = select(_79, _79.yx, bool2(_79.x < _79.y));
    float _86 = _85.x;
    float3 _102 = (((_64 / float3(_70)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_86, _85.y / _86, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _103 = float4(_102.x, _102.y, _102.z, float4(0.0).w);
    float4 _104;
    _104.x = PER_MATERIAL.MatSpecColor.w;
    _103.w = 0.0;
    out.out_var_SV_Target0 = _103;
    out.out_var_SV_Target1 = float4(0.707106769084930419921875, 0.707106769084930419921875, 0.707106769084930419921875, 0.0);
    out.out_var_SV_Target2 = float4(_104.x, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).x, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
    return out;
}

