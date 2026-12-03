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
    float4 _64 = in.in_var_TANGENT;
    float4 _65 = in.in_var_BITANGENT;
    float4 _69 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _72 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4 _76 = _64;
    _76.x = _64.x + 9.9999999747524270787835121154785e-07;
    _65.x = _65.x - 9.9999999747524270787835121154785e-07;
    float4x4 _91 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _91[0] = CBPerDraw.CD_WorldMatrix[0];
    _91[1] = CBPerDraw.CD_WorldMatrix[1];
    _91[2] = CBPerDraw.CD_WorldMatrix[2];
    _91[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _105 = _91;
    _105[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _110 = _105;
    _110[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _116 = _69.xyz + ((fast::normalize(cross(_76.xyz, _65.xyz)) * _64.w) * CBPerViewGlobal.CV_DecalZFightingRemedy.z);
    float4 _118 = float4(_116.x, _116.y, _116.z, _69.w) * _110;
    float4 _125 = ((_118 * CBPerViewGlobal.CV_ViewProjZeroMatr) * CBPerViewGlobal.CV_DecalZFightingRemedy.x) + CBPerViewGlobal.CV_DecalZFightingRemedy.wwyw;
    float3x3 _132 = float3x3(_91[0].xyz, _105[1].xyz, _110[2].xyz);
    float3 _136 = fast::normalize(_65.xyz * _132);
    float4 _142 = float4(_118.x, _118.y, _118.z, float4(0.0).w);
    float2 _154 = (((_125.xy * float2(1.0, -1.0)) + _125.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _142.w = 1.0;
    out.gl_Position = _125;
    out.out_var_TEXCOORD0 = float4(_72.x, _72.y, in.in_var_TEXCOORD0.x, in.in_var_TEXCOORD0.y);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_76.xyz * _132), _64.w);
    out.out_var_TEXCOORD2 = float4(_136.x, _136.y, _136.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _142;
    out.out_var_TEXCOORD4 = float4(_154.x, _154.y, _125.z, _125.w);
    out.out_var_COLOR0 = in.in_var_COLOR.zyxw;
    return out;
}

