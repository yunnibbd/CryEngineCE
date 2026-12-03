#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct NV3DVisionPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct NV3DVisionPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment NV3DVisionPS_out NV3DVisionPS(NV3DVisionPS_in in [[stage_in]], texture2d<float> StereoL [[texture(0)]], sampler StereoClampSamplerState [[sampler(0)]])
{
    NV3DVisionPS_out out = {};
    out.out_var_SV_Target = StereoL.sample(StereoClampSamplerState, in.in_var_TEXCOORD0.xy);
    return out;
}

