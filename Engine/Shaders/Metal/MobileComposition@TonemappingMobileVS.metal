#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct TonemappingMobileVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct TonemappingMobileVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex TonemappingMobileVS_out TonemappingMobileVS(TonemappingMobileVS_in in [[stage_in]])
{
    TonemappingMobileVS_out out = {};
    out.gl_Position = float4((in.in_var_POSITION.x * 2.0) - 1.0, ((1.0 - in.in_var_POSITION.y) * 2.0) - 1.0, in.in_var_POSITION.z, 1.0);
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0.x, in.in_var_TEXCOORD0.y, float4(0.0).z, float4(0.0).w);
    return out;
}

