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

constant float _73 = {};
constant float4 _74 = {};

struct Vegetation_CustomRenderPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1_centroid [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct Vegetation_CustomRenderPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex Vegetation_CustomRenderPassVS_out Vegetation_CustomRenderPassVS(Vegetation_CustomRenderPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Vegetation_CustomRenderPassVS_out out = {};
    float4 _81 = float4(in.in_var_POSITION.xyz, 1.0);
    float4x4 _92 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _92[0] = CBPerDraw.CD_WorldMatrix[0];
    _92[1] = CBPerDraw.CD_WorldMatrix[1];
    _92[2] = CBPerDraw.CD_WorldMatrix[2];
    float _100 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _92[0].w = _100;
    float _105 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _106 = _92;
    _106[1].w = _105;
    float4x4 _111 = _106;
    _111[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _121 = (float3(_100, _105, _73) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _73)).xy;
    float _125 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _141 = windGridTex.sample(ssMaterialBilinearClamp, float4((_121 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _142 = _141.xy;
    float _143 = _141.x;
    float _145 = _141.y;
    float2 _158 = ((sin(((float2(_125, _125 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_121 * 0.125)) * 3.141592502593994140625) * float2((_143 * 0.008000000379979610443115234375) + (_145 * 0.00200000009499490261077880859375), (_145 * 0.008000000379979610443115234375) - (_143 * 0.00200000009499490261077880859375))) * 50.0) + _142;
    float4 _159 = float4(_158.x, _158.y, _74.z, _74.w);
    _159.z = length(_142) * 2.0;
    float3 _164 = _159.xyz * CBPerDraw.CD_CustomData.y;
    float _188 = in.in_var_POSITION.z * _164.z;
    float2 _194 = _81.xy + (float2(((float3x3(_92[0].xyz, _106[1].xyz, _111[2].xyz) * float3(_164.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_188 * _188));
    float3 _197 = fast::normalize(float3(_194.x, _194.y, _81.z)) * length(_81.xyz);
    float4 _199 = float4(_197.x, _197.y, _197.z, _81.w) * _111;
    float4 _200 = _199 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float2 _212 = (((_200.xy * float2(1.0, -1.0)) + _200.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    out.gl_Position = _200;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1_centroid = float4(_212.x, _212.y, _200.z, _200.w);
    out.out_var_TEXCOORD2 = CBPerDraw.CD_CustomData1;
    out.out_var_TEXCOORD3 = float4(_199.x, _199.y, _199.z, float4(0.0).w);
    return out;
}

