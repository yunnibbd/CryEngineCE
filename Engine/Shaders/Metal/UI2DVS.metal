#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct UI2DVS_out
{
    float4 out_var_COLOR0 [[user(locn0)]];
    float2 out_var_TEXCOORD0 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct UI2DVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_COLOR0 [[attribute(1)]];
    float2 in_var_TEXCOORD0 [[attribute(2)]];
};

vertex UI2DVS_out UI2DVS(UI2DVS_in in [[stage_in]])
{
    UI2DVS_out out = {};
    out.gl_Position = in.in_var_POSITION;
    out.out_var_COLOR0 = in.in_var_COLOR0.zyxw;
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    return out;
}

