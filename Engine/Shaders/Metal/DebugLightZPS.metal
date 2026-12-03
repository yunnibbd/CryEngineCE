#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct DebugLightZPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment DebugLightZPS_out DebugLightZPS()
{
    DebugLightZPS_out out = {};
    out.out_var_SV_Target0 = float4(0.001000000047497451305389404296875);
    return out;
}

