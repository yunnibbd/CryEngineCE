#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float3x4 g_CameraMatrix;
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

struct DeferredSnowPOM_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DeferredSnowPOM_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DeferredSnowPOM_PS_out DeferredSnowPOM_PS(DeferredSnowPOM_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> dspSceneNormalTex [[texture(0)]], texture2d<float> dspSnowTex [[texture(1)]], texture2d<float> dspDepthTex [[texture(2)]], sampler dspPointClampSampler [[sampler(0)]])
{
    DeferredSnowPOM_PS_out out = {};
    float3 _81 = fast::normalize((dspSceneNormalTex.sample(dspPointClampSampler, in.in_var_TEXCOORD0.xy).xyz * 2.0) - float3(1.0)) * float3x3(PER_BATCH.g_CameraMatrix[0].xyz, PER_BATCH.g_CameraMatrix[1].xyz, PER_BATCH.g_CameraMatrix[2].xyz);
    float _82 = _81.y;
    float _85 = (CBPerViewGlobal.CV_NearFarClipDist.y * dspDepthTex.sample(dspPointClampSampler, in.in_var_TEXCOORD0.xy).x) + 9.9999999747524270787835121154785e-07;
    float4 _89 = float4(0.0);
    _89.x = ((((_82 * ((-512.0) * dspSnowTex.sample(dspPointClampSampler, in.in_var_TEXCOORD0.xy).w)) * 0.00999999977648258209228515625) / _85) * 0.100000001490116119384765625) + 0.5;
    _89.y = fast::clamp(-_82, 0.0, 1.0) / _85;
    out.out_var_SV_Target0 = _89;
    return out;
}

