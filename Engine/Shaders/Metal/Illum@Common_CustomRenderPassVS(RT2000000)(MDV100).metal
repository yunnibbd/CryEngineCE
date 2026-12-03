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

constant float _74 = {};
constant float4 _75 = {};

struct Common_CustomRenderPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1_centroid [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct Common_CustomRenderPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex Common_CustomRenderPassVS_out Common_CustomRenderPassVS(Common_CustomRenderPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_CustomRenderPassVS_out out = {};
    float4 _82 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _85 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4x4 _93 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _93[0] = CBPerDraw.CD_WorldMatrix[0];
    _93[1] = CBPerDraw.CD_WorldMatrix[1];
    _93[2] = CBPerDraw.CD_WorldMatrix[2];
    float _101 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _93[0].w = _101;
    float _106 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _107 = _93;
    _107[1].w = _106;
    float _111 = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4x4 _112 = _107;
    _112[2].w = _111;
    float2 _122 = (float3(_101, _106, _74) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _74)).xy;
    float _126 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _142 = windGridTex.sample(ssMaterialBilinearClamp, float4((_122 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _143 = _142.xy;
    float _144 = _142.x;
    float _146 = _142.y;
    float2 _159 = ((sin(((float2(_126, _126 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_122 * 0.125)) * 3.141592502593994140625) * float2((_144 * 0.008000000379979610443115234375) + (_146 * 0.00200000009499490261077880859375), (_146 * 0.008000000379979610443115234375) - (_144 * 0.00200000009499490261077880859375))) * 50.0) + _143;
    float4 _160 = float4(_159.x, _159.y, _75.z, _75.w);
    _160.z = length(_143) * 2.0;
    float3 _165 = _160.xyz * CBPerDraw.CD_CustomData.y;
    float _189 = in.in_var_POSITION.z * _165.z;
    float2 _195 = _82.xy + (float2(((float3x3(_93[0].xyz, _107[1].xyz, _112[2].xyz) * float3(_165.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_189 * _189));
    float3 _198 = fast::normalize(float3(_195.x, _195.y, _82.z)) * length(_82.xyz);
    float4 _200 = float4(_198.x, _198.y, _198.z, _82.w) * _112;
    float4 _201 = _200 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    _85.z = _201.w;
    _85.w = fract(length(float3(_101, _106, _111) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w))) + 0.00999999977648258209228515625;
    float2 _223 = (((_201.xy * float2(1.0, -1.0)) + _201.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    out.gl_Position = _201;
    out.out_var_TEXCOORD0 = _85;
    out.out_var_TEXCOORD1_centroid = float4(_223.x, _223.y, _201.z, _201.w);
    out.out_var_TEXCOORD2 = CBPerDraw.CD_CustomData1;
    out.out_var_TEXCOORD3 = float4(_200.x, _200.y, _200.z, float4(0.0).w);
    return out;
}

