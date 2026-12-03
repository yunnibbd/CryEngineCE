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

struct ModfStructType
{
    float frac;
    float ip;
};

struct DeferredSnowPOM_Min_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DeferredSnowPOM_Min_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DeferredSnowPOM_Min_PS_out DeferredSnowPOM_Min_PS(DeferredSnowPOM_Min_PS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], texture2d<float> dspmDepthTex [[texture(0)]], texture2d<float> dspmHeightTex [[texture(1)]], sampler dspmPointClampSampler [[sampler(0)]])
{
    DeferredSnowPOM_Min_PS_out out = {};
    float2 _46 = float2(dspmHeightTex.sample(dspmPointClampSampler, in.in_var_TEXCOORD0.xy).xy);
    float2 _60 = float2(precise::min(float4(_46.x, _46.y, float4(0.0).z, float4(0.0).w), dspmHeightTex.sample(dspmPointClampSampler, (in.in_var_TEXCOORD0.xy + (CBPerViewGlobal.CV_ScreenSize.zw * float2(0.0, 4.0))))).xy);
    float2 _71 = float2(precise::min(float4(_60.x, _60.y, float4(0.0).z, float4(0.0).w), dspmHeightTex.sample(dspmPointClampSampler, (in.in_var_TEXCOORD0.xy + (CBPerViewGlobal.CV_ScreenSize.zw * float2(0.0, -4.0))))).xy);
    ModfStructType _78;
    _78.frac = modf(dspmDepthTex.sample(dspmPointClampSampler, in.in_var_TEXCOORD0.xy).x * 65536.0, _78.ip);
    float2 _82 = float2(_78.ip * 1.52587890625e-05, _78.frac);
    out.out_var_SV_Target0 = float4(_71.x, _71.y, _82.x, _82.y);
    return out;
}

