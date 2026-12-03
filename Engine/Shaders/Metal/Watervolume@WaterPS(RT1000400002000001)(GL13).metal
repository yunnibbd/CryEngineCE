#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[464];
    float4 MatSpecColor;
    char _m1_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float4 _0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling;
    float3 _0DetailNormalsScale_1NormalsScale_2WaterFlowSpeed_3;
    float4 _0_1_2GlossMapTilling_3GlossMapScale;
    float4 _0GlossMapBias_1EnvCubeScale_2GlossMapExponent_3NormalsFlatten;
    char _m6_pad[16];
    float3 _0_1_2VertexWaveScale_3;
    float4 _0_1ssrBorderSizeY_2ssrBorderSizeZ_3ssrBorderFadeExponent;
    float3 _0ssrDistanceAtt_1ssrSamplingAtt_2ssrBGMultiplier_3;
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

constant float _110 = {};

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
};

fragment WaterPS_out WaterPS(WaterPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassWater& CBPerPassWater [[buffer(2)]], constant type_CBWaterVolume& CBWaterVolume [[buffer(3)]], texture2d<float> WaterDynRipplesTex [[texture(0)]], texture2d<float> linearDepthTex [[texture(1)]], texture2d<float> reflectionTex [[texture(2)]], texture2d<float> WaterNormalTex [[texture(3)]], texture2d<float> volFogShadowTex [[texture(4)]], texture2d<float> WaterSmoothnessTex [[texture(5)]], texture2d<float> refractionTex [[texture(6)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler aniso16xWrapSState [[sampler(1)]], sampler ssMaterialTrilinearClamp [[sampler(2)]], sampler aniso16xClampSState [[sampler(3)]])
{
    WaterPS_out out = {};
    float2 _119 = float2(in.in_var_TEXCOORD1.w);
    float3 _125 = fast::normalize(in.in_var_TEXCOORD2.xyz);
    float4 _127 = in.in_var_TEXCOORD0.xyxy * float4(0.25, 0.25, 1.0, 1.0);
    float4 _132 = WaterNormalTex.sample(aniso16xWrapSState, _127.xy);
    float2 _139 = _125.xy;
    float2 _142 = (_139 * (0.100000001490116119384765625 * _132.w)) + float3((_132 * 0.1500000059604644775390625).xy, _110).xy;
    float4 _148 = WaterNormalTex.sample(aniso16xWrapSState, (_127.zw + _142));
    float2 _158 = _142 + ((_139 * (0.100000001490116119384765625 * _148.w)) + float3((_148 * 0.1500000059604644775390625).xy, _110).xy);
    float4 _165 = WaterDynRipplesTex.sample(ssMaterialTrilinearClamp, (in.in_var_TEXCOORD4.xy + (_158 * float2(0.039999999105930328369140625))));
    float2 _170 = float2(((_165 * 0.1500000059604644775390625) - float4(0.07500000298023223876953125)).xy);
    float4 _171 = float4(_170.x, _170.y, _165.z, _165.w);
    _171.z = 0.100000001490116119384765625 * _165.z;
    float4 _177 = _171 * in.in_var_TEXCOORD4.w;
    float2 _183 = _158 + (((_139 * _177.z) + _177.xy) * 4.0);
    float4 _201 = (in.in_var_TEXCOORD0.xyxy / float4(PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.y)) * (float4(0.25, 0.25, 1.0, 1.0) * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.y);
    float2 _210 = WaterNormalTex.sample(aniso16xWrapSState, ((((in.in_var_TEXCOORD0.zwzw * 0.5) / float4(PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.y * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.z)) * ((2.0 * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.y) * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.z)) + _183.xyxy).xy).xy * PER_MATERIAL._0DetailNormalsScale_1NormalsScale_2WaterFlowSpeed_3.x;
    float2 _222 = _201.zw;
    float3 _227 = (float3(_210.x, _210.y, float3(0.0, 0.0, 1.0).z) + WaterNormalTex.sample(aniso16xWrapSState, (_201.xy + _183)).xyz) + WaterNormalTex.sample(aniso16xWrapSState, (_222 + _183)).xyz;
    float2 _235 = _222 * PER_MATERIAL._0_1_2GlossMapTilling_3GlossMapScale.z;
    float2 _236 = _183 * 0.0500000007450580596923828125;
    float4 _269 = WaterDynRipplesTex.sample(ssMaterialTrilinearClamp, in.in_var_TEXCOORD4.xy);
    float2 _273 = (_227.xy * PER_MATERIAL._0DetailNormalsScale_1NormalsScale_2WaterFlowSpeed_3.y).xy + (_269.xy * in.in_var_TEXCOORD4.w);
    float3 _275 = fast::normalize(float3(_273.x, _273.y, _227.z));
    float2 _281 = ((in.in_var_TEXCOORD1.xy / _119) * in.in_var_TEXCOORD1.w).xy / _119;
    float2 _285 = _281 * CBPerViewGlobal.CV_ScreenSize.xy;
    float _297 = linearDepthTex.read(uint2(int3(int(_285.x), int(_285.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y;
    float _302 = fast::clamp(PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.x * (_297 - in.in_var_TEXCOORD1.w), 0.0, 1.0);
    float2 _306 = _275.xy * PER_MATERIAL._0GlossMapBias_1EnvCubeScale_2GlossMapExponent_3NormalsFlatten.w;
    float2 _314 = float2(CBPerViewGlobal.CV_HPosScale.xy);
    float2 _315 = ((_306 * _302) * in.in_var_TEXCOORD1.z) * _314;
    float2 _317 = (_281 + _315) * CBPerViewGlobal.CV_ScreenSize.xy;
    float3 _328 = float3(linearDepthTex.read(uint2(int3(int(_317.x), int(_317.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y);
    float3 _331 = float3(in.in_var_TEXCOORD1.www < _328);
    float4 _341 = refractionTex.sample(ssMaterialTrilinearClamp, (_281 + (_315 * _331.x)));
    float _360 = log2(CBPerViewGlobal.CV_ScreenSize.y * 0.5) - 4.0;
    float2 _366 = ((_306 * 0.5) * _302) * in.in_var_TEXCOORD1.z;
    float2 _369 = (_281 + (_366 * _314)) * CBPerViewGlobal.CV_ScreenSize.xy;
    float2 _383 = _366 * float2(CBPerViewGlobal.CV_HPosScale.x, 1.0);
    _383.y = 1.0 - ((1.0 - _383.y) * CBPerViewGlobal.CV_HPosScale.y);
    float4 _399 = float4(in.in_var_TEXCOORD3.xyz, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
    float4 _408 = float4(in.in_var_TEXCOORD3.xyz + fast::normalize(reflect(float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w) - in.in_var_TEXCOORD3.xyz, mix(float3(0.0, 0.0, 1.0), _275, float3(PER_MATERIAL._0GlossMapBias_1EnvCubeScale_2GlossMapExponent_3NormalsFlatten.w)))), 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
    float3 _429 = reflectionTex.sample(aniso16xClampSState, (_281 + (_383 * float(in.in_var_TEXCOORD1.w < (linearDepthTex.read(uint2(int3(int(_369.x), int(_369.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y)))), gradient2d((((fast::normalize((_408 / float4(_408.w)).xy - (_399 / float4(_399.w)).xy) * _314).xy * (_360 - (((fast::clamp(((1.0 - powr(1.0 - ((WaterSmoothnessTex.sample(ssMaterialTrilinear, (_235 + _236)).x + WaterSmoothnessTex.sample(ssMaterialTrilinear, ((_235 * 8.0) + _236)).x) * 0.5), PER_MATERIAL._0GlossMapBias_1EnvCubeScale_2GlossMapExponent_3NormalsFlatten.z)) * PER_MATERIAL._0_1_2GlossMapTilling_3GlossMapScale.w) + PER_MATERIAL._0GlossMapBias_1EnvCubeScale_2GlossMapExponent_3NormalsFlatten.x, 0.0, 1.0) * PER_MATERIAL.MatSpecColor.w) * PER_MATERIAL.MatSpecColor.w) * _360))) * CBPerViewGlobal.CV_ScreenSize.w) * 32.0, float2(0.0))).xyz;
    float4 _496 = volFogShadowTex.sample(ssMaterialTrilinear, _281);
    float _497 = _496.y;
    float2 _502 = fast::clamp((CBPerPassWater.cbVolFogShadow.volFogShadowDarkeningSunAmb.xz * _497) + CBPerPassWater.cbVolFogShadow.volFogShadowDarkeningSunAmb.yw, float2(0.0), float2(1.0));
    float4 _503 = -in.in_var_TEXCOORD2;
    float3 _507 = float3(_503.xyz);
    float _510 = CBPerPassWater.cbFog.vfParams.x * _503.z;
    float _520;
    if (abs(_510) > 0.00999999977648258209228515625)
    {
        _520 = (exp(_510 + CBPerPassWater.cbFog.vfParams.z) - CBPerPassWater.cbFog.vfParams.w) / _510;
    }
    else
    {
        _520 = CBPerPassWater.cbFog.vfParams.w;
    }
    float _521 = length(_507);
    float _531 = fast::clamp((_521 * CBPerPassWater.cbFog.vfRampParams.x) + CBPerPassWater.cbFog.vfRampParams.y, 0.0, 1.0);
    float _541 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_520 * (_521 * CBPerPassWater.cbFog.vfParams.y))), 0.0, 1.0)) * (((_531 * (2.0 - _531)) * CBPerPassWater.cbFog.vfRampParams.z) + CBPerPassWater.cbFog.vfRampParams.w)), CBPerPassWater.cbFog.vfSunDir.w);
    float _544 = fast::clamp((in.in_var_TEXCOORD3.z * CBPerPassWater.cbFog.vfColGradParams.x) + CBPerPassWater.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _562 = ((float3(CBPerPassWater.cbFog.vfColGradBase) + (float3(CBPerPassWater.cbFog.vfColGradDelta) * (_544 * (2.0 - _544)))) * _502.y) + ((CBPerPassWater.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_521 * CBPerPassWater.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassWater.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_507), CBPerPassWater.cbFog.vfSunDir.xyz) * (-CBPerPassWater.cbFog.vfColGradParams.z)) + CBPerPassWater.cbFog.vfColGradParams.z))) * _502.x);
    float3 _567 = float4(_562, _541).xyz;
    float3 _576 = mix(mix(_567 * CBPerPassWater.cbVolFogShadow.volFogShadowDarkening.x, _567, float3(_497)).xyz, mix(mix(CBWaterVolume.cbWaterVolume.cFogColorDensity.xyz, _341.xyz, float3(fast::clamp(exp2(((-CBWaterVolume.cbWaterVolume.cFogColorDensity.w) * precise::max(mix(float3(_297), _328, _331).x - dot(in.in_var_TEXCOORD2.xyz, CBPerViewGlobal.CV_CameraFrontVector.xyz), 0.0)) / dot(_125, CBPerViewGlobal.CV_CameraFrontVector.xyz)), 0.0, 1.0))), _429, float3(fast::clamp(0.0500000007450580596923828125 + (0.949999988079071044921875 * powr(1.0 - (dot(_125, _275) * in.in_var_TEXCOORD2.w), 5.0)), 0.0, 1.0) * (_302 * fast::clamp(in.in_var_TEXCOORD1.w - 0.3300000131130218505859375, 0.0, 1.0)))), float3(fast::clamp(_541, 0.0, 1.0))) * 1.0;
    out.out_var_SV_Target0 = float4(_576.x, _576.y, _576.z, float4(1.0).w);
    return out;
}

