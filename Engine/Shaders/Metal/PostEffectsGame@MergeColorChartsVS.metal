#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct MergeColorChartsVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float3 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct MergeColorChartsVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex MergeColorChartsVS_out MergeColorChartsVS(MergeColorChartsVS_in in [[stage_in]])
{
    MergeColorChartsVS_out out = {};
    float2 _32 = (in.in_var_POSITION.xy * float2(2.0, -2.0)) - float2(1.0, -1.0);
    out.gl_Position = float4(_32.x, _32.y, float2(0.0, 1.0).x, float2(0.0, 1.0).y);
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    out.out_var_TEXCOORD1 = float3(0.0);
    return out;
}

