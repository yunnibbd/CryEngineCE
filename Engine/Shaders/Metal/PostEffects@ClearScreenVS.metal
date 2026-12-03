#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct ClearScreenVS_out
{
    float4 gl_Position [[position]];
};

struct ClearScreenVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex ClearScreenVS_out ClearScreenVS(ClearScreenVS_in in [[stage_in]])
{
    ClearScreenVS_out out = {};
    float2 _21 = (in.in_var_POSITION.xy * float2(2.0, -2.0)) - float2(1.0, -1.0);
    out.gl_Position = float4(_21.x, _21.y, in.in_var_POSITION.z, in.in_var_POSITION.w);
    return out;
}

