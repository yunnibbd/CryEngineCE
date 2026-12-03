#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float2 LayerSize;
    float4 LayerBlendAmount;
};

struct MergeColorChartsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct MergeColorChartsPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment MergeColorChartsPS_out MergeColorChartsPS(MergeColorChartsPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> layer0Tex [[texture(0)]])
{
    MergeColorChartsPS_out out = {};
    float2 _33 = in.in_var_TEXCOORD0 * PER_BATCH.LayerSize;
    int3 _39 = int3(uint3(uint(_33.x), uint(_33.y), 0u));
    out.out_var_SV_Target0 = float4(layer0Tex.read(uint2(_39.xy), _39.z).xyz * PER_BATCH.LayerBlendAmount.x, 1.0);
    return out;
}

