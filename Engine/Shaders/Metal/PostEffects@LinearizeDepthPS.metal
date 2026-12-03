#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 NearProjection;
    float4 PS_ScreenSize;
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

struct LinearizeDepthPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct LinearizeDepthPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment LinearizeDepthPS_out LinearizeDepthPS(LinearizeDepthPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> LinearizeDepth_DepthTex [[texture(0)]])
{
    LinearizeDepthPS_out out = {};
    float2 _44 = (in.in_var_TEXCOORD0 / CBPerViewGlobal.CV_HPosScale.xy) * PER_BATCH.PS_ScreenSize.xy;
    float4 _52 = LinearizeDepth_DepthTex.read(uint2(int3(int(_44.x), int(_44.y), 0).xy), 0);
    float _53 = _52.x;
    float _63 = CBPerViewGlobal.CV_ProjRatio.y / (_53 - CBPerViewGlobal.CV_ProjRatio.x);
    float _73;
    if (_63 < (CBPerViewGlobal.CV_ProjRatio.y / (PER_BATCH.NearProjection.z - CBPerViewGlobal.CV_ProjRatio.x)))
    {
        _73 = PER_BATCH.NearProjection.y / (_53 - PER_BATCH.NearProjection.x);
    }
    else
    {
        _73 = _63;
    }
    float4 _76 = float4(0.0);
    _76.x = (_53 == 1.0) ? 1.0 : _73;
    out.out_var_SV_Target0 = _76;
    return out;
}

