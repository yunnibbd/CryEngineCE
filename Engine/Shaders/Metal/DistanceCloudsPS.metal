#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[608];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m1_pad[64];
    float4 _0_1Attenuation_2StepSize_3AlphaSaturation;
    float2 _0SunColorMultiplier_1SkyColorMultiplier_2_3;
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
    float4 vfShadowDarkening;
    float4 vfShadowDarkeningSunAmb;
};

struct anon_cbVoxelFog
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

struct anon_cbClouds
{
    float4 CloudShadingColorSun;
    float4 CloudShadingColorSky;
};

struct anon_cbSVOGI
{
    float4 IntegrationMode;
};

struct type_CBPerPassForward
{
    anon_cbFog cbFog;
    anon_cbVoxelFog cbVoxelFog;
    anon_cbShadowSampling cbShadowSampling;
    anon_cbClouds cbClouds;
    anon_cbSVOGI cbSVOGI;
};

struct DistanceCloudsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DistanceCloudsPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float3 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment DistanceCloudsPS_out DistanceCloudsPS(DistanceCloudsPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(1)]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialTrilinearClamp [[sampler(0)]])
{
    DistanceCloudsPS_out out = {};
    float2 _55 = fast::normalize(in.in_var_TEXCOORD1).xy * PER_MATERIAL._0_1Attenuation_2StepSize_3AlphaSaturation.z;
    float4 _59 = diffuseTex.sample(ssMaterialTrilinearClamp, in.in_var_TEXCOORD0);
    float _62;
    _62 = 0.0;
    for (int _65 = 0; _65 < 8; )
    {
        _62 += diffuseTex.sample(ssMaterialTrilinearClamp, (in.in_var_TEXCOORD0 + (_55 * float(_65)))).x;
        _65++;
        continue;
    }
    out.out_var_SV_Target0 = float4(mix(CBPerPassForward.cbClouds.CloudShadingColorSky.xyz * PER_MATERIAL._0SunColorMultiplier_1SkyColorMultiplier_2_3.y, CBPerPassForward.cbClouds.CloudShadingColorSun.xyz * PER_MATERIAL._0SunColorMultiplier_1SkyColorMultiplier_2_3.x, float3(exp2((-PER_MATERIAL._0_1Attenuation_2StepSize_3AlphaSaturation.y) * _62))) * 1.0, powr(_59.x, PER_MATERIAL._0_1Attenuation_2StepSize_3AlphaSaturation.w));
    return out;
}

