#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct MeshBakerFixGamma_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct MeshBakerFixGamma_PS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment MeshBakerFixGamma_PS_out MeshBakerFixGamma_PS(MeshBakerFixGamma_PS_in in [[stage_in]], texture2d<float> SrcTexture [[texture(0)]], sampler SrcSampler [[sampler(0)]])
{
    MeshBakerFixGamma_PS_out out = {};
    out.out_var_SV_Target0 = SrcTexture.sample(SrcSampler, in.in_var_TEXCOORD0);
    return out;
}

