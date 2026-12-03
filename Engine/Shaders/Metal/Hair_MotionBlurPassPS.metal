#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[576];
    float4 CM_DetailTilingAndAlphaRef;
    char _m1_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float4 _0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount;
    float4 SecondaryHighlightColor;
    float2 _0ShiftVariation_1DiffuseWrap_2_3;
};

struct Hair_MotionBlurPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Hair_MotionBlurPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment Hair_MotionBlurPassPS_out Hair_MotionBlurPassPS(Hair_MotionBlurPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    Hair_MotionBlurPassPS_out out = {};
    if ((fast::clamp(diffuseTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD2.xy)).w * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.y, 0.0, 1.0) - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float2 _77 = ((in.in_var_TEXCOORD1.xy / float2(in.in_var_TEXCOORD1.w)) - (in.in_var_TEXCOORD0.xy / float2(in.in_var_TEXCOORD0.w))) * 1.0;
    float2 _84 = ((sqrt(abs(_77)) * select(float2(-1.0), float2(1.0), _77 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target0 = float4(_84.x, _84.y, float4(1.0).z, float4(1.0).w);
    return out;
}

