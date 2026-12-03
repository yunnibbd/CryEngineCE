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

struct ShadowMaskConstants
{
    float4x4 unitMeshTransform;
    float4 lightVolumeSphereAdjust;
    float4x4 lightShadowProj;
    float4 params;
    float4 irreg_kernel_2d[8];
    float4 vLightPos;
};

struct type_CBShadowMask
{
    ShadowMaskConstants cbShadowMaskConstants;
};

struct ShadowMaskVolumeVS_out
{
    float4 gl_Position [[position]];
};

struct ShadowMaskVolumeVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex ShadowMaskVolumeVS_out ShadowMaskVolumeVS(ShadowMaskVolumeVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBShadowMask& CBShadowMask [[buffer(1)]])
{
    ShadowMaskVolumeVS_out out = {};
    float4 _44 = CBShadowMask.cbShadowMaskConstants.unitMeshTransform * in.in_var_POSITION;
    float4 _47 = _44 / float4(_44.w);
    _47.w = 1.0;
    float4 _67;
    if (CBShadowMask.cbShadowMaskConstants.lightVolumeSphereAdjust.w > 0.0)
    {
        float3 _65 = select(CBShadowMask.cbShadowMaskConstants.lightVolumeSphereAdjust.xyz, CBShadowMask.cbShadowMaskConstants.lightVolumeSphereAdjust.xyz + (fast::normalize(_47.xyz - CBShadowMask.cbShadowMaskConstants.lightVolumeSphereAdjust.xyz) * CBShadowMask.cbShadowMaskConstants.lightVolumeSphereAdjust.w), bool3(in.in_var_TEXCOORD0.x > 0.0));
        _67 = float4(_65.x, _65.y, _65.z, _47.w);
    }
    else
    {
        _67 = _47;
    }
    out.gl_Position = _67 * CBPerViewGlobal.CV_ViewProjMatr;
    return out;
}

