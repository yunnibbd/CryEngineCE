#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_cbWaterRipples
{
    float4 params;
};

struct type_CBWaterRipples
{
    anon_cbWaterRipples cbWaterRipples;
};

struct WaterRipplesPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct WaterRipplesPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment WaterRipplesPS_out WaterRipplesPS(WaterRipplesPS_in in [[stage_in]], constant type_CBWaterRipples& CBWaterRipples [[buffer(0)]], texture2d<float> WaterRipplesTexture [[texture(0)]], sampler WaterRipplesSState [[sampler(0)]])
{
    WaterRipplesPS_out out = {};
    out.out_var_SV_Target0 = WaterRipplesTexture.sample(WaterRipplesSState, (in.in_var_TEXCOORD0.xy + CBWaterRipples.cbWaterRipples.params.xy));
    return out;
}

