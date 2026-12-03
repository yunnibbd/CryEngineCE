#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 HDRParams0;
};

struct HDRBloomGaussianPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct HDRBloomGaussianPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment HDRBloomGaussianPS_out HDRBloomGaussianPS(HDRBloomGaussianPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> HDRBloom_Temp [[texture(0)]], texture2d<float> HDRBloom_Temp2 [[texture(1)]], sampler HDRCalc_BloomSampler [[sampler(0)]])
{
    HDRBloomGaussianPS_out out = {};
    float2 _47 = in.in_var_TEXCOORD0.xy - (PER_BATCH.HDRParams0.xy * 7.0);
    float2 _54 = _47 + PER_BATCH.HDRParams0.xy;
    float2 _62 = _54 + PER_BATCH.HDRParams0.xy;
    float2 _70 = _62 + PER_BATCH.HDRParams0.xy;
    float2 _78 = _70 + PER_BATCH.HDRParams0.xy;
    float2 _86 = _78 + PER_BATCH.HDRParams0.xy;
    float2 _94 = _86 + PER_BATCH.HDRParams0.xy;
    float2 _102 = _94 + PER_BATCH.HDRParams0.xy;
    float2 _110 = _102 + PER_BATCH.HDRParams0.xy;
    float2 _118 = _110 + PER_BATCH.HDRParams0.xy;
    float2 _126 = _118 + PER_BATCH.HDRParams0.xy;
    float2 _134 = _126 + PER_BATCH.HDRParams0.xy;
    float2 _142 = _134 + PER_BATCH.HDRParams0.xy;
    float2 _150 = _142 + PER_BATCH.HDRParams0.xy;
    float3 _165 = ((((((((((((((HDRBloom_Temp.sample(HDRCalc_BloomSampler, _47).xyz * 0.000583733315579593181610107421875) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _54).xyz * 0.0031132441945374011993408203125)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _62).xyz * 0.011674665845930576324462890625)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _70).xyz * 0.0326890647411346435546875)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _78).xyz * 0.07082630693912506103515625)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _86).xyz * 0.12141652405261993408203125)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _94).xyz * 0.16694772243499755859375)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _102).xyz * 0.185497462749481201171875)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _110).xyz * 0.16694772243499755859375)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _118).xyz * 0.12141652405261993408203125)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _126).xyz * 0.07082630693912506103515625)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _134).xyz * 0.0326890647411346435546875)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _142).xyz * 0.011674665845930576324462890625)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _150).xyz * 0.0031132441945374011993408203125)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, (_150 + PER_BATCH.HDRParams0.xy)).xyz * 0.000583733315579593181610107421875);
    out.out_var_SV_Target = float4(((HDRBloom_Temp2.sample(HDRCalc_BloomSampler, in.in_var_TEXCOORD0.xy).xyz * 0.0174000002443790435791015625) + (_165 * 0.1920000016689300537109375)) * float3(4.775549411773681640625), 1.0);
    return out;
}

