#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct InputLayoutVS_out
{
    float4 out_var_POSITION [[user(locn0)]];
    float4 out_var_TEXCOORD4 [[user(locn1)]];
    float4 out_var_TEXCOORD5 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct InputLayoutVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex InputLayoutVS_out InputLayoutVS(InputLayoutVS_in in [[stage_in]])
{
    InputLayoutVS_out out = {};
    out.out_var_POSITION = float4(in.in_var_POSITION.x, in.in_var_POSITION.y, float4(0.0).z, float4(0.0).w);
    out.out_var_TEXCOORD4 = float4(0.0);
    out.out_var_TEXCOORD5 = float4(0.0);
    return out;
}

