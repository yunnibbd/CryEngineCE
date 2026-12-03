#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct SkyZPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

fragment SkyZPS_out SkyZPS()
{
    SkyZPS_out out = {};
    out.out_var_SV_Target0 = float4(0.0);
    out.out_var_SV_Target1 = float4(0.0);
    out.out_var_SV_Target2 = float4(0.0);
    return out;
}

