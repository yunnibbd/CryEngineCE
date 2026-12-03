#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct OcclCheckVS_out
{
    float4 out_var_POSITION [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct OcclCheckVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex OcclCheckVS_out OcclCheckVS(OcclCheckVS_in in [[stage_in]])
{
    OcclCheckVS_out out = {};
    float4 _15 = in.in_var_POSITION;
    float4 _18 = _15;
    _18.y = 1.0 - _15.y;
    out.out_var_POSITION = float4((_18.xy * 2.0) - float2(1.0), _15.z, 1.0);
    return out;
}

