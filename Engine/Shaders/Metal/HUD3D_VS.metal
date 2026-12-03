#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4x4 mViewProj;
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

struct HUD3D_VS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct HUD3D_VS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex HUD3D_VS_out HUD3D_VS(HUD3D_VS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]])
{
    HUD3D_VS_out out = {};
    float2 _41 = in.in_var_TEXCOORD0.xy * PER_BATCH.HudTexCoordParams.xy;
    float2 _44 = _41.xy * PER_BATCH.HudTexCoordParams.zw;
    float4 _52 = float4(in.in_var_POSITION.xyz, 1.0) * PER_BATCH.mViewProj;
    float2 _64 = (((_52.xy * float2(1.0, -1.0)) + _52.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    out.gl_Position = _52;
    out.out_var_TEXCOORD0 = float4(_41.x, _41.y, _44.x, _44.y);
    out.out_var_TEXCOORD1 = float4(_64.x, _64.y, _52.z, _52.w);
    return out;
}

