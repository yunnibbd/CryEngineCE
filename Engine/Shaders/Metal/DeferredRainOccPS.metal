#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct DeferredRainOccPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct DeferredRainOccPS_in
{
    float in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DeferredRainOccPS_out DeferredRainOccPS(DeferredRainOccPS_in in [[stage_in]])
{
    DeferredRainOccPS_out out = {};
    float out_var_SV_Target = {};
    out_var_SV_Target = in.in_var_TEXCOORD0;
    out.out_var_SV_Target.x = out_var_SV_Target;
    return out;
}

