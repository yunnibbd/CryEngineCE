#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vfHeightDensityRampParams;
    float4 vfScatteringParams;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 vfDistributionParams;
    float4 vfSamplingParams;
    float3 vfColGradDelta;
    float4 vfRampParams;
    float4 vfColGradRadial;
    float4 PS_NearFarClipDist;
    float4 vfColGradParams;
    float4 volFogShadowBufSampleOffsets[8];
    float4 vfHeightDensityParams;
    float4 PS_ScreenSize;
    float3 vfColGradBase;
    float4 vfDistanceParams;
    float4 vfParams;
    float4 vfTimeParams;
    float4 vfScatteringSecondaryColor;
    float4 vfSunDir;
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

struct FogPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct FogPassPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment FogPassPS_out FogPassPS(FogPassPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> zMap [[texture(0)]], float4 gl_FragCoord [[position]])
{
    FogPassPS_out out = {};
    float4 _67 = zMap.read(uint2(int3(int2(in.in_var_TEXCOORD0 * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0);
    float _68 = _67.x;
    float3 _78 = float4(float2(int2(gl_FragCoord.xy)) * _68, _68, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
    float _116 = PER_BATCH.vfParams.x * _78.z;
    float _126;
    if (abs(_116) > 0.00999999977648258209228515625)
    {
        _126 = (exp(_116 + PER_BATCH.vfParams.z) - PER_BATCH.vfParams.w) / _116;
    }
    else
    {
        _126 = PER_BATCH.vfParams.w;
    }
    float _127 = length(_78);
    float _137 = fast::clamp((_127 * PER_BATCH.vfRampParams.x) + PER_BATCH.vfRampParams.y, 0.0, 1.0);
    float _147 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_126 * (_127 * PER_BATCH.vfParams.y))), 0.0, 1.0)) * (((_137 * (2.0 - _137)) * PER_BATCH.vfRampParams.z) + PER_BATCH.vfRampParams.w)), PER_BATCH.vfSunDir.w);
    float _151 = fast::clamp(((_78 + PER_BATCH.vfViewPos.xyz).z * PER_BATCH.vfColGradParams.x) + PER_BATCH.vfColGradParams.y, 0.0, 1.0);
    float3 _169 = ((PER_BATCH.vfColGradBase + (PER_BATCH.vfColGradDelta * (_151 * (2.0 - _151)))) * 1.0) + ((PER_BATCH.vfColGradRadial.xyz * (powr(fast::clamp(_127 * PER_BATCH.vfColGradRadial.w, 0.0, 1.0), PER_BATCH.vfColGradParams.w) * exp2((dot(fast::normalize(_78), PER_BATCH.vfSunDir.xyz) * (-PER_BATCH.vfColGradParams.z)) + PER_BATCH.vfColGradParams.z))) * 1.0);
    float4 _173 = float4(_169, _147);
    float _175 = fast::clamp(1.0 - _147, 0.0, 1.0);
    float3 _177 = _173.xyz * _175;
    float4 _178 = float4(_177.x, _177.y, _177.z, _173.w);
    _178.w = fast::clamp(1.0 - _175, 0.0, 1.0);
    out.out_var_SV_Target0 = _178;
    return out;
}

