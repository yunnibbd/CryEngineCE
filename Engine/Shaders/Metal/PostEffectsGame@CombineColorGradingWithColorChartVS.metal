#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct CombineColorGradingWithColorChartVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float3 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct CombineColorGradingWithColorChartVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
};

vertex CombineColorGradingWithColorChartVS_out CombineColorGradingWithColorChartVS(CombineColorGradingWithColorChartVS_in in [[stage_in]])
{
    CombineColorGradingWithColorChartVS_out out = {};
    float3 _38 = float3(in.in_var_COLOR.zyx);
    float2 _41 = (in.in_var_POSITION.xy * float2(2.0, -2.0)) - float2(1.0, -1.0);
    float2 _45 = (_38.xy * float2(1.06666672229766845703125)) - float2(0.0333333350718021392822265625);
    out.gl_Position = float4(_41.x, _41.y, float2(0.0, 1.0).x, float2(0.0, 1.0).y);
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    out.out_var_TEXCOORD1 = float3(_45.x, _45.y, _38.z);
    return out;
}

