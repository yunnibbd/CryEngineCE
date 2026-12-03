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
    float2 _0GradientScale_1HeightScale_2_3;
    float3 _0_1_2RipplesNormalsScale_3;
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
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment WaterPS_out WaterPS(WaterPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBWater& CBWater [[buffer(2)]], texture2d<float> linearDepthTex [[texture(0)]], texture2d<float> oceanReflectionTex [[texture(1)]], texture2d<float> WaterNormalTex [[texture(2)]], texture2d<float> refractionTex [[texture(3)]], sampler aniso16xWrapSState [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]])
{
    WaterPS_out out = {};
    float3 _81 = fast::normalize(in.in_var_TEXCOORD0.xyz);
    float4 _83 = in.in_var_TEXCOORD2.xyxy * float4(0.25, 0.25, 1.0, 1.0);
    float _86 = 0.5 * PER_MATERIAL._0GradientScale_1HeightScale_2_3.x;
    float _89 = 0.5 * PER_MATERIAL._0GradientScale_1HeightScale_2_3.y;
    float4 _94 = WaterNormalTex.sample(aniso16xWrapSState, _83.xy);
    float2 _99 = _81.xy;
    float2 _102 = (_99 * (_89 * _94.w)) + (_94.xy * _86).xy;
    float4 _108 = WaterNormalTex.sample(aniso16xWrapSState, (_83.zw + _102));
    float2 _116 = _102 + ((_99 * (_89 * _108.w)) + (_108.xy * _86).xy);
    float2 _126 = WaterNormalTex.sample(aniso16xWrapSState, (in.in_var_TEXCOORD2.wz + _116)).xy * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.z;
    float4 _129 = _83 + _116.xyxy;
    float3 _143 = float3(_126.x, _126.y, float3(0.0).z) + (WaterNormalTex.sample(aniso16xWrapSState, _129.xy).xyz + WaterNormalTex.sample(aniso16xWrapSState, _129.zw).xyz);
    float2 _147 = _143.xy * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.w;
    float3 _149 = fast::normalize(float3(_147.x, _147.y, _143.z));
    float2 _158 = in.in_var_TEXCOORD3.xy / float2(in.in_var_TEXCOORD3.w);
    float2 _162 = _158 * CBPerViewGlobal.CV_ScreenSize.xy;
    float _174 = linearDepthTex.read(uint2(int3(int(_162.x), int(_162.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y;
    float _179 = fast::clamp(PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.x * (_174 - in.in_var_TEXCOORD3.w), 0.0, 1.0);
    float2 _185 = _149.xy;
    float2 _204 = ((_185 * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.y) * _179) * in.in_var_TEXCOORD3.z;
    float2 _210 = fast::clamp(_158 + _204, float2(0.0), CBPerViewGlobal.CV_HPosScale.xy) * CBPerViewGlobal.CV_ScreenSize.xy;
    float3 _268 = mix(mix(CBWater.cbWater.cOceanFogColorDensity.xyz, refractionTex.sample(ssMaterialTrilinearClamp, fast::clamp(_158 + (_204 * float3(in.in_var_TEXCOORD3.www < float3(linearDepthTex.read(uint2(int3(int(_210.x), int(_210.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y)).x), float2(0.0), CBPerViewGlobal.CV_HPosScale.xy)).xyz, float3(fast::clamp(exp2(((-CBWater.cbWater.cOceanFogColorDensity.w) * precise::max(_174 - dot(in.in_var_TEXCOORD0.xyz, CBPerViewGlobal.CV_CameraFrontVector.xyz), 0.0)) / dot(_81, CBPerViewGlobal.CV_CameraFrontVector.xyz)), 0.0, 1.0))), float3(oceanReflectionTex.sample(ssMaterialTrilinearClamp, ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) + (_185 * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.x))).xyz), float3(mix(float3(0.0199999995529651641845703125), float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_81, _149) * in.in_var_TEXCOORD0.w, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * PER_MATERIAL._0RainTilling_1FresnelGloss_2ReflectionScale_3SubSurfaceScatteringScale.y)))).x * (_179 * fast::clamp(in.in_var_TEXCOORD3.w - 0.3300000131130218505859375, 0.0, 1.0)))) * 1.0;
    out.out_var_SV_Target0 = float4(_268.x, _268.y, _268.z, float4(0.0).w);
    return out;
}

