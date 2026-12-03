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

struct type_CBDeferredOceanStencil
{
    float4x4 transformMatrix;
};

struct DeferredOceanCausticsStencilVS_out
{
    float4 gl_Position [[position]];
};

struct DeferredOceanCausticsStencilVS_in
{
    float3 in_var_POSITION [[attribute(0)]];
};

vertex DeferredOceanCausticsStencilVS_out DeferredOceanCausticsStencilVS(DeferredOceanCausticsStencilVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBDeferredOceanStencil& CBDeferredOceanStencil [[buffer(1)]])
{
    DeferredOceanCausticsStencilVS_out out = {};
    out.gl_Position = (float4(in.in_var_POSITION, 1.0) * CBDeferredOceanStencil.transformMatrix) * CBPerViewGlobal.CV_ViewProjMatr;
    return out;
}

