#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct OceanBottomPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment OceanBottomPS_out OceanBottomPS()
{
    OceanBottomPS_out out = {};
    out.out_var_SV_Target0 = float4(0.0, 0.0, 0.0, 1.0);
    return out;
}

