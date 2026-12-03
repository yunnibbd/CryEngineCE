#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 ScrSize;
};

struct Downsample4x4_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Downsample4x4_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment Downsample4x4_PS_out Downsample4x4_PS(Downsample4x4_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> Down4x4_Tex [[texture(0)]], sampler Down4x4_SState [[sampler(0)]])
{
    Downsample4x4_PS_out out = {};
    out.out_var_SV_Target0 = float4(((((Down4x4_Tex.sample(Down4x4_SState, in.in_var_TEXCOORD0.xy) + Down4x4_Tex.sample(Down4x4_SState, (in.in_var_TEXCOORD0.xy + (float2(0.959999978542327880859375, 0.25) * PER_BATCH.ScrSize.zw)))) + Down4x4_Tex.sample(Down4x4_SState, (in.in_var_TEXCOORD0.xy + (float2(-0.25, 0.959999978542327880859375) * PER_BATCH.ScrSize.zw)))) + Down4x4_Tex.sample(Down4x4_SState, (in.in_var_TEXCOORD0.xy + (float2(-0.959999978542327880859375, -0.25) * PER_BATCH.ScrSize.zw)))) + Down4x4_Tex.sample(Down4x4_SState, (in.in_var_TEXCOORD0.xy + (float2(0.25, -0.959999978542327880859375) * PER_BATCH.ScrSize.zw)))).xyz * 0.20000000298023223876953125, 0.0);
    return out;
}

