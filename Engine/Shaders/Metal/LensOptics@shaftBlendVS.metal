#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct shaftBlendVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct shaftBlendVS_in
{
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex shaftBlendVS_out shaftBlendVS(shaftBlendVS_in in [[stage_in]])
{
    shaftBlendVS_out out = {};
    float2 _21 = (in.in_var_TEXCOORD0 * 2.0) - float2(1.0);
    out.gl_Position = float4(_21.x, _21.y, float2(0.0, 1.0).x, float2(0.0, 1.0).y);
    out.out_var_TEXCOORD0 = float2(in.in_var_TEXCOORD0.x, 1.0 - in.in_var_TEXCOORD0.y);
    return out;
}

