#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float2 ScreenSize;
};

struct CheckerboardPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct CheckerboardPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment CheckerboardPS_out CheckerboardPS(CheckerboardPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> StereoL [[texture(0)]], texture2d<float> StereoR [[texture(1)]], texture2d<float> QuadLayer0 [[texture(2)]], sampler StereoClampSamplerState [[sampler(0)]])
{
    CheckerboardPS_out out = {};
    float4 _46 = QuadLayer0.sample(StereoClampSamplerState, in.in_var_TEXCOORD0.xy);
    out.out_var_SV_Target = mix(select(StereoR.sample(StereoClampSamplerState, in.in_var_TEXCOORD0.xy), StereoL.sample(StereoClampSamplerState, in.in_var_TEXCOORD0.xy), bool4(((int(in.in_var_TEXCOORD0.y * PER_BATCH.ScreenSize.y) + int(in.in_var_TEXCOORD0.x * PER_BATCH.ScreenSize.x)) - 2 * ((int(in.in_var_TEXCOORD0.y * PER_BATCH.ScreenSize.y) + int(in.in_var_TEXCOORD0.x * PER_BATCH.ScreenSize.x)) / 2)) == 0)), _46, float4(_46.w));
    return out;
}

