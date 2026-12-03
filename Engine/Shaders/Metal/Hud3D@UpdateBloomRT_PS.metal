#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct UpdateBloomRT_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct UpdateBloomRT_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment UpdateBloomRT_PS_out UpdateBloomRT_PS(UpdateBloomRT_PS_in in [[stage_in]], texture2d<float> UpBloom_Tex [[texture(0)]], sampler UpBloomSState [[sampler(0)]])
{
    UpdateBloomRT_PS_out out = {};
    out.out_var_SV_Target0 = UpBloom_Tex.sample(UpBloomSState, in.in_var_TEXCOORD0.zw);
    return out;
}

