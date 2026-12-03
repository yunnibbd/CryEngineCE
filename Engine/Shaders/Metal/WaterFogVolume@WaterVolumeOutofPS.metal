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

struct WaterVolumeOutofPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct WaterVolumeOutofPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment WaterVolumeOutofPS_out WaterVolumeOutofPS(WaterVolumeOutofPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBWaterVolume& CBWaterVolume [[buffer(1)]], texture2d<float> linearDepthTex [[texture(0)]], float4 gl_FragCoord [[position]])
{
    WaterVolumeOutofPS_out out = {};
    float3 _63 = float4(float2(int2(gl_FragCoord.xy)) * 1.0, 1.0, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
    float _66 = dot(_63, CBWaterVolume.cbWaterVolume.cFogPlane.xyz);
    float3 _74;
    if ((CBWaterVolume.cbWaterVolume.cPerpDist.x + _66) > 0.0)
    {
        _74 = _63 * ((-CBWaterVolume.cbWaterVolume.cPerpDist.x) / _66);
    }
    else
    {
        _74 = _63;
    }
    float2 _78 = in.in_var_TEXCOORD0 * CBPerViewGlobal.CV_ScreenSize.xy;
    float3 _94 = -CBPerViewGlobal.CV_CameraFrontVector.xyz;
    out.out_var_SV_Target0 = float4(CBWaterVolume.cbWaterVolume.cFogColorDensity.xyz * 1.0, exp2((-CBWaterVolume.cbWaterVolume.cFogColorDensity.w) * (precise::min(dot(_74, _94), linearDepthTex.read(uint2(int3(int(_78.x), int(_78.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y) / precise::max(dot(fast::normalize(_74), _94), 0.001000000047497451305389404296875))));
    return out;
}

