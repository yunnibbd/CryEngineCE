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

struct HairVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 gl_Position [[position]];
};

struct HairVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex HairVS_out HairVS(HairVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]])
{
    HairVS_out out = {};
    float4 _62 = in.in_var_TANGENT;
    float4 _63 = in.in_var_BITANGENT;
    float4 _67 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _73 = _62;
    _73.x = _62.x + 9.9999999747524270787835121154785e-07;
    _63.x = _63.x - 9.9999999747524270787835121154785e-07;
    float4x4 _85 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _85[0] = CBPerDraw.CD_WorldMatrix[0];
    _85[1] = CBPerDraw.CD_WorldMatrix[1];
    _85[2] = CBPerDraw.CD_WorldMatrix[2];
    _85[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _99 = _85;
    _99[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _104 = _99;
    _104[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4 _106 = float4(_67.x, _67.y, _67.z, _67.w) * _104;
    float4 _108 = (_67 * _104) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float3x3 _115 = float3x3(_85[0].xyz, _99[1].xyz, _104[2].xyz);
    float3 _119 = fast::normalize(_63.xyz * _115);
    float4 _123 = float4(fast::normalize(_73.xyz * _115), _62.w);
    float4 _124 = float4(_119.x, _119.y, _119.z, float4(0.0).w);
    float4 _125 = float4(_106.x, _106.y, _106.z, float4(0.0).w);
    float2 _137 = (((_108.xy * float2(1.0, -1.0)) + _108.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _125.w = 1.0;
    _123.w = _62.w * ((dot(fast::normalize(-_125.xyz), fast::normalize(cross(_123.xyz, _119.xyz)) * _62.w) * 0.800000011920928955078125) + 0.20000000298023223876953125);
    _124.w = 2.0;
    out.gl_Position = _108;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = _123;
    out.out_var_TEXCOORD2 = _124;
    out.out_var_TEXCOORD3 = _125;
    out.out_var_TEXCOORD4 = float4(_137.x, _137.y, _108.z, _108.w);
    return out;
}

