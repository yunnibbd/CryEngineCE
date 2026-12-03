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

constant float _70 = {};
constant float4 _71 = {};

struct Common_DebugPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct Common_DebugPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_DebugPassVS_out Common_DebugPassVS(Common_DebugPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_DebugPassVS_out out = {};
    float4 _75 = in.in_var_TANGENT;
    float4 _76 = in.in_var_BITANGENT;
    float4 _80 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _86 = _75;
    _86.x = _75.x + 9.9999999747524270787835121154785e-07;
    _76.x = _76.x - 9.9999999747524270787835121154785e-07;
    float4x4 _101 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _101[0] = CBPerDraw.CD_WorldMatrix[0];
    _101[1] = CBPerDraw.CD_WorldMatrix[1];
    _101[2] = CBPerDraw.CD_WorldMatrix[2];
    float _109 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _101[0].w = _109;
    float _114 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _115 = _101;
    _115[1].w = _114;
    float4x4 _120 = _115;
    _120[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _126 = _80.xyz + ((fast::normalize(cross(_86.xyz, _76.xyz)) * _75.w) * CBPerViewGlobal.CV_DecalZFightingRemedy.z);
    float2 _136 = (float3(_109, _114, _70) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _70)).xy;
    float _140 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _156 = windGridTex.sample(ssMaterialBilinearClamp, float4((_136 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _157 = _156.xy;
    float _158 = _156.x;
    float _160 = _156.y;
    float2 _173 = ((sin(((float2(_140, _140 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_136 * 0.125)) * 3.141592502593994140625) * float2((_158 * 0.008000000379979610443115234375) + (_160 * 0.00200000009499490261077880859375), (_160 * 0.008000000379979610443115234375) - (_158 * 0.00200000009499490261077880859375))) * 50.0) + _157;
    float4 _174 = float4(_173.x, _173.y, _71.z, _71.w);
    _174.z = length(_157) * 2.0;
    float3 _179 = _174.xyz * CBPerDraw.CD_CustomData.y;
    float _204 = _126.z * _179.z;
    float2 _210 = _126.xy + (float2(((float3x3(_101[0].xyz, _115[1].xyz, _120[2].xyz) * float3(_179.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_204 * _204));
    float3 _213 = fast::normalize(float3(_210.x, _210.y, _126.z)) * length(_126.xyz);
    float4 _215 = float4(_213.x, _213.y, _213.z, _80.w) * _120;
    out.gl_Position = ((_215 * CBPerViewGlobal.CV_ViewProjZeroMatr) * CBPerViewGlobal.CV_DecalZFightingRemedy.x) + CBPerViewGlobal.CV_DecalZFightingRemedy.wwyw;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_215.x, _215.y, _215.z, float4(0.0).w);
    return out;
}

