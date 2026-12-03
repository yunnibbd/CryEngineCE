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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

struct Hair_MotionBlurPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct Hair_MotionBlurPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex Hair_MotionBlurPassVS_out Hair_MotionBlurPassVS(Hair_MotionBlurPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]])
{
    Hair_MotionBlurPassVS_out out = {};
    float4 _57 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _60 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4x4 _66 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _66[0] = CBPerDraw.CD_WorldMatrix[0];
    _66[1] = CBPerDraw.CD_WorldMatrix[1];
    _66[2] = CBPerDraw.CD_WorldMatrix[2];
    _66[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _66[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _66[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4 _87 = (_57 * _66) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float2 _98 = float2(CBPerViewGlobal.CV_HPosScale.xy);
    float2 _99 = (((_87.xy * float2(1.0, -1.0)) + _87.ww) * 0.5).xy * _98;
    float4 _113 = (float4(_57.x, _57.y, _57.z, _57.w) * float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0))) * (float4x4(CBPerDraw.CD_PrevWorldMatrix[0u], CBPerDraw.CD_PrevWorldMatrix[1u], CBPerDraw.CD_PrevWorldMatrix[2u], float4(0.0, 0.0, 0.0, 1.0)) * CBPerViewGlobal.CV_PrevViewProjMatr);
    float2 _120 = (((_113.xy * float2(1.0, -1.0)) + _113.ww) * 0.5).xy * _98;
    _60.w = 0.0;
    _60.z = 0.0;
    out.gl_Position = _87;
    out.out_var_TEXCOORD0 = float4(_99.x, _99.y, _87.z, _87.w);
    out.out_var_TEXCOORD1 = float4(_120.x, _120.y, _113.z, _113.w);
    out.out_var_TEXCOORD2 = _60;
    return out;
}

