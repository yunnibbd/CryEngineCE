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

struct SnowHalfResCompositePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
};

struct SnowHalfResCompositePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SnowHalfResCompositePS_out SnowHalfResCompositePS(SnowHalfResCompositePS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], texture2d<float> shVelocityScaledTex [[texture(0)]], texture2d<float> shTargetScaledTex [[texture(1)]], sampler shPointClampSampler [[sampler(0)]], sampler shTrilinearClampSampler [[sampler(1)]])
{
    SnowHalfResCompositePS_out out = {};
    float2 _43 = CBPerViewGlobal.CV_ScreenSize.zw * 2.0;
    float2 _46 = fract(in.in_var_TEXCOORD0.xy / _43);
    float4 _55 = float4(in.in_var_TEXCOORD0.xy + (_43 * float2(1.0, 0.0)), in.in_var_TEXCOORD0.xy + (_43 * float2(0.0, 1.0)));
    float2 _62 = _55.xy;
    float4 _66 = float4(_46.x);
    float2 _70 = _55.zw;
    float2 _75 = _55.xw;
    out.out_var_SV_Target0 = fast::clamp(mix(mix(shTargetScaledTex.sample(shTrilinearClampSampler, in.in_var_TEXCOORD0.xy, level(0.0)), shTargetScaledTex.sample(shTrilinearClampSampler, _62, level(0.0)), _66), mix(shTargetScaledTex.sample(shTrilinearClampSampler, _70, level(0.0)), shTargetScaledTex.sample(shTrilinearClampSampler, _75, level(0.0)), _66), float4(_46.y)) * 10.0, float4(0.0), float4(1.0));
    out.out_var_SV_Target1 = precise::max(shVelocityScaledTex.sample(shPointClampSampler, in.in_var_TEXCOORD0.xy), precise::max(shVelocityScaledTex.sample(shPointClampSampler, _62), precise::max(shVelocityScaledTex.sample(shPointClampSampler, _70), shVelocityScaledTex.sample(shPointClampSampler, _75))));
    return out;
}

