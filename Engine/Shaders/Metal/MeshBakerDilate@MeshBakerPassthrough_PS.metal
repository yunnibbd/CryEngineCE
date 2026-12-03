#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 TINTCOLOUR;
};

struct MeshBakerPassthrough_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct MeshBakerPassthrough_PS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment MeshBakerPassthrough_PS_out MeshBakerPassthrough_PS(MeshBakerPassthrough_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> SrcTexture [[texture(0)]], sampler SrcSampler [[sampler(0)]])
{
    MeshBakerPassthrough_PS_out out = {};
    out.out_var_SV_Target0 = SrcTexture.sample(SrcSampler, in.in_var_TEXCOORD0) * PER_BATCH.TINTCOLOUR;
    return out;
}

