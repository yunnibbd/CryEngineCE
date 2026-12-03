#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct UI2DMaskPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct UI2DMaskPS_in
{
    float4 in_var_COLOR0 [[user(locn0)]];
    float2 in_var_TEXCOORD0 [[user(locn1)]];
};

fragment UI2DMaskPS_out UI2DMaskPS(UI2DMaskPS_in in [[stage_in]], texture2d<float> Texture0 [[texture(0)]], sampler Texture0Sampler [[sampler(0)]])
{
    UI2DMaskPS_out out = {};
    float4 _29 = Texture0.sample(Texture0Sampler, in.in_var_TEXCOORD0);
    float4 _30 = _29 * in.in_var_COLOR0;
    if ((_30.w - 0.001000000047497451305389404296875) < 0.0)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = _30;
    return out;
}

