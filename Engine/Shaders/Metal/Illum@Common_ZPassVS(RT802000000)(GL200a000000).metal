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
    float3 out_var_TEXCOORD5 [[user(locn6)]];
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
    float4 _68 = in.in_var_TANGENT;
    float4 _69 = in.in_var_BITANGENT;
    float4 _73 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _80 = _68;
    _80.x = _68.x + 9.9999999747524270787835121154785e-07;
    _69.x = _69.x - 9.9999999747524270787835121154785e-07;
    float4x4 _95 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _95[0] = CBPerDraw.CD_WorldMatrix[0];
    _95[1] = CBPerDraw.CD_WorldMatrix[1];
    _95[2] = CBPerDraw.CD_WorldMatrix[2];
    _95[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _109 = _95;
    _109[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _114 = _109;
    _114[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4 _115 = float4(_73.x, _73.y, _73.z, _73.w);
    float4 _130 = (_115 * float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0))) * (float4x4(CBPerDraw.CD_PrevWorldMatrix[0u], CBPerDraw.CD_PrevWorldMatrix[1u], CBPerDraw.CD_PrevWorldMatrix[2u], float4(0.0, 0.0, 0.0, 1.0)) * CBPerViewGlobal.CV_PrevViewProjMatr);
    float2 _142 = (((_130.xy * float2(1.0, -1.0)) + _130.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3 _146 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3x3 _154 = float3x3(_95[0].xyz, _109[1].xyz, _114[2].xyz);
    float3 _156 = _69.xyz * _154;
    float3 _157 = (fast::normalize(cross(_80.xyz, _69.xyz)) * _68.w) * _154;
    out.gl_Position = (_73 * _114) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_80.xyz * _154, _68.w);
    out.out_var_TEXCOORD2 = float4(_156.x, _156.y, _156.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_157.x, _157.y, _157.z, float4(0.0).w);
    out.out_var_COLOR0 = in.in_var_COLOR.zyxw;
    out.out_var_TEXCOORD4 = ((_115 * _114).xyz + _146) - _146;
    out.out_var_TEXCOORD5 = float4(_142.x, _142.y, _130.z, _130.w).xyw;
    return out;
}

