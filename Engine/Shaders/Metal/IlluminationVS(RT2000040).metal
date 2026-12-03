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
    float4 _53 = in.in_var_TANGENT;
    float4 _54 = in.in_var_BITANGENT;
    float4 _58 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _64 = _53;
    _64.x = _53.x + 9.9999999747524270787835121154785e-07;
    _54.x = _54.x - 9.9999999747524270787835121154785e-07;
    float4x4 _76 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _76[0] = CBPerDraw.CD_WorldMatrix[0];
    _76[1] = CBPerDraw.CD_WorldMatrix[1];
    _76[2] = CBPerDraw.CD_WorldMatrix[2];
    float4 _82 = float4(_58.x, _58.y, _58.z, _58.w) * _76;
    float4 _84 = (_58 * _76) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    float3x3 _88 = float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    float3 _92 = fast::normalize(_54.xyz * _88);
    float4 _98 = float4(_82.x, _82.y, _82.z, float4(0.0).w);
    float2 _110 = (((_84.xy * float2(1.0, -1.0)) + _84.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _98.w = 1.0;
    out.gl_Position = _84;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_64.xyz * _88), _53.w);
    out.out_var_TEXCOORD2 = float4(_92.x, _92.y, _92.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _98;
    out.out_var_TEXCOORD4 = float4(_110.x, _110.y, _84.z, _84.w);
    return out;
}

