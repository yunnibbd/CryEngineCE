#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 ColorGradingParams3;
    float4 ColorGradingParams2;
    float4 ColorGradingParams4;
    float4 mColorGradingMatrix[3];
    float4 ColorGradingParams0;
    float4 ColorGradingParams1;
};

struct CombineColorGradingWithColorChartPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct CombineColorGradingWithColorChartPS_in
{
    float3 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment CombineColorGradingWithColorChartPS_out CombineColorGradingWithColorChartPS(CombineColorGradingWithColorChartPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> mergedChartTex [[texture(0)]], sampler mergedChartSampler [[sampler(0)]])
{
    CombineColorGradingWithColorChartPS_out out = {};
    float4 _48 = float4(in.in_var_TEXCOORD1, 1.0);
    float3 _64 = (fast::clamp(float3(dot(_48, PER_BATCH.mColorGradingMatrix[0]), dot(_48, PER_BATCH.mColorGradingMatrix[1]), dot(_48, PER_BATCH.mColorGradingMatrix[2])).xyz, float3(0.0), float3(1.0)) * float3(0.9375)) + float3(0.03125, 0.03125, 0.0);
    float _66 = _64.z * 16.0;
    float _67 = fract(_66);
    float _71 = (_64.x + (_66 - _67)) * 0.0625;
    float3 _72 = _64;
    _72.x = _71;
    float3 _79 = float3(mergedChartTex.sample(mergedChartSampler, _72.xy).xyz);
    float3 _81 = _72;
    _81.x = _71 + 0.0625;
    float3 _91 = _79 + ((float3(mergedChartTex.sample(mergedChartSampler, _81.xy).xyz) - _79) * _67);
    out.out_var_SV_Target0 = float4(_91.x, _91.y, _91.z, _48.w);
    return out;
}

