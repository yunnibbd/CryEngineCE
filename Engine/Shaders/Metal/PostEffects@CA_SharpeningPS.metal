#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psParams[16];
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

struct CA_SharpeningPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct CA_SharpeningPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment CA_SharpeningPS_out CA_SharpeningPS(CA_SharpeningPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> shScreenTex [[texture(0)]], texture2d<float> shScreenScaledTex [[texture(1)]], sampler shLinearClampSampler [[sampler(0)]], sampler shPointClampSampler [[sampler(1)]])
{
    CA_SharpeningPS_out out = {};
    float4 _50 = shScreenTex.sample(shPointClampSampler, in.in_var_TEXCOORD0.xy, level(0.0));
    float2 _53 = in.in_var_TEXCOORD0.xy - float2(0.5);
    float2 _60 = CBPerViewGlobal.CV_ScreenSize.zw * (2.0 * PER_BATCH.psParams[0].x);
    _50.x = shScreenTex.sample(shPointClampSampler, ((_53 * (float2(1.0) + _60)) + float2(0.5)), level(0.0)).x;
    _50.z = shScreenTex.sample(shPointClampSampler, ((_53 * (float2(1.0) - _60)) + float2(0.5)), level(0.0)).z;
    float4 _81 = shScreenScaledTex.sample(shLinearClampSampler, in.in_var_TEXCOORD0.xy, level(0.0));
    out.out_var_SV_Target0 = sqrt(mix(_81 * _81, _50 * _50, float4(PER_BATCH.psParams[0].w)));
    return out;
}

