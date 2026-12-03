#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    char _m1_pad[112];
    float4 CM_DetailTilingAndAlphaRef;
    char _m2_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[128];
    float _0VertexAlphaBlendFactor_1_2_3;
};

struct type_CBPerPassShadowGen
{
    float4 CP_ShadowGen_LightPos;
    float4 CP_ShadowGen_ViewPos;
    float4 CP_ShadowGen_DepthTestBias;
    float4 CP_ShadowGen_FrustumInfo;
    float4 CP_ShadowGen_VegetationAlphaClamp;
};

struct Common_SG_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float gl_FragDepth [[depth(any)]];
};

struct Common_SG_PS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float in_var_TEXCOORD1 [[user(locn1)]];
    float3 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment Common_SG_PS_out Common_SG_PS(Common_SG_PS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(1)]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    Common_SG_PS_out out = {};
    float3 _57 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0).xyz * PER_MATERIAL.MatDifColor.xyz;
    float4 _58 = float4(_57.x, _57.y, _57.z, float4(0.0).w);
    _58.w = CBPerPassShadowGen.CP_ShadowGen_VegetationAlphaClamp.x;
    float3 _65 = (fast::normalize(in.in_var_TEXCOORD2) * 0.5) + float3(0.5);
    float4 _66 = float4(_65.x, _65.y, _65.z, float4(0.0).w);
    _66.w = 1.0;
    out.out_var_SV_Target0 = _58;
    out.out_var_SV_Target1 = _66;
    out.gl_FragDepth = in.in_var_TEXCOORD1;
    return out;
}

