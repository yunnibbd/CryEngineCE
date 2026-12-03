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

struct PostAA_VS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct PostAA_VS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float3 in_var_TEXCOORD1 [[attribute(2)]];
};

vertex PostAA_VS_out PostAA_VS(PostAA_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]])
{
    PostAA_VS_out out = {};
    float4 _31 = in.in_var_POSITION;
    float4 _36 = _31;
    _36.y = 1.0 - _31.y;
    float2 _47 = float2(1.0) / CBPerViewGlobal.CV_HPosScale.xy;
    out.gl_Position = float4((_36.xy * 2.0) - float2(1.0), _31.z, 1.0);
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0.x, in.in_var_TEXCOORD0.y, _47.x, _47.y);
    out.out_var_TEXCOORD1 = float4(in.in_var_TEXCOORD1.x, in.in_var_TEXCOORD1.y, in.in_var_TEXCOORD1.z, float4(0.0).w);
    return out;
}

