#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct ShowInstructionsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct ShowInstructionsPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment ShowInstructionsPS_out ShowInstructionsPS(ShowInstructionsPS_in in [[stage_in]], texture2d<float> texBaseMap [[texture(0)]], texture2d<float> texPaletteMap [[texture(1)]], sampler smpBaseMap [[sampler(0)]], sampler smpPaletteMap [[sampler(1)]])
{
    ShowInstructionsPS_out out = {};
    out.out_var_SV_Target0 = texPaletteMap.sample(smpPaletteMap, float2(0.25, texBaseMap.sample(smpBaseMap, in.in_var_TEXCOORD0).x));
    return out;
}

