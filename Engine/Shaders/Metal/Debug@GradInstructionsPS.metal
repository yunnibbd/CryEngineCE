#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct GradInstructionsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct GradInstructionsPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment GradInstructionsPS_out GradInstructionsPS(GradInstructionsPS_in in [[stage_in]], texture2d<float> texPaletteMap [[texture(0)]], sampler smpPaletteMap [[sampler(0)]])
{
    GradInstructionsPS_out out = {};
    out.out_var_SV_Target0 = texPaletteMap.sample(smpPaletteMap, float2(0.25, in.in_var_TEXCOORD0.y));
    return out;
}

