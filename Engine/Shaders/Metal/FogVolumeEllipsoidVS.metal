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

struct anon_cbFogVolume
{
    float4x4 objMatrix;
    float3x4 invObjSpaceMatrix;
    float4 globalDensity;
    float4 densityOffset;
    float4 nearCutoff;
    float4 outsideSoftEdgesLerp;
    float4 fogColor;
    float4 heightFallOffBasePoint;
    float4 heightFallOffDirScaled;
};

struct type_CBFogVolume
{
    anon_cbFogVolume cbFogVolume;
};

struct FogVolumeEllipsoidVS_out
{
    float3 out_var_TEXCOORD0 [[user(locn0)]];
    float3 out_var_TEXCOORD1 [[user(locn1)]];
    float3 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct FogVolumeEllipsoidVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex FogVolumeEllipsoidVS_out FogVolumeEllipsoidVS(FogVolumeEllipsoidVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBFogVolume& CBFogVolume [[buffer(1)]])
{
    FogVolumeEllipsoidVS_out out = {};
    float3 _49 = in.in_var_POSITION * float3x4(CBFogVolume.cbFogVolume.objMatrix[0], CBFogVolume.cbFogVolume.objMatrix[1], CBFogVolume.cbFogVolume.objMatrix[2]);
    float4 _56 = float4(_49, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
    _56.z = (_56.z * CBFogVolume.cbFogVolume.nearCutoff.y) + ((CBFogVolume.cbFogVolume.nearCutoff.x * _56.w) * (1.0 - CBFogVolume.cbFogVolume.nearCutoff.y));
    float3 _76 = _49 - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    out.gl_Position = _56;
    out.out_var_TEXCOORD0 = _76;
    out.out_var_TEXCOORD1 = _76 * float3x3(CBFogVolume.cbFogVolume.invObjSpaceMatrix[0].xyz, CBFogVolume.cbFogVolume.invObjSpaceMatrix[1].xyz, CBFogVolume.cbFogVolume.invObjSpaceMatrix[2].xyz);
    out.out_var_TEXCOORD2 = (float4(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w, 1.0) * CBFogVolume.cbFogVolume.invObjSpaceMatrix) * 2.0;
    return out;
}

