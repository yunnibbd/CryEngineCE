#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[608];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m1_pad[48];
    float4 _0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling;
    float3 _0DetailNormalsScale_1NormalsScale_2WaterFlowSpeed_3;
    float4 _0_1_2GlossMapTilling_3GlossMapScale;
    float4 _0GlossMapBias_1EnvCubeScale_2GlossMapExponent_3NormalsFlatten;
    char _m5_pad[16];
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

constant float4 _75 = {};

struct WaterVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 gl_Position [[position]];
};

struct WaterVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD [[attribute(1)]];
};

vertex WaterVS_out WaterVS(WaterVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassWater& CBPerPassWater [[buffer(2)]], constant type_CBWaterVolume& CBWaterVolume [[buffer(3)]])
{
    WaterVS_out out = {};
    float4 _87 = float4(in.in_var_POSITION.xyz, 1.0) * CBWaterVolume.cbWaterVolume.WorldMatrix;
    float _88 = _87.x;
    float3 _91 = float3(_88, _87.yz);
    float4 _92 = float4(_91.x, _91.y, _91.z, _75.w);
    float2 _95 = _91.xy;
    float2 _99 = (_95 * CBPerPassWater.cbPerPassWater.waterRippleLookup.x) + CBPerPassWater.cbPerPassWater.waterRippleLookup.zw;
    float4 _100 = float4(_99.x, _99.y, float4(1.0).z, float4(1.0).w);
    float3 _107 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _115 = fast::clamp((float2(CBPerPassWater.cbPerPassWater.waterRippleLookup.y) - abs(_95 - _107.xy)) * 0.100000001490116119384765625, float2(0.0), float2(1.0));
    _100.w = precise::min(_115.x, _115.y);
    float4 _124 = float4(_88, _87.yz, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
    float3 _125 = _107 - _91.xyz;
    float4 _126 = float4(_125.x, _125.y, _125.z, float4(1.0).w);
    float _127 = _125.z;
    _126.w = float(int(sign(_127)));
    float4 _144;
    if (dot(_126.xyz, _126.xyz) < CBWaterVolume.cbWaterVolume.cViewerColorToWaterPlane.y)
    {
        float4 _143 = _124;
        _143.z = (abs(_127) > 0.20000000298023223876953125) ? _124.z : _124.w;
        _144 = _143;
    }
    else
    {
        _144 = _124;
    }
    float2 _156 = (((_144.xy * float2(1.0, -1.0)) + _144.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float4 _157 = float4(_156.x, _156.y, _144.z, _144.w);
    float4 _158 = float4(_157.x, _157.y, float4(1.0).z, _157.w);
    _158.z = fast::clamp(1.0 - sqrt(fast::clamp(0.0199999995529651641845703125 * _144.w, 0.0, 1.0)), 0.0, 1.0);
    float4 _178 = ((in.in_var_TEXCOORD.xyxy * float4(1.0, 1.0, 2.0, 2.0)) * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.y) + ((CBPerViewGlobal.CV_AnimGenParams.zzzz * PER_MATERIAL._0DetailNormalsScale_1NormalsScale_2WaterFlowSpeed_3.z) * float4(0.25, 0.0, 1.0, 0.0));
    float2 _182 = _178.zw * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.z;
    _92.w = in.in_var_POSITION.z;
    out.gl_Position = _144;
    out.out_var_TEXCOORD0 = float4(_178.x, _178.y, _182.x, _182.y);
    out.out_var_TEXCOORD1 = _158;
    out.out_var_TEXCOORD2 = _126;
    out.out_var_TEXCOORD3 = _92;
    out.out_var_TEXCOORD4 = _100;
    return out;
}

