#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct ParticleTessVS_out
{
    float4 out_var_TEXCOORD6 [[user(locn0)]];
    float4 out_var_COLOR [[user(locn1)]];
    float4 out_var_TEXCOORD [[user(locn2)]];
    float3 out_var_AXIS0 [[user(locn3)]];
    float3 out_var_AXIS1 [[user(locn4)]];
    float4 gl_Position [[position]];
};

struct ParticleTessVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_COLOR [[attribute(1)]];
    float4 in_var_TEXCOORD [[attribute(2)]];
    float3 in_var_AXIS0 [[attribute(3)]];
    float3 in_var_AXIS1 [[attribute(4)]];
};

vertex ParticleTessVS_out ParticleTessVS(ParticleTessVS_in in [[stage_in]])
{
    ParticleTessVS_out out = {};
    out.out_var_TEXCOORD6 = in.in_var_POSITION;
    out.out_var_COLOR = in.in_var_COLOR.zyxw;
    out.out_var_TEXCOORD = in.in_var_TEXCOORD.zyxw;
    out.out_var_AXIS0 = in.in_var_AXIS0;
    out.out_var_AXIS1 = in.in_var_AXIS1;
    return out;
}

