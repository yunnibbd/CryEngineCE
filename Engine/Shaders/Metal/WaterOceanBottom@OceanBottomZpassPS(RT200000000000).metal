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

struct OceanBottomZpassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct OceanBottomZpassPS_in
{
    float4 in_var_POSITION [[user(locn0)]];
};

fragment OceanBottomZpassPS_out OceanBottomZpassPS(OceanBottomZpassPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]])
{
    OceanBottomZpassPS_out out = {};
    int2 _37 = int2(in.in_var_POSITION.xy);
    float3 _47 = float3(0.0, 0.0, 1.0) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _54 = (_47.xy * rsqrt((8.0 * _47.z) + 8.0)) + float2(0.5);
    bool _59 = (_37.x & 1) == (_37.y & 1);
    float4 _62 = float4(0.0, 0.4980392158031463623046875, 0.0, 0.0);
    _62.z = _59 ? 0.0 : _54.x;
    _62.w = _59 ? 0.0 : _54.y;
    out.out_var_SV_Target0 = _62;
    return out;
}

