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
    char _m3_pad[48];
    float _0EmittanceMapGamma_1_2_3;
    char _m4_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m5_pad[32];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

fragment Common_SG_PS_out Common_SG_PS(Common_SG_PS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    Common_SG_PS_out out = {};
    float4 _49 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0);
    if ((_49.w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float3 _61 = _49.xyz * PER_MATERIAL.MatDifColor.xyz;
    float4 _62 = float4(_61.x, _61.y, _61.z, float4(0.0).w);
    _62.w = 1.0;
    float3 _66 = (fast::normalize(in.in_var_TEXCOORD2) * 0.5) + float3(0.5);
    float4 _67 = float4(_66.x, _66.y, _66.z, float4(0.0).w);
    _67.w = 1.0;
    out.out_var_SV_Target0 = _62;
    out.out_var_SV_Target1 = _67;
    out.gl_FragDepth = in.in_var_TEXCOORD1;
    return out;
}

