#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct EmulationPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct EmulationPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment EmulationPS_out EmulationPS(EmulationPS_in in [[stage_in]], texture2d<float> StereoL [[texture(0)]], sampler StereoClampSamplerState [[sampler(0)]])
{
    EmulationPS_out out = {};
    out.out_var_SV_Target = StereoL.sample(StereoClampSamplerState, in.in_var_TEXCOORD0.xy);
    return out;
}

