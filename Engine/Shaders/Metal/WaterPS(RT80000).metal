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
    float4 in_var_TEXCOORD7 [[user(locn7)]];
};

fragment WaterPS_out WaterPS(WaterPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBWater& CBWater [[buffer(2)]], texture2d<float> linearDepthTex [[texture(0)]], texture2d<float> oceanReflectionTex [[texture(1)]], texture2d<float> WaterNormalTex [[texture(2)]], texture2d<float> refractionTex [[texture(3)]], sampler aniso16xWrapSState [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]])
{
    WaterPS_out out = {};
    float3 _83 = fast::normalize(in.in_var_TEXCOORD0.xyz);
    float4 _85 = in.in_var_TEXCOORD2.xyxy * float4(0.25, 0.25, 1.0, 1.0);
    float _88 = 0.5 * PER_MATERIAL._0GradientScale_1HeightScale_2_3.x;
    float _91 = 0.5 * PER_MATERIAL._0GradientScale_1HeightScale_2_3.y;
    float4 _96 = WaterNormalTex.sample(aniso16xWrapSState, _85.xy);
    float2 _101 = _83.xy;
    float2 _104 = (_101 * (_91 * _96.w)) + (_96.xy * _88).xy;
    float4 _110 = WaterNormalTex.sample(aniso16xWrapSState, (_85.zw + _104));
    float2 _118 = _104 + ((_101 * (_91 * _110.w)) + (_110.xy * _88).xy);
    float2 _128 = WaterNormalTex.sample(aniso16xWrapSState, (in.in_var_TEXCOORD2.wz + _118)).xy * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.z;
    float4 _131 = _85 + _118.xyxy;
    float3 _145 = float3(_128.x, _128.y, float3(0.0).z) + (WaterNormalTex.sample(aniso16xWrapSState, _131.xy).xyz + WaterNormalTex.sample(aniso16xWrapSState, _131.zw).xyz);
    float2 _150 = _145.xy * (PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.w * 0.5);
    float3 _154 = fast::normalize(float3(_150.x, _150.y, _145.z) + in.in_var_TEXCOORD7.xyz);
    float2 _163 = in.in_var_TEXCOORD3.xy / float2(in.in_var_TEXCOORD3.w);
    float2 _167 = _163 * CBPerViewGlobal.CV_ScreenSize.xy;
    float _179 = linearDepthTex.read(uint2(int3(int(_167.x), int(_167.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y;
    float _184 = fast::clamp(PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.x * (_179 - in.in_var_TEXCOORD3.w), 0.0, 1.0);
    float2 _190 = _154.xy;
    float2 _209 = ((_190 * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.y) * _184) * in.in_var_TEXCOORD3.z;
    float2 _215 = fast::clamp(_163 + _209, float2(0.0), CBPerViewGlobal.CV_HPosScale.xy) * CBPerViewGlobal.CV_ScreenSize.xy;
    float3 _273 = mix(mix(CBWater.cbWater.cOceanFogColorDensity.xyz, refractionTex.sample(ssMaterialTrilinearClamp, fast::clamp(_163 + (_209 * float3(in.in_var_TEXCOORD3.www < float3(linearDepthTex.read(uint2(int3(int(_215.x), int(_215.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y)).x), float2(0.0), CBPerViewGlobal.CV_HPosScale.xy)).xyz, float3(fast::clamp(exp2(((-CBWater.cbWater.cOceanFogColorDensity.w) * precise::max(_179 - dot(in.in_var_TEXCOORD0.xyz, CBPerViewGlobal.CV_CameraFrontVector.xyz), 0.0)) / dot(_83, CBPerViewGlobal.CV_CameraFrontVector.xyz)), 0.0, 1.0))), float3(oceanReflectionTex.sample(ssMaterialTrilinearClamp, ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) + (_190 * PER_MATERIAL._0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale.x))).xyz), float3(mix(float3(0.0199999995529651641845703125), float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_83, _154) * in.in_var_TEXCOORD0.w, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * PER_MATERIAL._0RainTilling_1FresnelGloss_2ReflectionScale_3SubSurfaceScatteringScale.y)))).x * (_184 * fast::clamp(in.in_var_TEXCOORD3.w - 0.3300000131130218505859375, 0.0, 1.0)))) * 1.0;
    out.out_var_SV_Target0 = float4(_273.x, _273.y, _273.z, float4(0.0).w);
    return out;
}

