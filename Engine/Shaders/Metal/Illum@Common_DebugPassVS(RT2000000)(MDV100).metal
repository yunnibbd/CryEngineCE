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

constant float _66 = {};
constant float4 _67 = {};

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
};

vertex Common_DebugPassVS_out Common_DebugPassVS(Common_DebugPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_DebugPassVS_out out = {};
    float4 _74 = float4(in.in_var_POSITION.xyz, 1.0);
    float4x4 _83 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _83[0] = CBPerDraw.CD_WorldMatrix[0];
    _83[1] = CBPerDraw.CD_WorldMatrix[1];
    _83[2] = CBPerDraw.CD_WorldMatrix[2];
    float _91 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _83[0].w = _91;
    float _96 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _97 = _83;
    _97[1].w = _96;
    float4x4 _102 = _97;
    _102[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _112 = (float3(_91, _96, _66) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _66)).xy;
    float _116 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _132 = windGridTex.sample(ssMaterialBilinearClamp, float4((_112 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _133 = _132.xy;
    float _134 = _132.x;
    float _136 = _132.y;
    float2 _149 = ((sin(((float2(_116, _116 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_112 * 0.125)) * 3.141592502593994140625) * float2((_134 * 0.008000000379979610443115234375) + (_136 * 0.00200000009499490261077880859375), (_136 * 0.008000000379979610443115234375) - (_134 * 0.00200000009499490261077880859375))) * 50.0) + _133;
    float4 _150 = float4(_149.x, _149.y, _67.z, _67.w);
    _150.z = length(_133) * 2.0;
    float3 _155 = _150.xyz * CBPerDraw.CD_CustomData.y;
    float _179 = in.in_var_POSITION.z * _155.z;
    float2 _185 = _74.xy + (float2(((float3x3(_83[0].xyz, _97[1].xyz, _102[2].xyz) * float3(_155.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_179 * _179));
    float3 _188 = fast::normalize(float3(_185.x, _185.y, _74.z)) * length(_74.xyz);
    float4 _190 = float4(_188.x, _188.y, _188.z, _74.w) * _102;
    out.gl_Position = _190 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_190.x, _190.y, _190.z, float4(0.0).w);
    return out;
}

