#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct RainDropsGenPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct RainDropsGenPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment RainDropsGenPS_out RainDropsGenPS(RainDropsGenPS_in in [[stage_in]])
{
    RainDropsGenPS_out out = {};
    out.out_var_SV_Target0 = float4(1.0 - fast::clamp(powr(length(float2(cos((in.in_var_TEXCOORD0.x * 2.0) + 0.5707499980926513671875), sin((in.in_var_TEXCOORD0.y * 2.0) - 1.0)) * float2(1.5, 1.0)), 8.0), 0.0, 1.0));
    return out;
}

