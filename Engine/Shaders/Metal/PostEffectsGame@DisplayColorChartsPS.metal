#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct DisplayColorChartsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DisplayColorChartsPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DisplayColorChartsPS_out DisplayColorChartsPS(DisplayColorChartsPS_in in [[stage_in]], texture2d<float> texDispChart [[texture(0)]], sampler ssDispChart [[sampler(0)]])
{
    DisplayColorChartsPS_out out = {};
    out.out_var_SV_Target0 = float4(texDispChart.sample(ssDispChart, in.in_var_TEXCOORD0).xyz, 1.0);
    return out;
}

