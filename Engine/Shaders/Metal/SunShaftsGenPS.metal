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

struct anon_cbSunShafts
{
    float4 sunPos;
    float4 params;
};

struct type_CBSunShafts
{
    anon_cbSunShafts cbSunShafts;
};

struct SunShaftsGenPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SunShaftsGenPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SunShaftsGenPS_out SunShaftsGenPS(SunShaftsGenPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBSunShafts& CBSunShafts [[buffer(1)]], texture2d<float> SSHFTG_Target [[texture(0)]], sampler SSHFTG_LCSampler [[sampler(0)]])
{
    SunShaftsGenPS_out out = {};
    float2 _68 = (CBSunShafts.cbSunShafts.sunPos.xy * float2(CBPerViewGlobal.CV_HPosScale.xy)) - in.in_var_TEXCOORD0;
    float _93 = fast::clamp(CBSunShafts.cbSunShafts.sunPos.w, 0.0, 1.0) * fast::clamp(1.0 - fast::clamp(length((_68 / CBPerViewGlobal.CV_HPosScale.xy) * float2(1.0, (1.3329999446868896484375 * (CBPerViewGlobal.CV_ScreenSize.y * CBPerViewGlobal.CV_HPosScale.x)) / (CBPerViewGlobal.CV_ScreenSize.x * CBPerViewGlobal.CV_HPosScale.y))) * CBSunShafts.cbSunShafts.params.y, 0.0, 1.0), 0.0, 1.0);
    float2 _97 = _68 * (CBSunShafts.cbSunShafts.params.x * CBSunShafts.cbSunShafts.sunPos.w);
    float4 _161 = (((((((((SSHFTG_Target.sample(SSHFTG_LCSampler, in.in_var_TEXCOORD0) + (SSHFTG_Target.sample(SSHFTG_LCSampler, (in.in_var_TEXCOORD0 + (_97 * 1.0))) * 0.875)) + (SSHFTG_Target.sample(SSHFTG_LCSampler, (in.in_var_TEXCOORD0 + (_97 * 2.0))) * 0.75)) + (SSHFTG_Target.sample(SSHFTG_LCSampler, (in.in_var_TEXCOORD0 + (_97 * 3.0))) * 0.625)) + (SSHFTG_Target.sample(SSHFTG_LCSampler, (in.in_var_TEXCOORD0 + (_97 * 4.0))) * 0.5)) + (SSHFTG_Target.sample(SSHFTG_LCSampler, (in.in_var_TEXCOORD0 + (_97 * 5.0))) * 0.375)) + (SSHFTG_Target.sample(SSHFTG_LCSampler, (in.in_var_TEXCOORD0 + (_97 * 6.0))) * 0.25)) + (SSHFTG_Target.sample(SSHFTG_LCSampler, (in.in_var_TEXCOORD0 + (_97 * 7.0))) * 0.125)) * float4(0.125)) * 2.0) * float4(_93, _93, _93, 1.0);
    _161.w = _161.w + (1.0 - fast::clamp(fast::clamp((CBSunShafts.cbSunShafts.sunPos.w * 0.100000001490116119384765625) + 0.89999997615814208984375, 0.0, 1.0), 0.0, 1.0));
    out.out_var_SV_Target0 = _161;
    return out;
}

