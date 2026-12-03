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

constant float4 _49 = {};

struct KillCameraFilterPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct KillCameraFilterPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment KillCameraFilterPS_out KillCameraFilterPS(KillCameraFilterPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> kcNoiseTex [[texture(0)]], texture2d<float> kcScreenTex [[texture(1)]], sampler kcPointWrapSampler [[sampler(0)]], sampler kcPointClampSampler [[sampler(1)]])
{
    KillCameraFilterPS_out out = {};
    float2 _67 = (float2(0.5) - in.in_var_TEXCOORD0.xy) * PER_BATCH.psParams[0].zw;
    float _69 = fast::clamp(dot(_67, _67), 0.0, 1.0);
    float3 _94 = float3(1.0) - PER_BATCH.psParams[2].xyz;
    float2 _95 = in.in_var_TEXCOORD0.xy - float2(0.5);
    float _125 = dot((fract(float2((kcNoiseTex.sample(kcPointWrapSampler, ((in.in_var_TEXCOORD0.xy * (CBPerViewGlobal.CV_ScreenSize.xy * float2(0.015625))) + PER_BATCH.psParams[0].xy), level(0.0)) + float4(dot(in.in_var_TEXCOORD0.xy, float2(1.0)) * 65535.0)).xy)) * 2.0) - float2(1.0), float2(0.5)) * PER_BATCH.psParams[1].w;
    float3 _133 = ((float3(kcScreenTex.sample(kcPointClampSampler, ((_95 * _94.x) + float2(0.5)), level(0.0)).x, kcScreenTex.sample(kcPointClampSampler, ((_95 * _94.y) + float2(0.5)), level(0.0)).y, kcScreenTex.sample(kcPointClampSampler, ((_95 * _94.z) + float2(0.5)), level(0.0)).z) * PER_BATCH.psParams[2].w) * PER_BATCH.psParams[1].xyz) + float3(_125);
    float4 _134 = float4(_133.x, _133.y, _133.z, _49.w);
    _134.w = _69;
    float _139 = (_125 * precise::max(_69 * PER_BATCH.psParams[3].z, PER_BATCH.psParams[3].w)) + PER_BATCH.psParams[3].y;
    out.out_var_SV_Target0 = mix(_134, float4(_139, _139, _139, 1.0), float4(PER_BATCH.psParams[3].x));
    return out;
}

