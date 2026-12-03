#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct WaterRipplesHitVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct WaterRipplesHitVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex WaterRipplesHitVS_out WaterRipplesHitVS(WaterRipplesHitVS_in in [[stage_in]])
{
    WaterRipplesHitVS_out out = {};
    float4 _28 = float4(in.in_var_TEXCOORD0.x, in.in_var_TEXCOORD0.y, float4(0.0).z, float4(0.0).w);
    _28.z = in.in_var_POSITION.z;
    out.gl_Position = float4((2.0 * in.in_var_POSITION.x) - 1.0, ((-2.0) * in.in_var_POSITION.y) + 1.0, 1.0, 1.0);
    out.out_var_TEXCOORD0 = _28;
    return out;
}

