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

struct type_CBSnowCluster
{
    float4 vWaterLevel;
    float4 vSnowFlakeParams;
    float4 vSnowClusterPos;
    float4 vSnowClusterPosPrev;
    float3x4 mSnowOccMatr;
};

struct SceneSnowPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
};

struct SceneSnowPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment SceneSnowPS_out SceneSnowPS(SceneSnowPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBSnowCluster& CBSnowCluster [[buffer(1)]], texture2d<float> snSceneTargetTex [[texture(0)]], texture2d<float> snSnowFlakesTex [[texture(1)]], texture2d<float> snDepthTex [[texture(2)]], sampler snPointClampSampler [[sampler(0)]], sampler snTrilinearWrapSampler [[sampler(1)]])
{
    SceneSnowPS_out out = {};
    float2 _68 = in.in_var_TEXCOORD1.xy / float2(in.in_var_TEXCOORD1.w);
    float2 _72 = _68 * CBPerViewGlobal.CV_ScreenSize.xy;
    float _91 = fast::clamp((in.in_var_TEXCOORD1.z - (CBSnowCluster.vWaterLevel.x - 0.125)) * 4.0, 0.0, 1.0);
    float4 _101 = snSnowFlakesTex.sample(snTrilinearWrapSampler, in.in_var_TEXCOORD0.xy);
    float _105 = mix(_101.x, _101.y, in.in_var_TEXCOORD0.w);
    float4 _120 = snSceneTargetTex.sample(snPointClampSampler, (_68 + ((((_101.zw * 2.0) - float2(1.0)) * (1.0 - in.in_var_TEXCOORD0.w)) * 0.25)), level(0.0));
    float3 _132 = _120.xyz + (float3(_105 * CBSnowCluster.vSnowFlakeParams.x) * ((CBPerViewGlobal.CV_SunColor.xyz * in.in_var_TEXCOORD2.w) + CBPerViewGlobal.CV_SkyColor.xyz));
    float4 _133 = float4(_132.x, _132.y, _132.z, _120.w);
    _133.w = (_105 * ((fast::clamp(((CBPerViewGlobal.CV_NearFarClipDist.y * snDepthTex.read(uint2(int3(int(_72.x), int(_72.y), 0).xy), 0).x) - in.in_var_TEXCOORD1.w) * 2.0, 0.0, 1.0) * _91) * _91)) * in.in_var_TEXCOORD0.z;
    float2 _145 = ((sqrt(abs(in.in_var_TEXCOORD2.xy)) * select(float2(-1.0), float2(1.0), in.in_var_TEXCOORD2.xy > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    float2 _148 = float2(0.0, fast::clamp(_105 * 1000.0, 0.0, 1.0));
    out.out_var_SV_Target0 = _133;
    out.out_var_SV_Target1 = float4(_145.x, _145.y, _148.x, _148.y);
    return out;
}

