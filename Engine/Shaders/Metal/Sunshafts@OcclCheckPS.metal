#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct OcclCheckPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment OcclCheckPS_out OcclCheckPS()
{
    OcclCheckPS_out out = {};
    out.out_var_SV_Target0 = float4(1.0, 0.0, 0.0, 1.0);
    return out;
}

