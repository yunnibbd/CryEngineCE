#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 UberPostParams2;
    float AnimGenParams;
    float4 UberPostParams3;
    float4 UberPostParams1;
    float4 UberPostParams5;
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

struct UberGamePostProcessPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct UberGamePostProcessPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment UberGamePostProcessPS_out UberGamePostProcessPS(UberGamePostProcessPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> upMaskTex [[texture(0)]], texture2d<float> upScreenTex [[texture(1)]], sampler upLinearClampSampler [[sampler(0)]])
{
    UberGamePostProcessPS_out out = {};
    float2 _51 = float2(PER_BATCH.UberPostParams1.y);
    float2 _57 = (ceil(((in.in_var_TEXCOORD0.xy * CBPerViewGlobal.CV_ScreenSize.xy) / _51) + float2(0.5)) - float2(0.5)) * (_51 / CBPerViewGlobal.CV_ScreenSize.xy);
    _57.x = _57.x + (PER_BATCH.UberPostParams3.w * cos((in.in_var_TEXCOORD0.y * PER_BATCH.UberPostParams2.z) + (PER_BATCH.UberPostParams2.w * PER_BATCH.AnimGenParams)));
    float3 _87 = float3((upScreenTex.sample(upLinearClampSampler, _57, level(0.0)) * 1.0).xyz) * PER_BATCH.UberPostParams3.xyz;
    float4 _88 = float4(_87.x, _87.y, _87.z, float4(0.0).w);
    _88.w = upMaskTex.sample(upLinearClampSampler, in.in_var_TEXCOORD0.xy, level(0.0)).x;
    out.out_var_SV_Target0 = _88;
    return out;
}

