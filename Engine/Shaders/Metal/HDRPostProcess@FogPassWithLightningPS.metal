#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 LightningColSize;
    float4 PS_NearFarClipDist;
    float4 LightningPos;
    float4 PS_ScreenSize;
    float4 vfViewPos;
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

struct FogPassWithLightningPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct FogPassWithLightningPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment FogPassWithLightningPS_out FogPassWithLightningPS(FogPassWithLightningPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> zMap [[texture(0)]], float4 gl_FragCoord [[position]])
{
    FogPassWithLightningPS_out out = {};
    float4 _55 = zMap.read(uint2(int3(int2(in.in_var_TEXCOORD0 * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0);
    float _56 = _55.x;
    float3 _77 = (PER_BATCH.LightningPos.xyz - PER_BATCH.vfViewPos.xyz) * PER_BATCH.LightningColSize.w;
    float3 _78 = (float4(float2(int2(gl_FragCoord.xy)) * _56, _56, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis) * PER_BATCH.LightningColSize.w;
    float _82 = (-2.0) * dot(_77, _78);
    float _83 = dot(_78, _78);
    float _88 = rsqrt(((4.0 * (dot(_77, _77) + 1.0)) * _83) - (_82 * _82));
    float2 _93 = atan(float2(_82 + (2.0 * _83), _82) * _88);
    out.out_var_SV_Target0 = float4(PER_BATCH.LightningColSize.xyz * (((sqrt(_83) * 2.0) * (_93.x - _93.y)) * _88), 1.0);
    return out;
}

