#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[608];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m1_pad[80];
    float4 _0_1_2DiffOccStrength_3SpecOccStrength;
};

struct EyeOverlayPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct EyeOverlayPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment EyeOverlayPS_out EyeOverlayPS(EyeOverlayPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> specularTex [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    EyeOverlayPS_out out = {};
    float2 out_var_SV_Target0 = {};
    out_var_SV_Target0 = float2(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w * PER_MATERIAL._0_1_2DiffOccStrength_3SpecOccStrength.z, mix(1.0, specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w, PER_MATERIAL._0_1_2DiffOccStrength_3SpecOccStrength.w));
    out.out_var_SV_Target0.xy = out_var_SV_Target0;
    return out;
}

