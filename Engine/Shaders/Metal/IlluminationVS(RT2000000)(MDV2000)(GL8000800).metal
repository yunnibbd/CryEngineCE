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
    float4 gl_Position [[position]];
};

struct IlluminationVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex IlluminationVS_out IlluminationVS(IlluminationVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]])
{
    IlluminationVS_out out = {};
    float4 _61 = in.in_var_TANGENT;
    float4 _62 = in.in_var_BITANGENT;
    float4 _66 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _69 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4 _72 = _61;
    _72.x = _61.x + 9.9999999747524270787835121154785e-07;
    _62.x = _62.x - 9.9999999747524270787835121154785e-07;
    float4x4 _87 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _87[0] = CBPerDraw.CD_WorldMatrix[0];
    _87[1] = CBPerDraw.CD_WorldMatrix[1];
    _87[2] = CBPerDraw.CD_WorldMatrix[2];
    _87[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _101 = _87;
    _101[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _106 = _101;
    _106[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _112 = _66.xyz + ((fast::normalize(cross(_72.xyz, _62.xyz)) * _61.w) * CBPerViewGlobal.CV_DecalZFightingRemedy.z);
    float4 _114 = float4(_112.x, _112.y, _112.z, _66.w) * _106;
    float4 _121 = ((_114 * CBPerViewGlobal.CV_ViewProjZeroMatr) * CBPerViewGlobal.CV_DecalZFightingRemedy.x) + CBPerViewGlobal.CV_DecalZFightingRemedy.wwyw;
    float3x3 _128 = float3x3(_87[0].xyz, _101[1].xyz, _106[2].xyz);
    float3 _132 = fast::normalize(_62.xyz * _128);
    float4 _138 = float4(_114.x, _114.y, _114.z, float4(0.0).w);
    float2 _150 = (((_121.xy * float2(1.0, -1.0)) + _121.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _138.w = 1.0;
    out.gl_Position = _121;
    out.out_var_TEXCOORD0 = float4(_69.x, _69.y, in.in_var_TEXCOORD0.x, in.in_var_TEXCOORD0.y);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_72.xyz * _128), _61.w);
    out.out_var_TEXCOORD2 = float4(_132.x, _132.y, _132.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _138;
    out.out_var_TEXCOORD4 = float4(_150.x, _150.y, _121.z, _121.w);
    return out;
}

