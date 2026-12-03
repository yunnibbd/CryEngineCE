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
    float4 _0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount;
    float4 SecondaryHighlightColor;
    float2 _0ShiftVariation_1DiffuseWrap_2_3;
};

struct type_CBPerViewGlobal
{
    float4x4 CV_ViewProjZeroMatr;
    float4 CV_AnimGenParams;
    float4x4 CV_ViewProjMatr;
    float4x4 CV_ViewProjNearestMatr;
    float4x4 CV_InvViewProj;
    float4x4 CV_PrevViewProjMatr;
    float4x4 CV_PrevViewProjNearestMatr;
    float3x4 CV_ScreenToWorldBasis;
    float4 CV_TessInfo;
    float4 CV_WorldViewPosition;
    float4 CV_CameraRightVector;
    float4 CV_CameraFrontVector;
    float4 CV_CameraUpVector;
    float4 CV_ScreenSize;
    float4 CV_HPosScale;
    float4 CV_ProjRatio;
    float4 CV_NearestScaled;
    float4 CV_NearFarClipDist;
    float4 CV_SunLightDir;
    float4 CV_SunColor;
    float4 CV_SkyColor;
    float4 CV_FogColor;
    float4 CV_TerrainInfo;
    float4 CV_DecalZFightingRemedy;
    float4x4 CV_FrustumPlaneEquation;
    float4 CV_WindGridOffset;
    float4x4 CV_ViewMatr;
    float4x4 CV_InvViewMatr;
    float4x4 CV_ProjMatr;
    float4x4 CV_ProjMatrUnjittered;
};

constant float3 _71 = {};

struct HairOpaquePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct HairOpaquePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment HairOpaquePS_out HairOpaquePS(HairOpaquePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> Fwd_SceneDepth [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    HairOpaquePS_out out = {};
    float4 _82 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _87 = fast::clamp(_82.w * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.y, 0.0, 1.0);
    float3 _93 = cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w;
    float2 _98 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
    float3 _104 = _82.xyz * PER_MATERIAL.MatDifColor.xyz;
    float4 _108 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _119 = fast::clamp(PER_MATERIAL.MatSpecColor.w, 0.5, 0.89999997615814208984375);
    float4 _123 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _124 = float3(_123.y, _123.x, _71.z);
    float2 _125 = _123.yx;
    _124.z = sqrt(fast::clamp(1.0 + dot(_125, -_125), 0.0, 1.0));
    float3 _134 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, _93) * _124);
    float _173;
    if (PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x > 0.0)
    {
        float2 _153 = precise::max(precise::min(_98 * CBPerViewGlobal.CV_ScreenSize.xy, CBPerViewGlobal.CV_ScreenSize.xy - float2(1.0)), float2(0.0));
        _173 = _87 * fast::clamp(mix(1.0, fast::clamp(abs(in.in_var_TEXCOORD4.w - (Fwd_SceneDepth.read(uint2(int3(int(_153.x), int(_153.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y)) * 100.0, 0.0, 1.0), PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x), 0.0, 1.0);
    }
    else
    {
        _173 = _87;
    }
    float2 _177 = _98 * CBPerViewGlobal.CV_ScreenSize.xy;
    int3 _183 = int4(int(_177.x), int(_177.y), 0, 0).xyz;
    float3 _194 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_183.xy), uint(_183.z), 0).x);
    float3 _198 = fast::normalize((-fast::normalize(in.in_var_TEXCOORD3.xyz)) + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _199 = dot(_134, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _203 = 1.0 + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3.y;
    float _215 = dot(fast::normalize(in.in_var_TEXCOORD2.xyz), _198);
    float _232 = dot(fast::normalize(in.in_var_TEXCOORD2.xyz + ((_134 * in.in_var_TEXCOORD1.w) * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.w)), _198);
    float _243 = precise::max(1.0, 0.300000011920928955078125);
    float3 _249 = (((float3(fast::clamp((((_199 + dot(_93, CBPerViewGlobal.CV_SunLightDir.xyz)) * 0.5) + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3.y) / (_203 * _203), 0.0, 1.0)) * _243) * _194) * _104) + (((((precise::min(float3(_108.xyz) * PER_MATERIAL.MatSpecColor.xyz, float3(0.04500000178813934326171875)) * powr(sqrt(precise::max(1.0 - (_215 * _215), 0.00999999977648258209228515625)), exp2((10.0 * _119) + 1.0))) + ((PER_MATERIAL.SecondaryHighlightColor.xyz * powr(sqrt(precise::max(1.0 - (_232 * _232), 0.00999999977648258209228515625)), exp2((10.0 * precise::max(_119 / PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.z, 0.4000000059604644775390625)) + 1.0))) * _104)) * fast::clamp(_199, 0.0, 1.0)) * _243) * _194);
    float4 _253 = float4(_249, _173);
    out.out_var_SV_Target0 = float4(_253.x, _253.y, _253.z, _253.w);
    return out;
}

