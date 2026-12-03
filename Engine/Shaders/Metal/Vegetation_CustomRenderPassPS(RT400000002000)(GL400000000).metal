#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct Vegetation_CustomRenderPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Vegetation_CustomRenderPassPS_in
{
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment Vegetation_CustomRenderPassPS_out Vegetation_CustomRenderPassPS(Vegetation_CustomRenderPassPS_in in [[stage_in]])
{
    Vegetation_CustomRenderPassPS_out out = {};
    out.out_var_SV_Target0 = float4(in.in_var_TEXCOORD2.xyz, (in.in_var_TEXCOORD2.w <= 0.0) ? in.in_var_TEXCOORD2.w : float(dot(in.in_var_TEXCOORD2.xyz, float3(0.333000004291534423828125)) > 0.0));
    return out;
}

