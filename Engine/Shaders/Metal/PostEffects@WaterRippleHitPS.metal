#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct WaterRippleHitPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct WaterRippleHitPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment WaterRippleHitPS_out WaterRippleHitPS(WaterRippleHitPS_in in [[stage_in]])
{
    WaterRippleHitPS_out out = {};
    float2 _20 = (in.in_var_TEXCOORD0.xy * 2.0) - float2(1.0);
    out.out_var_SV_Target0 = float4(sqrt(fast::clamp(1.0 - dot(_20, _20), 0.0, 1.0)) * in.in_var_TEXCOORD0.z);
    return out;
}

