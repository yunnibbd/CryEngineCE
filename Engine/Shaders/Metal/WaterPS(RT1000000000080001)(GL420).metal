#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float4 _0SoftIntersectionFactor_1_2Tilling_3DetailTilling;
    float4 _0RainTilling_1FresnelGloss_2ReflectionScale_3SubSurfaceScatteringScale;
    float4 _0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale;
    float4 _0GradientScale_1HeightScale_2FoamSoftIntersectionFactor_3FoamAmount;
    float3 _0FoamCrestAmount_1FoamTilling_2RipplesNormalsScale_3;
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

struct anon_cbWater
{
    float4x4 mReflProj;
    float4 OceanParams0;
    float4 OceanParams1;
    float4 cOceanFogColorDensity;
};

struct type_CBWater
{
    anon_cbWater cbWater;
};

struct WaterPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct WaterPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
    float4 in_var_TEXCOORD6 [[user(locn6)]];
    float4 in_var_TEXCOORD7 [[user(locn7)]];
    float4 in_var_TEXCOORD8 [[user(locn8)]];
};

fragment WaterPS_out WaterPS(WaterPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassWater& CBPerPassWater [[buffer(2)]], constant type_CBWater& CBWater [[buffer(3)]], texture2d<float> FoamTex [[texture(0)]], texture2d<float> WaterDynRipplesTex [[texture(1)]], texture2d<float> linearDepthTex [[texture(2)]], texture2d<float> oceanReflectionTex [[texture(3)]], texture2d<float> WaterNormalTex [[texture(4)]], texture2d<float> waterGlossTex [[texture(5)]], texture2d<float> refractionTex [[texture(6)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler aniso16xWrapSState [[sampler(1)]], sampler ssMaterialTrilinearClamp [[sampler(2)]])
{
    WaterPS_out out = {};
    float3 _131 = fast::normalize(in.in_var_TEXCOORD0.xyz);
    float4 _133 = in.in_var_TEXCOORD2.xyxy * float4(0.25, 0.25, 1.0, 1.0);
    float _136 = 0.5 * PER_MATERIAL._0GradientScale_1HeightScale_2FoamSoftIntersectionFactor_3FoamAmount.x;
    float _139 = 0.5 * PER_MATERIAL._0GradientScale_1HeightScale_2FoamSoftIntersectionFactor_3FoamAmount.y;
    float4 _144 = WaterNormalTex.sample(aniso16xWrapSState, _133.xy);
    float2 _149 = _131.xy;
    float2 _152 = (_149 * (_139 * _144.w)) + (_144.xy * _136).xy;
    float4 _158 = WaterNormalTex.sample(aniso16xWrapSState, (_133.zw + _152));
    float2 _166 = _152 + ((_149 * (_139 * _158.w)) + (_158.xy * _136).xy);
    float4 _173 = WaterDynRipplesTex.sample(ssMaterialTrilinearClamp, (in.in_var_TEXCOORD7.xy + (_166 * float2(0.039999999105930328369140625))));
    float2 _175 = _173.xy * _136;
    float4 _176 = float4(_175.x, _175.y, _173.z, _173.w);
    _176.z = _139 * _173.z;
    float4 _182 = _176 * in.in_var_TEXCOORD7.w;
    float2 _188 = _166 + (((_149 * 4.0) * _182.z) + _182.xy);
    float2 _198 = WaterNormalTex.sample(aniso16xWrapSState, (in.in_var_TEXCOORD2.wz + _188)).xy * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.z;
    float4 _201 = _133 + _188.xyxy;
    float3 _215 = float3(_198.x, _198.y, float3(0.0).z) + (WaterNormalTex.sample(aniso16xWrapSState, _201.xy).xyz + WaterNormalTex.sample(aniso16xWrapSState, _201.zw).xyz);
    float2 _228 = (_215.xy * (PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.w * 0.5)).xy + (WaterDynRipplesTex.sample(ssMaterialTrilinearClamp, in.in_var_TEXCOORD7.xy).xy * in.in_var_TEXCOORD7.w);
    float3 _232 = fast::normalize(float3(_228.x, _228.y, _215.z) + in.in_var_TEXCOORD8.xyz);
    float2 _241 = in.in_var_TEXCOORD3.xy / float2(in.in_var_TEXCOORD3.w);
    float2 _245 = _241 * CBPerViewGlobal.CV_ScreenSize.xy;
    float _257 = linearDepthTex.read(uint2(int3(int(_245.x), int(_245.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y;
    float _260 = _257 - in.in_var_TEXCOORD3.w;
    float _262 = fast::clamp(PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.x * _260, 0.0, 1.0);
    float2 _268 = _232.xy;
    float2 _287 = ((_268 * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.y) * _262) * in.in_var_TEXCOORD3.z;
    float2 _293 = fast::clamp(_241 + _287, float2(0.0), CBPerViewGlobal.CV_HPosScale.xy) * CBPerViewGlobal.CV_ScreenSize.xy;
    float _337 = fast::clamp(dot(_232, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _341 = fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, reflect(-_131, _232)), 0.0, 1.0);
    float3 _357 = float3(oceanReflectionTex.sample(ssMaterialTrilinearClamp, ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) + (_268 * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.x))).xyz) + float3((in.in_var_TEXCOORD6 * (_337 * dot(in.in_var_TEXCOORD5.zw, float2(powr(_341, in.in_var_TEXCOORD5.x), powr(_341, in.in_var_TEXCOORD5.y))))).xyz);
    float4 _363 = waterGlossTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD2.xy * 0.0500000007450580596923828125));
    float _379 = fast::clamp(in.in_var_TEXCOORD3.w - 0.3300000131130218505859375, 0.0, 1.0);
    float _381 = dot(_357, float3(0.333000004291534423828125));
    float4 _398 = FoamTex.sample(ssMaterialTrilinear, ((in.in_var_TEXCOORD2.xy * PER_MATERIAL._0FoamCrestAmount_1FoamTilling_2RipplesNormalsScale_3.y) + (_268 * 0.100000001490116119384765625)));
    float _399 = _398.x;
    float _404 = fast::clamp(precise::max(0.3499999940395355224609375, PER_MATERIAL._0GradientScale_1HeightScale_2FoamSoftIntersectionFactor_3FoamAmount.z) * _260, 0.0, 1.0);
    float3 _433 = mix(mix(CBWater.cbWater.cOceanFogColorDensity.xyz, refractionTex.sample(ssMaterialTrilinearClamp, fast::clamp(_241 + (_287 * float3(in.in_var_TEXCOORD3.www < float3(linearDepthTex.read(uint2(int3(int(_293.x), int(_293.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y)).x), float2(0.0), CBPerViewGlobal.CV_HPosScale.xy)).xyz, float3(fast::clamp(exp2(((-CBWater.cbWater.cOceanFogColorDensity.w) * precise::max(_257 - dot(in.in_var_TEXCOORD0.xyz, CBPerViewGlobal.CV_CameraFrontVector.xyz), 0.0)) / dot(_131, CBPerViewGlobal.CV_CameraFrontVector.xyz)), 0.0, 1.0))), _357, float3(mix(float3(0.0199999995529651641845703125), float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_131, _232) * in.in_var_TEXCOORD0.w, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * PER_MATERIAL._0RainTilling_1FresnelGloss_2ReflectionScale_3SubSurfaceScatteringScale.y)))).x * (_262 * _379))) + float3((((_399 * fast::clamp(((-_404) * (1.0 + ((((_363 * 0.699999988079071044921875) + float4(0.300000011920928955078125)) * 2.0) - float4(1.0)).x)) + _399, 0.0, 1.0)) * fast::clamp(_404 - (_404 * _404), 0.0, 1.0)) * ((((CBPerViewGlobal.CV_SunColor.xyz * _337) * fast::clamp(0.5 + (_381 * _381), 0.0, 1.0)) + CBPerViewGlobal.CV_SkyColor.xyz) * fast::clamp(PER_MATERIAL._0GradientScale_1HeightScale_2FoamSoftIntersectionFactor_3FoamAmount.w, 0.0, 1.0)).x) * _379);
    float3 _474 = in.in_var_TEXCOORD1.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _476 = CBPerPassWater.cbFog.vfParams.x * _474.z;
    float _486;
    if (abs(_476) > 0.00999999977648258209228515625)
    {
        _486 = (exp(_476 + CBPerPassWater.cbFog.vfParams.z) - CBPerPassWater.cbFog.vfParams.w) / _476;
    }
    else
    {
        _486 = CBPerPassWater.cbFog.vfParams.w;
    }
    float _487 = length(_474);
    float _497 = fast::clamp((_487 * CBPerPassWater.cbFog.vfRampParams.x) + CBPerPassWater.cbFog.vfRampParams.y, 0.0, 1.0);
    float _507 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_486 * (_487 * CBPerPassWater.cbFog.vfParams.y))), 0.0, 1.0)) * (((_497 * (2.0 - _497)) * CBPerPassWater.cbFog.vfRampParams.z) + CBPerPassWater.cbFog.vfRampParams.w)), CBPerPassWater.cbFog.vfSunDir.w);
    float _511 = fast::clamp((in.in_var_TEXCOORD1.z * CBPerPassWater.cbFog.vfColGradParams.x) + CBPerPassWater.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _537 = mix(float4(((float3(CBPerPassWater.cbFog.vfColGradBase) + (float3(CBPerPassWater.cbFog.vfColGradDelta) * (_511 * (2.0 - _511)))) * 1.0) + ((CBPerPassWater.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_487 * CBPerPassWater.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassWater.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_474), CBPerPassWater.cbFog.vfSunDir.xyz) * (-CBPerPassWater.cbFog.vfColGradParams.z)) + CBPerPassWater.cbFog.vfColGradParams.z))) * 1.0), _507).xyz, _433, float3(_507)) * 1.0;
    out.out_var_SV_Target0 = float4(_537.x, _537.y, _537.z, float4(0.0).w);
    return out;
}

