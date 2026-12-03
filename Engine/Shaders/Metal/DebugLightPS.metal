#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct DebugLightPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DebugLightPS_in
{
    float4 in_var_COLOR0 [[user(locn0)]];
};

fragment DebugLightPS_out DebugLightPS(DebugLightPS_in in [[stage_in]])
{
    DebugLightPS_out out = {};
    out.out_var_SV_Target0 = in.in_var_COLOR0;
    return out;
}

