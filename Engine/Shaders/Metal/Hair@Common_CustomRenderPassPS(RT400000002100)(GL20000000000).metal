#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct Common_CustomRenderPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Common_CustomRenderPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment Common_CustomRenderPassPS_out Common_CustomRenderPassPS(Common_CustomRenderPassPS_in in [[stage_in]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    Common_CustomRenderPassPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy)).w - 0.5) < 0.0)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = float4(in.in_var_TEXCOORD2.xyz, (in.in_var_TEXCOORD2.w <= 0.0) ? in.in_var_TEXCOORD2.w : float(dot(in.in_var_TEXCOORD2.xyz, float3(0.333000004291534423828125)) > 0.0));
    return out;
}

