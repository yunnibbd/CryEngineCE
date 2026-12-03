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

struct anon_cbPerPassWater
{
    float4x4 viewProjPrev;
    float4x4 reprojectToPrev;
    float4x4 causticViewProjMatr;
    float4 waterRippleLookup;
    float4 ssrParams;
};

struct anon_cbFog
{
    float4 vfParams;
    float4 vfRampParams;
    float4 vfSunDir;
    packed_float3 vfColGradBase;
    float padding0;
    packed_float3 vfColGradDelta;
    float padding1;
    float4 vfColGradParams;
    float4 vfColGradRadial;
};

struct anon_cbVolFogShadow
{
    float4 volFogShadowDarkening;
    float4 volFogShadowDarkeningSunAmb;
};

struct anon_cbVoxVolFog
{
    float4 vfSamplingParams;
    float4 vfDistributionParams;
    float4 vfScatteringParams;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 vfScatteringSecondaryColor;
    float4 vfHeightDensityParams;
    float4 vfHeightDensityRampParams;
    float4 vfDistanceParams;
    float4 vfGlobalEnvProbeParams0;
    float4 vfGlobalEnvProbeParams1;
};

struct anon_cbShadowSampling
{
    float4x4 TexGen0;
    float4x4 TexGen1;
    float4x4 TexGen2;
    float4x4 TexGen3;
    float4 vInvShadowMapSize;
    float4 fDepthTestBias;
    float4 fOneDivFarDist;
    float4 fKernelRadius;
    float4 CloudShadowParams;
    float4 CloudShadowAnimParams;
    float4 irreg_kernel_2d[8];
};

struct type_CBPerPassWater
{
    anon_cbPerPassWater cbPerPassWater;
    anon_cbFog cbFog;
    anon_cbVolFogShadow cbVolFogShadow;
    anon_cbVoxVolFog cbVoxVolFog;
    anon_cbShadowSampling cbShadowSampling;
};

struct anon_cbWaterVolume
{
    float4x4 WorldMatrix;
    float4 OceanParams0;
    float4 OceanParams1;
    float4 vBBoxMin;
    float4 vBBoxMax;
    float4 cFogColorDensity;
    float4 cViewerColorToWaterPlane;
    float4 cFogPlane;
    float4 cPerpDist;
    float4 cFogColorShallowWaterLevel;
    float4 cUnderWaterInScatterConst;
    float4 volFogShadowRange;
    float4 vCausticParams;
};

struct type_CBWaterVolume
{
    anon_cbWaterVolume cbWaterVolume;
};

constant float _70 = {};

struct WaterVolumeIntoPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct WaterVolumeIntoPS_in
{
    float3 in_var_TEXCOORD0_centroid [[user(locn0)]];
};

fragment WaterVolumeIntoPS_out WaterVolumeIntoPS(WaterVolumeIntoPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassWater& CBPerPassWater [[buffer(1)]], constant type_CBWaterVolume& CBWaterVolume [[buffer(2)]], texture2d<float> linearDepthTex [[texture(0)]], texture2d<float> volFogShadowTex [[texture(1)]], sampler ssMaterialTrilinear [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    WaterVolumeIntoPS_out out = {};
    float2 _81 = (gl_FragCoord.xy * CBPerViewGlobal.CV_ScreenSize.zw) * 2.0;
    float2 _83 = _81 * CBPerViewGlobal.CV_ScreenSize.xy;
    float3 _99 = -CBPerViewGlobal.CV_CameraFrontVector.xyz;
    float3 _106 = fast::normalize(in.in_var_TEXCOORD0_centroid);
    float4 _155 = volFogShadowTex.sample(ssMaterialTrilinear, _81);
    float _156 = _155.y;
    float2 _161 = fast::clamp((CBPerPassWater.cbVolFogShadow.volFogShadowDarkeningSunAmb.xz * _156) + CBPerPassWater.cbVolFogShadow.volFogShadowDarkeningSunAmb.yw, float2(0.0), float2(1.0));
    float _165 = CBPerPassWater.cbFog.vfParams.x * in.in_var_TEXCOORD0_centroid.z;
    float _175;
    if (abs(_165) > 0.00999999977648258209228515625)
    {
        _175 = (exp(_165 + CBPerPassWater.cbFog.vfParams.z) - CBPerPassWater.cbFog.vfParams.w) / _165;
    }
    else
    {
        _175 = CBPerPassWater.cbFog.vfParams.w;
    }
    float _176 = length(in.in_var_TEXCOORD0_centroid);
    float _186 = fast::clamp((_176 * CBPerPassWater.cbFog.vfRampParams.x) + CBPerPassWater.cbFog.vfRampParams.y, 0.0, 1.0);
    float _196 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_175 * (_176 * CBPerPassWater.cbFog.vfParams.y))), 0.0, 1.0)) * (((_186 * (2.0 - _186)) * CBPerPassWater.cbFog.vfRampParams.z) + CBPerPassWater.cbFog.vfRampParams.w)), CBPerPassWater.cbFog.vfSunDir.w);
    float _200 = fast::clamp(((in.in_var_TEXCOORD0_centroid + float3(_70, _70, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassWater.cbFog.vfColGradParams.x) + CBPerPassWater.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _217 = ((float3(CBPerPassWater.cbFog.vfColGradBase) + (float3(CBPerPassWater.cbFog.vfColGradDelta) * (_200 * (2.0 - _200)))) * _161.y) + ((CBPerPassWater.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_176 * CBPerPassWater.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassWater.cbFog.vfColGradParams.w) * exp2((dot(_106, CBPerPassWater.cbFog.vfSunDir.xyz) * (-CBPerPassWater.cbFog.vfColGradParams.z)) + CBPerPassWater.cbFog.vfColGradParams.z))) * _161.x);
    float3 _222 = float4(_217, _196).xyz;
    out.out_var_SV_Target0 = float4(mix(mix(_222 * CBPerPassWater.cbVolFogShadow.volFogShadowDarkening.x, _222, float3(_156)).xyz, CBWaterVolume.cbWaterVolume.cFogColorDensity.xyz, float3(fast::clamp(_196, 0.0, 1.0))) * 1.0, exp2(((-CBWaterVolume.cbWaterVolume.cFogColorDensity.w) * precise::max((linearDepthTex.read(uint2(int3(int(_83.x), int(_83.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y) - dot(in.in_var_TEXCOORD0_centroid, _99), 0.0)) / precise::max(dot(_106, _99), 0.001000000047497451305389404296875)));
    return out;
}

