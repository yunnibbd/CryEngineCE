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

fragment HDRBloomGaussianPS_out HDRBloomGaussianPS(HDRBloomGaussianPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> HDRBloom_Temp [[texture(0)]], sampler HDRCalc_BloomSampler [[sampler(0)]])
{
    HDRBloomGaussianPS_out out = {};
    float2 _42 = in.in_var_TEXCOORD0.xy - (PER_BATCH.HDRParams0.xy * 7.0);
    float2 _49 = _42 + PER_BATCH.HDRParams0.xy;
    float2 _57 = _49 + PER_BATCH.HDRParams0.xy;
    float2 _65 = _57 + PER_BATCH.HDRParams0.xy;
    float2 _73 = _65 + PER_BATCH.HDRParams0.xy;
    float2 _81 = _73 + PER_BATCH.HDRParams0.xy;
    float2 _89 = _81 + PER_BATCH.HDRParams0.xy;
    float2 _97 = _89 + PER_BATCH.HDRParams0.xy;
    float2 _105 = _97 + PER_BATCH.HDRParams0.xy;
    float2 _113 = _105 + PER_BATCH.HDRParams0.xy;
    float2 _121 = _113 + PER_BATCH.HDRParams0.xy;
    float2 _129 = _121 + PER_BATCH.HDRParams0.xy;
    float2 _137 = _129 + PER_BATCH.HDRParams0.xy;
    float2 _145 = _137 + PER_BATCH.HDRParams0.xy;
    float3 _160 = ((((((((((((((HDRBloom_Temp.sample(HDRCalc_BloomSampler, _42).xyz * 0.000583733315579593181610107421875) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _49).xyz * 0.0031132441945374011993408203125)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _57).xyz * 0.011674665845930576324462890625)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _65).xyz * 0.0326890647411346435546875)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _73).xyz * 0.07082630693912506103515625)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _81).xyz * 0.12141652405261993408203125)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _89).xyz * 0.16694772243499755859375)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _97).xyz * 0.185497462749481201171875)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _105).xyz * 0.16694772243499755859375)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _113).xyz * 0.12141652405261993408203125)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _121).xyz * 0.07082630693912506103515625)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _129).xyz * 0.0326890647411346435546875)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _137).xyz * 0.011674665845930576324462890625)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, _145).xyz * 0.0031132441945374011993408203125)) + (HDRBloom_Temp.sample(HDRCalc_BloomSampler, (_145 + PER_BATCH.HDRParams0.xy)).xyz * 0.000583733315579593181610107421875);
    out.out_var_SV_Target = float4(_160, 1.0);
    return out;
}

