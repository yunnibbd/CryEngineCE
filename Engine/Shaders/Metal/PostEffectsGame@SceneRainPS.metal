#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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

struct type_CBSceneRain
{
    float4x4 sceneRainMtx;
    float4 unscaledFactor;
    float4 sceneRainParams0;
    float4 sceneRainParams1;
};

constant float4 _53 = {};

struct SceneRainPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SceneRainPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment SceneRainPS_out SceneRainPS(SceneRainPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBSceneRain& CBSceneRain [[buffer(1)]], texture2d<float> rnRainfallTex [[texture(0)]], texture2d<float> rnDepthTex [[texture(1)]], texture2d<float> rnRainfallNormTex [[texture(2)]], texture2d<float> rnHDRFinalBloomTex [[texture(3)]], texture2d<float> rnHDRToneMapTex [[texture(4)]], sampler rnTrilinearClampSampler [[sampler(0)]], sampler rnTrilinearWrapSampler [[sampler(1)]], sampler rnPointClampSampler [[sampler(2)]])
{
    SceneRainPS_out out = {};
    float4 _102;
    _102.w = ((rnRainfallTex.sample(rnTrilinearWrapSampler, in.in_var_TEXCOORD2.xy).x * in.in_var_TEXCOORD4.x) + (rnRainfallTex.sample(rnTrilinearWrapSampler, in.in_var_TEXCOORD2.zw).x * in.in_var_TEXCOORD4.y)) * ((fast::clamp(((CBPerViewGlobal.CV_NearFarClipDist.y * rnDepthTex.sample(rnPointClampSampler, (in.in_var_TEXCOORD1.xy / float2(in.in_var_TEXCOORD1.w)), level(0.0)).x) - in.in_var_TEXCOORD1.w) * 2.0, 0.0, 1.0) * fast::clamp(in.in_var_TEXCOORD4.z, 0.0, 1.0)) * fast::clamp(10.0 * (1.0 - in.in_var_TEXCOORD4.z), 0.0, 1.0));
    float2 _122 = (in.in_var_TEXCOORD0.xy / float2(in.in_var_TEXCOORD0.w)) + (((rnRainfallNormTex.sample(rnTrilinearWrapSampler, in.in_var_TEXCOORD2.xy).yx * in.in_var_TEXCOORD4.x) + (rnRainfallNormTex.sample(rnTrilinearWrapSampler, in.in_var_TEXCOORD2.zw).yx * in.in_var_TEXCOORD4.y)) * float2(0.0300000011920928955078125, 0.060000002384185791015625));
    float3 _141 = float3(CBSceneRain.sceneRainParams1.y * rnHDRToneMapTex.sample(rnTrilinearClampSampler, _122, level(0.0)).x).xyz + (rnHDRFinalBloomTex.sample(rnPointClampSampler, _122, level(0.0)).xyz * CBSceneRain.sceneRainParams1.x);
    out.out_var_SV_Target0 = float4(_141.x, _141.y, _141.z, _102.w);
    return out;
}

