#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct Common_ZPrePassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment void Common_ZPrePassPS(Common_ZPrePassPS_in in [[stage_in]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - in.in_var_TEXCOORD0.w) < 0.0)
    {
        discard_fragment();
    }
}

