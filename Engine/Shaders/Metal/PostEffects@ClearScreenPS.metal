#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 clrScrParams;
};

struct ClearScreenPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment ClearScreenPS_out ClearScreenPS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]])
{
    ClearScreenPS_out out = {};
    out.out_var_SV_Target0 = PER_BATCH.clrScrParams;
    return out;
}

