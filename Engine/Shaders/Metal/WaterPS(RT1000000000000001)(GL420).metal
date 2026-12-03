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
};

fragment WaterPS_out WaterPS(WaterPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassWater& CBPerPassWater [[buffer(2)]], constant type_CBWater& CBWater [[buffer(3)]], texture2d<float> FoamTex [[texture(0)]], texture2d<float> WaterDynRipplesTex [[texture(1)]], texture2d<float> linearDepthTex [[texture(2)]], texture2d<float> oceanReflectionTex [[texture(3)]], texture2d<float> WaterNormalTex [[texture(4)]], texture2d<float> waterGlossTex [[texture(5)]], texture2d<float> refractionTex [[texture(6)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler aniso16xWrapSState [[sampler(1)]], sampler ssMaterialTrilinearClamp [[sampler(2)]])
{
    WaterPS_out out = {};
    float3 _129 = fast::normalize(in.in_var_TEXCOORD0.xyz);
    float4 _131 = in.in_var_TEXCOORD2.xyxy * float4(0.25, 0.25, 1.0, 1.0);
    float _134 = 0.5 * PER_MATERIAL._0GradientScale_1HeightScale_2FoamSoftIntersectionFactor_3FoamAmount.x;
    float _137 = 0.5 * PER_MATERIAL._0GradientScale_1HeightScale_2FoamSoftIntersectionFactor_3FoamAmount.y;
    float4 _142 = WaterNormalTex.sample(aniso16xWrapSState, _131.xy);
    float2 _147 = _129.xy;
    float2 _150 = (_147 * (_137 * _142.w)) + (_142.xy * _134).xy;
    float4 _156 = WaterNormalTex.sample(aniso16xWrapSState, (_131.zw + _150));
    float2 _164 = _150 + ((_147 * (_137 * _156.w)) + (_156.xy * _134).xy);
    float4 _171 = WaterDynRipplesTex.sample(ssMaterialTrilinearClamp, (in.in_var_TEXCOORD7.xy + (_164 * float2(0.039999999105930328369140625))));
    float2 _173 = _171.xy * _134;
    float4 _174 = float4(_173.x, _173.y, _171.z, _171.w);
    _174.z = _137 * _171.z;
    float4 _180 = _174 * in.in_var_TEXCOORD7.w;
    float2 _186 = _164 + (((_147 * 4.0) * _180.z) + _180.xy);
    float2 _196 = WaterNormalTex.sample(aniso16xWrapSState, (in.in_var_TEXCOORD2.wz + _186)).xy * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.z;
    float4 _199 = _131 + _186.xyxy;
    float3 _213 = float3(_196.x, _196.y, float3(0.0).z) + (WaterNormalTex.sample(aniso16xWrapSState, _199.xy).xyz + WaterNormalTex.sample(aniso16xWrapSState, _199.zw).xyz);
    float2 _225 = (_213.xy * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.w).xy + (WaterDynRipplesTex.sample(ssMaterialTrilinearClamp, in.in_var_TEXCOORD7.xy).xy * in.in_var_TEXCOORD7.w);
    float3 _227 = fast::normalize(float3(_225.x, _225.y, _213.z));
    float2 _236 = in.in_var_TEXCOORD3.xy / float2(in.in_var_TEXCOORD3.w);
    float2 _240 = _236 * CBPerViewGlobal.CV_ScreenSize.xy;
    float _252 = linearDepthTex.read(uint2(int3(int(_240.x), int(_240.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y;
    float _255 = _252 - in.in_var_TEXCOORD3.w;
    float _257 = fast::clamp(PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.x * _255, 0.0, 1.0);
    float2 _263 = _227.xy;
    float2 _282 = ((_263 * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.y) * _257) * in.in_var_TEXCOORD3.z;
    float2 _288 = fast::clamp(_236 + _282, float2(0.0), CBPerViewGlobal.CV_HPosScale.xy) * CBPerViewGlobal.CV_ScreenSize.xy;
    float _332 = fast::clamp(dot(_227, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _336 = fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, reflect(-_129, _227)), 0.0, 1.0);
    float3 _352 = float3(oceanReflectionTex.sample(ssMaterialTrilinearClamp, ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) + (_263 * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.x))).xyz) + float3((in.in_var_TEXCOORD6 * (_332 * dot(in.in_var_TEXCOORD5.zw, float2(powr(_336, in.in_var_TEXCOORD5.x), powr(_336, in.in_var_TEXCOORD5.y))))).xyz);
    float _374 = fast::clamp(in.in_var_TEXCOORD3.w - 0.3300000131130218505859375, 0.0, 1.0);
    float _376 = dot(_352, float3(0.333000004291534423828125));
    float4 _393 = FoamTex.sample(ssMaterialTrilinear, ((in.in_var_TEXCOORD2.xy * PER_MATERIAL._0FoamCrestAmount_1FoamTilling_2RipplesNormalsScale_3.y) + (_263 * 0.100000001490116119384765625)));
    float _394 = _393.x;
    float _399 = fast::clamp(precise::max(0.3499999940395355224609375, PER_MATERIAL._0GradientScale_1HeightScale_2FoamSoftIntersectionFactor_3FoamAmount.z) * _255, 0.0, 1.0);
    float3 _428 = mix(mix(CBWater.cbWater.cOceanFogColorDensity.xyz, refractionTex.sample(ssMaterialTrilinearClamp, fast::clamp(_236 + (_282 * float3(in.in_var_TEXCOORD3.www < float3(linearDepthTex.read(uint2(int3(int(_288.x), int(_288.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y)).x), float2(0.0), CBPerViewGlobal.CV_HPosScale.xy)).xyz, float3(fast::clamp(exp2(((-CBWater.cbWater.cOceanFogColorDensity.w) * precise::max(_252 - dot(in.in_var_TEXCOORD0.xyz, CBPerViewGlobal.CV_CameraFrontVector.xyz), 0.0)) / dot(_129, CBPerViewGlobal.CV_CameraFrontVector.xyz)), 0.0, 1.0))), _352, float3(mix(float3(0.0199999995529651641845703125), float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_129, _227) * in.in_var_TEXCOORD0.w, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * PER_MATERIAL._0RainTilling_1FresnelGloss_2ReflectionScale_3SubSurfaceScatteringScale.y)))).x * (_257 * _374))) + float3((((_394 * fast::clamp(((-_399) * (1.0 + ((((waterGlossTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD2.xy * 0.0500000007450580596923828125)) * 0.699999988079071044921875) + float4(0.300000011920928955078125)) * 2.0) - float4(1.0)).x)) + _394, 0.0, 1.0)) * fast::clamp(_399 - (_399 * _399), 0.0, 1.0)) * ((((CBPerViewGlobal.CV_SunColor.xyz * _332) * fast::clamp(0.5 + (_376 * _376), 0.0, 1.0)) + CBPerViewGlobal.CV_SkyColor.xyz) * fast::clamp(PER_MATERIAL._0GradientScale_1HeightScale_2FoamSoftIntersectionFactor_3FoamAmount.w, 0.0, 1.0)).x) * _374);
    float3 _469 = in.in_var_TEXCOORD1.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _471 = CBPerPassWater.cbFog.vfParams.x * _469.z;
    float _481;
    if (abs(_471) > 0.00999999977648258209228515625)
    {
        _481 = (exp(_471 + CBPerPassWater.cbFog.vfParams.z) - CBPerPassWater.cbFog.vfParams.w) / _471;
    }
    else
    {
        _481 = CBPerPassWater.cbFog.vfParams.w;
    }
    float _482 = length(_469);
    float _492 = fast::clamp((_482 * CBPerPassWater.cbFog.vfRampParams.x) + CBPerPassWater.cbFog.vfRampParams.y, 0.0, 1.0);
    float _502 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_481 * (_482 * CBPerPassWater.cbFog.vfParams.y))), 0.0, 1.0)) * (((_492 * (2.0 - _492)) * CBPerPassWater.cbFog.vfRampParams.z) + CBPerPassWater.cbFog.vfRampParams.w)), CBPerPassWater.cbFog.vfSunDir.w);
    float _506 = fast::clamp((in.in_var_TEXCOORD1.z * CBPerPassWater.cbFog.vfColGradParams.x) + CBPerPassWater.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _532 = mix(float4(((float3(CBPerPassWater.cbFog.vfColGradBase) + (float3(CBPerPassWater.cbFog.vfColGradDelta) * (_506 * (2.0 - _506)))) * 1.0) + ((CBPerPassWater.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_482 * CBPerPassWater.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassWater.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_469), CBPerPassWater.cbFog.vfSunDir.xyz) * (-CBPerPassWater.cbFog.vfColGradParams.z)) + CBPerPassWater.cbFog.vfColGradParams.z))) * 1.0), _502).xyz, _428, float3(_502)) * 1.0;
    out.out_var_SV_Target0 = float4(_532.x, _532.y, _532.z, float4(0.0).w);
    return out;
}

