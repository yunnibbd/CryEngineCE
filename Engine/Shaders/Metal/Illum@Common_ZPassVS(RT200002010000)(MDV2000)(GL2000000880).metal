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

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_COLOR0 [[user(locn4)]];
    float3 out_var_TEXCOORD4 [[user(locn5)]];
    float4 gl_Position [[position]];
};

struct Common_ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]])
{
    Common_ZPassVS_out out = {};
    float4 _63 = in.in_var_TANGENT;
    float4 _64 = in.in_var_BITANGENT;
    float4 _68 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _71 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4 _75 = _63;
    _75.x = _63.x + 9.9999999747524270787835121154785e-07;
    _64.x = _64.x - 9.9999999747524270787835121154785e-07;
    float3 _84 = fast::normalize(cross(_75.xyz, _64.xyz)) * _63.w;
    float4x4 _90 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _90[0] = CBPerDraw.CD_WorldMatrix[0];
    _90[1] = CBPerDraw.CD_WorldMatrix[1];
    _90[2] = CBPerDraw.CD_WorldMatrix[2];
    _90[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _104 = _90;
    _104[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _109 = _104;
    _109[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _115 = _68.xyz + (_84 * CBPerViewGlobal.CV_DecalZFightingRemedy.z);
    float4 _117 = float4(_115.x, _115.y, _115.z, _68.w) * _109;
    float3 _126 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3x3 _134 = float3x3(_90[0].xyz, _104[1].xyz, _109[2].xyz);
    float3 _136 = _64.xyz * _134;
    float3 _137 = _84 * _134;
    out.gl_Position = ((_117 * CBPerViewGlobal.CV_ViewProjZeroMatr) * CBPerViewGlobal.CV_DecalZFightingRemedy.x) + CBPerViewGlobal.CV_DecalZFightingRemedy.wwyw;
    out.out_var_TEXCOORD0 = float4(_71.x, _71.y, _71.x, _71.y);
    out.out_var_TEXCOORD1 = float4(_75.xyz * _134, _63.w);
    out.out_var_TEXCOORD2 = float4(_136.x, _136.y, _136.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_137.x, _137.y, _137.z, float4(0.0).w);
    out.out_var_COLOR0 = in.in_var_COLOR.zyxw;
    out.out_var_TEXCOORD4 = (_117.xyz + _126) - _126;
    return out;
}

