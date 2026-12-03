#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 g_vQuadPosParams;
    float4 g_vQuadParams;
};

struct FsQuadVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct FsQuadVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex FsQuadVS_out FsQuadVS(FsQuadVS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]])
{
    FsQuadVS_out out = {};
    float2 _43 = select(PER_BATCH.g_vQuadPosParams.xy, PER_BATCH.g_vQuadPosParams.zw, in.in_var_POSITION.xy != float2(0.0));
    float4 _44 = float4(_43.x, _43.y, in.in_var_POSITION.z, in.in_var_POSITION.w);
    _44.z = PER_BATCH.g_vQuadParams.z;
    float2 _50 = (_44.xy * float2(2.0, -2.0)) - float2(1.0, -1.0);
    out.gl_Position = float4(_50.x, _50.y, _44.z, _44.w);
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0.x, in.in_var_TEXCOORD0.y, float4(0.0).z, float4(0.0).w);
    return out;
}

