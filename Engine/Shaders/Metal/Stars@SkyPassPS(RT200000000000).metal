#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float3 SkyDome_NightMoonTexGenUp;
    float4 vfHeightDensityRampParams;
    float4 vfScatteringParams;
    float4 vfGlobalEnvProbeParams0;
    float3 SkyDome_NightMoonTexGenRight;
    float4 SkyDome_NightMoonOuterCoronaColorScale;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 SkyDome_NightMoonDirSize;
    float4 vfDistributionParams;
    float4 vfSamplingParams;
    float3 vfColGradDelta;
    float2 SkyDome_NightSkyZenithColShift;
    float4 irreg_kernel_2d[8];
    float4 vfRampParams;
    float4 vfColGradRadial;
    float3 SkyDome_PartialMieInScatteringConst;
    float4 vfGlobalEnvProbeParams1;
    float4 SkyDome_NightMoonInnerCoronaColorScale;
    float3 SkyDome_NightSkyColBase;
    float3 SkyDome_PhaseFunctionConstants;
    float4 vfColGradParams;
    float3 SkyDome_PartialRayleighInScatteringConst;
    float4 vfHeightDensityParams;
    float3 vfColGradBase;
    float3 SkyDome_SunDirection;
    float4 vfDistanceParams;
    float4 vfParams;
    float3 SkyDome_NightSkyColDelta;
    float4 vfScatteringSecondaryColor;
    float3 SkyDome_NightMoonColor;
    float4 vfSunDir;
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

constant float _68 = {};

struct SkyPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment SkyPassPS_out SkyPassPS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> SkyDome_Rayleigh [[texture(0)]], texture2d<float> SkyDome_Mie [[texture(1)]], texture2d<float> SkyDome_Moon [[texture(2)]], sampler SkyDome_ScatSS [[sampler(0)]], sampler SkyDome_TexSS [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    SkyPassPS_out out = {};
    float3 _81 = fast::normalize(float4(float2(int2(gl_FragCoord.xy)) * 1.0, 1.0, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis);
    float _89 = _81.z;
    float2 _92 = float2((precise::atan2(-_81.y, -_81.x) * 0.1591596305370330810546875) + 0.5, _68);
    _92.y = (0.5 - (asin(_89) * 0.318319261074066162109375)) * 2.0;
    float _111 = -dot(PER_BATCH.SkyDome_SunDirection, _81);
    float _114 = PER_BATCH.SkyDome_PhaseFunctionConstants.y + (PER_BATCH.SkyDome_PhaseFunctionConstants.x * _111);
    float _116 = 1.0 + (_111 * _111);
    float _144 = fast::clamp((_89 * PER_BATCH.SkyDome_NightSkyZenithColShift.x) + PER_BATCH.SkyDome_NightSkyZenithColShift.y, 0.0, 1.0);
    float4 _168 = SkyDome_Moon.sample(SkyDome_TexSS, ((float2(dot(PER_BATCH.SkyDome_NightMoonTexGenRight, _81), dot(PER_BATCH.SkyDome_NightMoonTexGenUp, _81)) * PER_BATCH.SkyDome_NightMoonDirSize.w) + float2(0.5)));
    float _178 = 1.0 - dot(_81, PER_BATCH.SkyDome_NightMoonDirSize.xyz);
    float3 _200 = ((((float3(SkyDome_Mie.sample(SkyDome_ScatSS, _92).xyz) * PER_BATCH.SkyDome_PartialMieInScatteringConst) * ((_114 > 0.0) ? (_116 * powr(_114, -1.5)) : 0.0)) + ((float3(SkyDome_Rayleigh.sample(SkyDome_ScatSS, _92).xyz) * PER_BATCH.SkyDome_PartialRayleighInScatteringConst) * (0.75 * _116))) + (PER_BATCH.SkyDome_NightSkyColBase + (PER_BATCH.SkyDome_NightSkyColDelta * (_144 * (2.0 - _144))))) + ((((PER_BATCH.SkyDome_NightMoonColor * _168.xyz) * _168.w) + (PER_BATCH.SkyDome_NightMoonInnerCoronaColorScale.xyz * (1.0 / (1.0499999523162841796875 + (_178 * PER_BATCH.SkyDome_NightMoonInnerCoronaColorScale.w))))) + (PER_BATCH.SkyDome_NightMoonOuterCoronaColorScale.xyz * (1.0 / (1.0499999523162841796875 + (_178 * PER_BATCH.SkyDome_NightMoonOuterCoronaColorScale.w)))));
    out.out_var_SV_Target0 = float4(_200.x, _200.y, _200.z, float4(0.0).w);
    return out;
}

