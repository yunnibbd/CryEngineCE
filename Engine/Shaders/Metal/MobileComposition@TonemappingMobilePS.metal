#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct TonemappingMobilePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TonemappingMobilePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment TonemappingMobilePS_out TonemappingMobilePS(TonemappingMobilePS_in in [[stage_in]], texture2d<float> texSceneTarget [[texture(0)]], texture2d<float> texVignettingMap [[texture(1)]], sampler ssVignettingMap [[sampler(0)]], sampler ssSceneTarget [[sampler(1)]])
{
    TonemappingMobilePS_out out = {};
    float3 _49 = (texSceneTarget.sample(ssSceneTarget, in.in_var_TEXCOORD0.xy).xyz * 1.0) * texVignettingMap.sample(ssVignettingMap, in.in_var_TEXCOORD0.xy).x;
    float3 _60 = sqrt(fast::clamp((_49 * ((_49 * 2.5099999904632568359375) + float3(0.02999999932944774627685546875))) / ((_49 * ((_49 * 2.4300000667572021484375) + float3(0.589999973773956298828125))) + float3(0.14000000059604644775390625)), float3(0.0), float3(1.0)).xyz);
    out.out_var_SV_Target0 = float4(_60.x, _60.y, _60.z, float4(0.0).w);
    return out;
}

