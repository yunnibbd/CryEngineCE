#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct Dilate2PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Dilate2PS_in
{
    float3 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment Dilate2PS_out Dilate2PS(Dilate2PS_in in [[stage_in]], texture2d<float> GaussB_Source [[texture(0)]], sampler GaussB_Sampler [[sampler(0)]])
{
    Dilate2PS_out out = {};
    out.out_var_SV_Target0 = GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD0.xy);
    return out;
}

