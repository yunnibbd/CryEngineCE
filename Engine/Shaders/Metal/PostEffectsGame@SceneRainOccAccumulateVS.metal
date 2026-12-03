#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4x4 sceneRainOccMtx;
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

struct SceneRainOccAccumulateVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float3 out_var_TEXCOORD1 [[user(locn1)]];
    float3 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct SceneRainOccAccumulateVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float3 in_var_TEXCOORD1 [[attribute(2)]];
};

vertex SceneRainOccAccumulateVS_out SceneRainOccAccumulateVS(SceneRainOccAccumulateVS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]])
{
    SceneRainOccAccumulateVS_out out = {};
    float2 _52 = (in.in_var_POSITION.xy * float2(2.0, -2.0)) - float2(1.0, -1.0);
    float2 _54 = in.in_var_POSITION.xy * 4.0;
    float4 _62 = float4(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w, 1.0);
    float4 _67 = float4(fast::normalize(in.in_var_TEXCOORD1), 0.0);
    float3x4 _73 = float3x4(PER_BATCH.sceneRainOccMtx[0], PER_BATCH.sceneRainOccMtx[1], PER_BATCH.sceneRainOccMtx[2]);
    float3 _76 = (_62 + (_67 * 1.0)) * _73;
    float3 _79 = (_62 + (_67 * 64.0)) * _73;
    float2 _81 = float2(1.0) - _76.yz;
    float2 _84 = float2(1.0) - _79.yz;
    out.gl_Position = float4(_52.x, _52.y, in.in_var_POSITION.z, in.in_var_POSITION.w);
    out.out_var_TEXCOORD0 = float4(in.in_var_POSITION.x, in.in_var_POSITION.y, _54.x, _54.y);
    out.out_var_TEXCOORD1 = float3(_76.x, _81.x, _81.y);
    out.out_var_TEXCOORD2 = float3(_79.x, _84.x, _84.y);
    return out;
}

