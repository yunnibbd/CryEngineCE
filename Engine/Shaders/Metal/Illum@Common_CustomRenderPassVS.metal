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

struct Common_CustomRenderPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1_centroid [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct Common_CustomRenderPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex Common_CustomRenderPassVS_out Common_CustomRenderPassVS(Common_CustomRenderPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]])
{
    Common_CustomRenderPassVS_out out = {};
    float4 _59 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _62 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4x4 _70 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _70[0] = CBPerDraw.CD_WorldMatrix[0];
    _70[1] = CBPerDraw.CD_WorldMatrix[1];
    _70[2] = CBPerDraw.CD_WorldMatrix[2];
    float _78 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _70[0].w = _78;
    float _83 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _70[1].w = _83;
    float _88 = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    _70[2].w = _88;
    float4 _91 = float4(_59.x, _59.y, _59.z, _59.w) * _70;
    float4 _93 = (_59 * _70) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    _62.z = _93.w;
    _62.w = fract(length(float3(_78, _83, _88) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w))) + 0.00999999977648258209228515625;
    float2 _115 = (((_93.xy * float2(1.0, -1.0)) + _93.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    out.gl_Position = _93;
    out.out_var_TEXCOORD0 = _62;
    out.out_var_TEXCOORD1_centroid = float4(_115.x, _115.y, _93.z, _93.w);
    out.out_var_TEXCOORD2 = CBPerDraw.CD_CustomData1;
    out.out_var_TEXCOORD3 = float4(_91.x, _91.y, _91.z, float4(0.0).w);
    return out;
}

