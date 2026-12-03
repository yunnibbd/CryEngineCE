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

constant float4 _51 = {};

struct RainDropsFinalPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct RainDropsFinalPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float2 in_var_TEXCOORD1 [[user(locn1)]];
    float2 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment RainDropsFinalPS_out RainDropsFinalPS(RainDropsFinalPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], texture2d<float> texRainDrops_SceneTarget [[texture(0)]], texture2d<float> texRainDrops_Target [[texture(1)]], sampler ssRainDrops_Target [[sampler(0)]], sampler ssRainDrops_SceneTarget [[sampler(1)]])
{
    RainDropsFinalPS_out out = {};
    float3 _78 = fast::clamp((float3(texRainDrops_Target.sample(ssRainDrops_Target, in.in_var_TEXCOORD0).x, texRainDrops_Target.sample(ssRainDrops_Target, in.in_var_TEXCOORD1).x, texRainDrops_Target.sample(ssRainDrops_Target, in.in_var_TEXCOORD2).x) * 2.0) - float3(1.0), float3(0.0), float3(1.0));
    float _79 = _78.x;
    float3 _85 = fast::normalize(float3(_79 - _78.y, _79 - _78.z, 0.5));
    float2 _102 = _85.xy;
    float4 _129;
    _129.x = texRainDrops_SceneTarget.sample(ssRainDrops_SceneTarget, (in.in_var_TEXCOORD0 - ((_102 * 0.10999999940395355224609375) * 0.5))).x;
    _129.y = texRainDrops_SceneTarget.sample(ssRainDrops_SceneTarget, (in.in_var_TEXCOORD0 - ((_102 * 0.100000001490116119384765625) * 0.5))).y;
    _129.z = texRainDrops_SceneTarget.sample(ssRainDrops_SceneTarget, (in.in_var_TEXCOORD0 - ((_102 * 0.0900000035762786865234375) * 0.5))).z;
    float3 _147 = (CBPerViewGlobal.CV_SunColor.xyz * (0.25 * (powr(fast::clamp(_85.x + _85.y, 0.0, 1.0), 8.0) + fast::clamp(powr(abs(dot(fast::normalize(CBPerViewGlobal.CV_SunLightDir.xyz * float3x3(CBPerViewGlobal.CV_CameraRightVector.xyz, CBPerViewGlobal.CV_CameraUpVector.xyz, CBPerViewGlobal.CV_CameraFrontVector.xyz)).xy, float2(1.0, -1.0) * _102)), 4.0), 0.0, 1.0)))) + _129.xyz;
    out.out_var_SV_Target0 = float4(_147.x, _147.y, _147.z, texRainDrops_Target.sample(ssRainDrops_Target, in.in_var_TEXCOORD0).w);
    return out;
}

