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

struct MultiLayeredMaterialsVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 gl_Position [[position]];
};

struct MultiLayeredMaterialsVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex MultiLayeredMaterialsVS_out MultiLayeredMaterialsVS(MultiLayeredMaterialsVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]])
{
    MultiLayeredMaterialsVS_out out = {};
    float4 _59 = in.in_var_TANGENT;
    float4 _60 = in.in_var_BITANGENT;
    float4 _64 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _70 = _59;
    _70.x = _59.x + 9.9999999747524270787835121154785e-07;
    _60.x = _60.x - 9.9999999747524270787835121154785e-07;
    float4x4 _82 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _82[0] = CBPerDraw.CD_WorldMatrix[0];
    _82[1] = CBPerDraw.CD_WorldMatrix[1];
    _82[2] = CBPerDraw.CD_WorldMatrix[2];
    _82[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _96 = _82;
    _96[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _101 = _96;
    _101[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4 _103 = float4(_64.x, _64.y, _64.z, _64.w) * _101;
    float4 _105 = (_64 * _101) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float3x3 _112 = float3x3(_82[0].xyz, _96[1].xyz, _101[2].xyz);
    float3 _116 = fast::normalize(_60.xyz * _112);
    float4 _122 = float4(_103.x, _103.y, _103.z, float4(0.0).w);
    float2 _134 = (((_105.xy * float2(1.0, -1.0)) + _105.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _122.w = 1.0;
    out.gl_Position = _105;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_70.xyz * _112), _59.w);
    out.out_var_TEXCOORD2 = float4(_116.x, _116.y, _116.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _122;
    out.out_var_TEXCOORD4 = float4(_134.x, _134.y, _105.z, _105.w);
    return out;
}

