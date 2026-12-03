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
    float SkyDome_StarIntensity;
    float4 vfColGradParams;
    float4 vfHeightDensityParams;
    float3 vfColGradBase;
    float4 vfDistanceParams;
    float4 vfParams;
    float4 vfScatteringSecondaryColor;
    float4 vfSunDir;
};

struct StarsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct StarsPS_in
{
    float2 in_var_TEXCOORD [[user(locn0)]];
    float4 in_var_COLOR [[user(locn1)]];
};

fragment StarsPS_out StarsPS(StarsPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]])
{
    StarsPS_out out = {};
    float2 _33 = (in.in_var_TEXCOORD * 3.5) - float2(1.75);
    float _36 = exp(-dot(_33, _33));
    out.out_var_SV_Target0 = float4(((in.in_var_COLOR.xyz * _36) + ((in.in_var_COLOR.www * 5.0) * powr(_36, 10.0))) * PER_BATCH.SkyDome_StarIntensity, _36);
    return out;
}

