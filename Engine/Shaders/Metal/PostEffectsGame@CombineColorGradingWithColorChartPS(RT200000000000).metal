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
    float4 _54 = float4(in.in_var_TEXCOORD1, 1.0);
    float3 _80 = ((powr(precise::max(((_54.xyz * 255.0) - float3(PER_BATCH.ColorGradingParams0.x)) / float3(PER_BATCH.ColorGradingParams0.z - PER_BATCH.ColorGradingParams0.x), float3(0.0)), float3(1.0 / PER_BATCH.ColorGradingParams0.y)) * (PER_BATCH.ColorGradingParams1.x - PER_BATCH.ColorGradingParams0.w)) + float3(PER_BATCH.ColorGradingParams0.w)) * float3(0.0039215688593685626983642578125);
    float4 _81 = float4(_80.x, _80.y, _80.z, _54.w);
    float3 _97 = (fast::clamp(float3(dot(_81, PER_BATCH.mColorGradingMatrix[0]), dot(_81, PER_BATCH.mColorGradingMatrix[1]), dot(_81, PER_BATCH.mColorGradingMatrix[2])).xyz, float3(0.0), float3(1.0)) * float3(0.9375)) + float3(0.03125, 0.03125, 0.0);
    float _99 = _97.z * 16.0;
    float _100 = fract(_99);
    float _104 = (_97.x + (_99 - _100)) * 0.0625;
    float3 _105 = _97;
    _105.x = _104;
    float3 _112 = float3(mergedChartTex.sample(mergedChartSampler, _105.xy).xyz);
    float3 _114 = _105;
    _114.x = _104 + 0.0625;
    float3 _124 = _112 + ((float3(mergedChartTex.sample(mergedChartSampler, _114.xy).xyz) - _112) * _100);
    out.out_var_SV_Target0 = float4(_124.x, _124.y, _124.z, _54.w);
    return out;
}

