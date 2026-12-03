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

struct WaterVolumeIntoPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct WaterVolumeIntoPS_in
{
    float3 in_var_TEXCOORD0_centroid [[user(locn0)]];
};

fragment WaterVolumeIntoPS_out WaterVolumeIntoPS(WaterVolumeIntoPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBWaterVolume& CBWaterVolume [[buffer(1)]], texture2d<float> linearDepthTex [[texture(0)]], float4 gl_FragCoord [[position]])
{
    WaterVolumeIntoPS_out out = {};
    float2 _54 = ((gl_FragCoord.xy * CBPerViewGlobal.CV_ScreenSize.zw) * 2.0) * CBPerViewGlobal.CV_ScreenSize.xy;
    float3 _70 = -CBPerViewGlobal.CV_CameraFrontVector.xyz;
    out.out_var_SV_Target0 = float4(CBWaterVolume.cbWaterVolume.cFogColorDensity.xyz * 1.0, exp2(((-CBWaterVolume.cbWaterVolume.cFogColorDensity.w) * precise::max((linearDepthTex.read(uint2(int3(int(_54.x), int(_54.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y) - dot(in.in_var_TEXCOORD0_centroid, _70), 0.0)) / precise::max(dot(fast::normalize(in.in_var_TEXCOORD0_centroid), _70), 0.001000000047497451305389404296875)));
    return out;
}

