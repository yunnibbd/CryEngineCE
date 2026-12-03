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

struct IlluminationVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_COLOR0 [[user(locn5)]];
    float4 gl_Position [[position]];
};

struct IlluminationVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex IlluminationVS_out IlluminationVS(IlluminationVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]])
{
    IlluminationVS_out out = {};
    float4 _62 = in.in_var_TANGENT;
    float4 _63 = in.in_var_BITANGENT;
    float4 _67 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _74 = _62;
    _74.x = _62.x + 9.9999999747524270787835121154785e-07;
    _63.x = _63.x - 9.9999999747524270787835121154785e-07;
    float4x4 _86 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _86[0] = CBPerDraw.CD_WorldMatrix[0];
    _86[1] = CBPerDraw.CD_WorldMatrix[1];
    _86[2] = CBPerDraw.CD_WorldMatrix[2];
    _86[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _100 = _86;
    _100[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _105 = _100;
    _105[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4 _107 = float4(_67.x, _67.y, _67.z, _67.w) * _105;
    float4 _109 = (_67 * _105) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float3x3 _116 = float3x3(_86[0].xyz, _100[1].xyz, _105[2].xyz);
    float3 _120 = fast::normalize(_63.xyz * _116);
    float4 _126 = float4(_107.x, _107.y, _107.z, float4(0.0).w);
    float2 _138 = (((_109.xy * float2(1.0, -1.0)) + _109.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _126.w = 1.0;
    out.gl_Position = _109;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_74.xyz * _116), _62.w);
    out.out_var_TEXCOORD2 = float4(_120.x, _120.y, _120.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _126;
    out.out_var_TEXCOORD4 = float4(_138.x, _138.y, _109.z, _109.w);
    out.out_var_COLOR0 = in.in_var_COLOR.zyxw;
    return out;
}

