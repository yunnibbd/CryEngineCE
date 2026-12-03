#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 g_vSrcRTRect;
    float4 g_vSrcRTSize;
};

struct DXTCompressVS_out
{
    float4 out_var_POSITION0 [[user(locn0)]];
    float2 out_var_TEXCOORD0 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct DXTCompressVS_in
{
    float4 in_var_POSITION0 [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex DXTCompressVS_out DXTCompressVS(DXTCompressVS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]])
{
    DXTCompressVS_out out = {};
    float2 _31 = (in.in_var_POSITION0.xy * 2.0) - float2(1.0);
    float4 _32 = float4(_31.x, _31.y, in.in_var_POSITION0.z, in.in_var_POSITION0.w);
    _32.y = -_31.y;
    out.out_var_POSITION0 = _32;
    out.out_var_TEXCOORD0 = (PER_BATCH.g_vSrcRTSize.zw * (PER_BATCH.g_vSrcRTRect.xy + (in.in_var_TEXCOORD0 * PER_BATCH.g_vSrcRTRect.zw))) - (PER_BATCH.g_vSrcRTSize.zw * 0.5);
    return out;
}

