#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

constant float4 _45 = {};

struct WaterRipplesPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct WaterRipplesPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment WaterRipplesPS_out WaterRipplesPS(WaterRipplesPS_in in [[stage_in]], texture2d<float> WaterRipplesTexture [[texture(0)]], sampler WaterRipplesSState [[sampler(0)]])
{
    WaterRipplesPS_out out = {};
    float4 _52 = WaterRipplesTexture.sample(WaterRipplesSState, in.in_var_TEXCOORD0.xy);
    float _81 = _52.z;
    float4 _88;
    _88.z = ((1.99500000476837158203125 * _81) - (0.99500000476837158203125 * _52.w)) + (((((WaterRipplesTexture.sample(WaterRipplesSState, (in.in_var_TEXCOORD0.xy + float2(-0.00390625, 0.0))).z + WaterRipplesTexture.sample(WaterRipplesSState, (in.in_var_TEXCOORD0.xy + float2(0.00390625, 0.0))).z) + WaterRipplesTexture.sample(WaterRipplesSState, (in.in_var_TEXCOORD0.xy + float2(0.0, -0.00390625))).z) + WaterRipplesTexture.sample(WaterRipplesSState, (in.in_var_TEXCOORD0.xy + float2(0.0, 0.00390625))).z) * 0.25) - _81);
    _88.w = _81;
    float4 _94 = WaterRipplesTexture.sample(WaterRipplesSState, (in.in_var_TEXCOORD0.xy + float2(0.001953125)));
    float _105 = _94.w;
    float3 _113 = fast::normalize(float3(-(_105 - WaterRipplesTexture.sample(WaterRipplesSState, (in.in_var_TEXCOORD0.xy + float2(0.005859375, 0.001953125))).w), -(_105 - WaterRipplesTexture.sample(WaterRipplesSState, (in.in_var_TEXCOORD0.xy + float2(0.001953125, 0.005859375))).w), 0.0500000007450580596923828125));
    out.out_var_SV_Target0 = select(select(select(select(float4(_113.x, _113.y, _88.z, _88.w), float4(0.0), bool4(in.in_var_TEXCOORD0.x < 0.0078125)), float4(0.0), bool4(in.in_var_TEXCOORD0.y < 0.0078125)), float4(0.0), bool4(in.in_var_TEXCOORD0.x > 0.9921875)), float4(0.0), bool4(in.in_var_TEXCOORD0.y > 0.9921875));
    return out;
}

