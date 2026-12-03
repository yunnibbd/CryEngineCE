#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct BaseWPOSVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct BaseWPOSVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float3 in_var_TEXCOORD1 [[attribute(2)]];
};

vertex BaseWPOSVS_out BaseWPOSVS(BaseWPOSVS_in in [[stage_in]])
{
    BaseWPOSVS_out out = {};
    float2 _31 = (in.in_var_POSITION.xy * float2(2.0, -2.0)) - float2(1.0, -1.0);
    out.gl_Position = float4(_31.x, _31.y, in.in_var_POSITION.z, in.in_var_POSITION.w);
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0.x, in.in_var_TEXCOORD0.y, float4(0.0).z, float4(0.0).w);
    out.out_var_TEXCOORD1 = float4(in.in_var_TEXCOORD1.x, in.in_var_TEXCOORD1.y, in.in_var_TEXCOORD1.z, float4(0.0).w);
    return out;
}

