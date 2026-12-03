#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct UpscaleMultiResPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct UpscaleMultiResPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment UpscaleMultiResPS_out UpscaleMultiResPS(UpscaleMultiResPS_in in [[stage_in]], texture2d<float> MultiResOutput [[texture(0)]], sampler SampStateLinear [[sampler(0)]])
{
    UpscaleMultiResPS_out out = {};
    out.out_var_SV_Target0 = MultiResOutput.sample(SampStateLinear, in.in_var_TEXCOORD0);
    return out;
}

