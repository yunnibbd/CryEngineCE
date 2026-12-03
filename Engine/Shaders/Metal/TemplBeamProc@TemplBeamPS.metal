#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[608];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m1_pad[48];
    float4 _0BeamLength_1OrigLength_2OrigWidth_3StartRadius;
    float4 _0EndRadius_1FinalMultiplier_2SoftIntersectionFactor_3viewDependencyFactor;
    float4 StartColor;
    float4 EndColor;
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

struct TemplBeamPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TemplBeamPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment TemplBeamPS_out TemplBeamPS(TemplBeamPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> linearDepthTex [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    TemplBeamPS_out out = {};
    float4 _48 = in.in_var_TEXCOORD2;
    float2 _62 = (in.in_var_TEXCOORD1.xy / float2(in.in_var_TEXCOORD1.w)) * CBPerViewGlobal.CV_ScreenSize.xy;
    _48.w = 1.0;
    out.out_var_SV_Target0 = ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy) * _48) * precise::min(fast::clamp(PER_MATERIAL._0EndRadius_1FinalMultiplier_2SoftIntersectionFactor_3viewDependencyFactor.z * precise::min((linearDepthTex.read(uint2(int3(int(_62.x), int(_62.y), 0).xy), 0) * CBPerViewGlobal.CV_NearFarClipDist.y).x - in.in_var_TEXCOORD1.w, in.in_var_TEXCOORD1.w), 0.0, 1.0), fast::clamp(PER_MATERIAL._0EndRadius_1FinalMultiplier_2SoftIntersectionFactor_3viewDependencyFactor.z * (in.in_var_TEXCOORD1.w - CBPerViewGlobal.CV_NearFarClipDist.x), 0.0, 1.0))) * 1.0;
    return out;
}

