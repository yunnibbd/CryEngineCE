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

constant float4 _62 = {};

struct ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
    float4 out_var_SV_Target3 [[color(3)]];
};

struct ZPassPS_in
{
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float3 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment ZPassPS_out ZPassPS(ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsFittingTex [[texture(0)]], sampler ssPointClamp [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    float3 _84 = fast::normalize(((((fast::normalize(cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * 0.5) + float3(0.5)).xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _85 = abs(_84);
    float _86 = _85.z;
    float _88 = _85.y;
    float _90 = precise::max(_86, precise::max(_85.x, _88));
    float2 _99 = select(_85.xy, select(_85.xz, _85.yz, bool2(_88 < _90)), bool2(_86 < _90));
    float2 _105 = select(_99, _99.yx, bool2(_99.x < _99.y));
    float _106 = _105.x;
    float3 _122 = (((_84 / float3(_90)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_106, _105.y / _106, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _123 = float4(_122.x, _122.y, _122.z, float4(0.0).w);
    float4 _124;
    _124.x = PER_MATERIAL.MatSpecColor.w;
    _123.w = 0.0;
    float2 _139 = ((in.in_var_TEXCOORD3.xy / float2(in.in_var_TEXCOORD3.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _123;
    out.out_var_SV_Target1 = float4(0.707106769084930419921875, 0.707106769084930419921875, 0.707106769084930419921875, 0.0);
    out.out_var_SV_Target2 = float4(_124.x, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).x, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
    out_var_SV_Target3 = ((sqrt(abs(_139)) * select(float2(-1.0), float2(1.0), _139 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

