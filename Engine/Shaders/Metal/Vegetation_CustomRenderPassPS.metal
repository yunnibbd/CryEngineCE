#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vfHeightDensityRampParams;
    float4 vfScatteringParams;
    float4 vfGlobalEnvProbeParams0;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 vfDistributionParams;
    float4 vfSamplingParams;
    float3 vfColGradDelta;
    float4 irreg_kernel_2d[8];
    float4 vfRampParams;
    float4 vfColGradRadial;
    float4 vfGlobalEnvProbeParams1;
    float4 PS_NearFarClipDist;
    float4 vfColGradParams;
    float4 vfHeightDensityParams;
    float4 PS_ScreenSize;
    float3 vfColGradBase;
    float4 vfDistanceParams;
    float4 vfParams;
    float4 vfScatteringSecondaryColor;
    float4 vfSunDir;
};

struct Vegetation_CustomRenderPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Vegetation_CustomRenderPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1_centroid [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment Vegetation_CustomRenderPassPS_out Vegetation_CustomRenderPassPS(Vegetation_CustomRenderPassPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> sceneLinearDepthTex [[texture(0)]])
{
    Vegetation_CustomRenderPassPS_out out = {};
    out.out_var_SV_Target0 = float4(float3(fast::clamp(((sceneLinearDepthTex.read(uint2(int3(int2((in.in_var_TEXCOORD1_centroid.xy / float2(in.in_var_TEXCOORD1_centroid.w)) * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0).x * PER_BATCH.PS_NearFarClipDist.y) - 1.5) * 0.333000004291534423828125, 0.0, 1.0)) * in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD0.w);
    return out;
}

