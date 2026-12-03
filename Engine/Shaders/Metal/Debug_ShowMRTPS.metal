#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct Debug_ShowMRTPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Debug_ShowMRTPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment Debug_ShowMRTPS_out Debug_ShowMRTPS(Debug_ShowMRTPS_in in [[stage_in]], texture2d<float> texBaseMapBA [[texture(0)]], texture2d<float> texBaseMapRG [[texture(1)]], sampler smpBaseMap [[sampler(0)]], sampler smpBaseMapBA [[sampler(1)]])
{
    Debug_ShowMRTPS_out out = {};
    float4 _25 = texBaseMapRG.sample(smpBaseMap, in.in_var_TEXCOORD0);
    float4 _29 = texBaseMapBA.sample(smpBaseMapBA, in.in_var_TEXCOORD0);
    out.out_var_SV_Target0 = float4(_25.x, _25.y, _29.x, _29.y);
    return out;
}

