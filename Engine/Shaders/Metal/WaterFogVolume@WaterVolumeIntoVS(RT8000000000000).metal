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

struct anon_cbWaterVolume
{
    float4x4 WorldMatrix;
    float4 OceanParams0;
    float4 OceanParams1;
    float4 vBBoxMin;
    float4 vBBoxMax;
    float4 cFogColorDensity;
    float4 cViewerColorToWaterPlane;
    float4 cFogPlane;
    float4 cPerpDist;
    float4 cFogColorShallowWaterLevel;
    float4 cUnderWaterInScatterConst;
    float4 volFogShadowRange;
    float4 vCausticParams;
};

struct type_CBWaterVolume
{
    anon_cbWaterVolume cbWaterVolume;
};

struct WaterVolumeIntoVS_out
{
    float3 out_var_TEXCOORD0_centroid [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct WaterVolumeIntoVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex WaterVolumeIntoVS_out WaterVolumeIntoVS(WaterVolumeIntoVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBWaterVolume& CBWaterVolume [[buffer(1)]])
{
    WaterVolumeIntoVS_out out = {};
    float4 _45 = in.in_var_POSITION * CBPerViewGlobal.CV_ViewProjMatr;
    _45.z = (CBWaterVolume.cbWaterVolume.cViewerColorToWaterPlane.x > 0.0) ? _45.z : _45.w;
    out.gl_Position = _45;
    out.out_var_TEXCOORD0_centroid = (in.in_var_POSITION * float3x4(CBWaterVolume.cbWaterVolume.WorldMatrix[0], CBWaterVolume.cbWaterVolume.WorldMatrix[1], CBWaterVolume.cbWaterVolume.WorldMatrix[2])) - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    return out;
}

