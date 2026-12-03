#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 g_ScreenSize;
};

struct SSRRaytraceVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct SSRRaytraceVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float3 in_var_TEXCOORD1 [[attribute(2)]];
};

vertex SSRRaytraceVS_out SSRRaytraceVS(SSRRaytraceVS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]])
{
    SSRRaytraceVS_out out = {};
    float4 _30 = in.in_var_POSITION;
    float4 _35 = _30;
    _35.y = 1.0 - _30.y;
    float2 _48 = (in.in_var_TEXCOORD0.xy * PER_BATCH.g_ScreenSize.xy) * 0.25;
    out.gl_Position = float4((_35.xy * 2.0) - float2(1.0), _30.z, 1.0);
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0.x, in.in_var_TEXCOORD0.y, _48.x, _48.y);
    out.out_var_TEXCOORD1 = float4(in.in_var_TEXCOORD1.x, in.in_var_TEXCOORD1.y, in.in_var_TEXCOORD1.z, float4(0.0).w);
    return out;
}

