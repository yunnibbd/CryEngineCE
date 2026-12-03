#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 HudTexCoordParams;
};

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

struct Downsample4x4_VS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct Downsample4x4_VS_in
{
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex Downsample4x4_VS_out Downsample4x4_VS(Downsample4x4_VS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]])
{
    Downsample4x4_VS_out out = {};
    float4 _43 = float4((float2(in.in_var_TEXCOORD0.x, 1.0 - in.in_var_TEXCOORD0.y) * 2.0) - float2(1.0), 0.0, 1.0);
    float2 _59 = ((((_43.xy * float2(1.0, -1.0)) + _43.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy)) * PER_BATCH.HudTexCoordParams.xy;
    out.gl_Position = _43;
    out.out_var_TEXCOORD0 = float4(_59.x, _59.y, float4(0.0).z, float4(0.0).w);
    out.out_var_TEXCOORD1 = float4(0.0);
    return out;
}

