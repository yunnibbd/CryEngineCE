#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 texToTexParamsTC;
};

struct TexToTexRegVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct TexToTexRegVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex TexToTexRegVS_out TexToTexRegVS(TexToTexRegVS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]])
{
    TexToTexRegVS_out out = {};
    out.gl_Position = in.in_var_POSITION;
    out.out_var_TEXCOORD0 = (float2(in.in_var_TEXCOORD0.x, 1.0 - in.in_var_TEXCOORD0.y) * PER_BATCH.texToTexParamsTC.zw) + PER_BATCH.texToTexParamsTC.xy;
    return out;
}

