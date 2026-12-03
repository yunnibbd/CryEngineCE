#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct SkyPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment SkyPassPS_out SkyPassPS()
{
    SkyPassPS_out out = {};
    out.out_var_SV_Target0 = float4(0.0);
    return out;
}

