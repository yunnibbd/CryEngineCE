#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct DeferredOceanCausticsStencilPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment DeferredOceanCausticsStencilPS_out DeferredOceanCausticsStencilPS()
{
    DeferredOceanCausticsStencilPS_out out = {};
    out.out_var_SV_Target0 = float4(0.0);
    return out;
}

