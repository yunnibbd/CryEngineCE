#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 texToTexParams0;
    float4 texToTexParams1;
    float4 texToTexParams3;
    float4 texToTexParams2;
};

struct BlurDirectionalPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct BlurDirectionalPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment BlurDirectionalPS_out BlurDirectionalPS(BlurDirectionalPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> GaussB_Source [[texture(0)]], sampler GaussB_Sampler [[sampler(0)]])
{
    BlurDirectionalPS_out out = {};
    float4 _134 = (((((((float4(GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams0.xy)).xyz, 1.0) + float4(GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams0.zw)).xyz, 1.0)) + float4(GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams1.xy)).xyz, 1.0)) + float4(GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams1.zw)).xyz, 1.0)) + float4(GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD0.xy).xyz, 1.0)) + float4(GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams2.xy)).xyz, 1.0)) + float4(GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams2.zw)).xyz, 1.0)) + float4(GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams3.xy)).xyz, 1.0)) + float4(GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.texToTexParams3.zw)).xyz, 1.0);
    out.out_var_SV_Target0 = _134 / float4(_134.w);
    return out;
}

