#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vClearDepth;
    float4 vClearRect;
};

struct ClearVS_out
{
    float4 gl_Position [[position]];
};

struct ClearVS_in
{
    float3 in_var_POSITION [[attribute(0)]];
};

vertex ClearVS_out ClearVS(ClearVS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]])
{
    ClearVS_out out = {};
    out.gl_Position = float4((in.in_var_POSITION.xy * PER_BATCH.vClearRect.xy) + PER_BATCH.vClearRect.zw, PER_BATCH.vClearDepth.x, 1.0);
    return out;
}

