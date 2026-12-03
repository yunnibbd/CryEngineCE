#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vParams;
};

struct UpscaleImagePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct UpscaleImagePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment UpscaleImagePS_out UpscaleImagePS(UpscaleImagePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> subsampledTex [[texture(0)]], sampler subsampledSS [[sampler(0)]])
{
    UpscaleImagePS_out out = {};
    float2 _37 = (in.in_var_TEXCOORD0.xy * PER_BATCH.vParams.xy) + float2(0.5);
    float2 _38 = floor(_37);
    float2 _39 = _37 - _38;
    out.out_var_SV_Target0 = subsampledTex.sample(subsampledSS, (((_38 + ((_39 * _39) * (float2(3.0) - (_39 * 2.0)))) - float2(0.5)) / PER_BATCH.vParams.xy));
    return out;
}

