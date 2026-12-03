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

struct anon_c_CloudShadowConstants
{
    float4 params;
    float4 animParams;
    float4 screenspaceShadowsParams;
};

struct type_CBCloudShadows
{
    anon_c_CloudShadowConstants c_CloudShadowConstants;
};

struct CustomShadowsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment CustomShadowsPS_out CustomShadowsPS(constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBCloudShadows& CBCloudShadows [[buffer(1)]], texture2d<float> svoShadowTex [[texture(0)]], texture2d<float> sceneDepthTexture [[texture(1)]], texture2d<float> cloudShadowTex [[texture(2)]], sampler ssCloudShadow [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    CustomShadowsPS_out out = {};
    int2 _47 = int2(gl_FragCoord.xy);
    float4 _53 = sceneDepthTexture.read(uint2(int3(_47, 0).xy), 0);
    float _54 = _53.x;
    float3 _62 = float4(float2(_47) * _54, _54, 1.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
    float _92 = fast::clamp(cloudShadowTex.sample(ssCloudShadow, float4(((_62.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_62.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBCloudShadows.c_CloudShadowConstants.animParams.xy) - CBCloudShadows.c_CloudShadowConstants.animParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBCloudShadows.c_CloudShadowConstants.params.w, 0.0, 1.0);
    out.out_var_SV_Target0 = float4(1.0 - (((CBCloudShadows.c_CloudShadowConstants.params.z > 0.0) ? (1.0 - _92) : _92) * svoShadowTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0).w));
    return out;
}

