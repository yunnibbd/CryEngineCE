#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct quadVS_out
{
    float4 out_var_POSITION [[user(locn0)]];
    float3 out_var_TEXCOORD0 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct quadVS_in
{
    float3 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex quadVS_out quadVS(quadVS_in in [[stage_in]])
{
    quadVS_out out = {};
    out.out_var_POSITION = float4(in.in_var_POSITION.xy, 0.0, 1.0);
    out.out_var_TEXCOORD0 = float3(in.in_var_TEXCOORD0, in.in_var_POSITION.z);
    return out;
}

