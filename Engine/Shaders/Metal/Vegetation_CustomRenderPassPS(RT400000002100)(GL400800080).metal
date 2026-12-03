#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[576];
    float4 CM_DetailTilingAndAlphaRef;
    char _m1_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float _0CapOpacityFalloff_1_2_3;
    float4 TransmittanceColor;
    float2 _0NormalViewDependency_1BackDiffuseMultiplier_2_3;
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m6_pad[16];
    float _0VertexAlphaBlendFactor_1_2_3;
};

struct Vegetation_CustomRenderPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Vegetation_CustomRenderPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment Vegetation_CustomRenderPassPS_out Vegetation_CustomRenderPassPS(Vegetation_CustomRenderPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    Vegetation_CustomRenderPassPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = float4(in.in_var_TEXCOORD2.xyz, (in.in_var_TEXCOORD2.w <= 0.0) ? in.in_var_TEXCOORD2.w : float(dot(in.in_var_TEXCOORD2.xyz, float3(0.333000004291534423828125)) > 0.0));
    return out;
}

