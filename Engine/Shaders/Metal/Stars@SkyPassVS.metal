#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct SkyPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct SkyPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex SkyPassVS_out SkyPassVS(SkyPassVS_in in [[stage_in]])
{
    SkyPassVS_out out = {};
    out.gl_Position = float4((float2(in.in_var_POSITION.x, 1.0 - in.in_var_POSITION.y) * 2.0) - float2(1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = float4(0.0);
    return out;
}

