#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 occlusionParams;
};

struct gatherResultPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct gatherResultPS_in
{
    float3 in_var_TEXCOORD0 [[user(locn1)]];
};

fragment gatherResultPS_out gatherResultPS(gatherResultPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> occTex [[texture(0)]], sampler ssGather [[sampler(0)]])
{
    gatherResultPS_out out = {};
    float2 out_var_SV_Target = {};
    float3 _56 = float3((-0.25) * PER_BATCH.occlusionParams.x, 0.25 * PER_BATCH.occlusionParams.y, 0.0);
    float2 _70 = _56.xz;
    float4 _74 = occTex.sample(ssGather, fast::clamp(in.in_var_TEXCOORD0.xy + _70, float2(0.0), PER_BATCH.occlusionParams.zw));
    float _75 = _74.x;
    float4 _87 = occTex.sample(ssGather, fast::clamp(in.in_var_TEXCOORD0.xy + _56.zx, float2(0.0), PER_BATCH.occlusionParams.zw));
    float _88 = _87.x;
    float4 _99 = occTex.sample(ssGather, fast::clamp(in.in_var_TEXCOORD0.xy + _56.zy, float2(0.0), PER_BATCH.occlusionParams.zw));
    float _100 = _99.x;
    float4 _111 = occTex.sample(ssGather, fast::clamp(in.in_var_TEXCOORD0.xy + _56.yz, float2(0.0), PER_BATCH.occlusionParams.zw));
    float _112 = _111.x;
    float4 _123 = occTex.sample(ssGather, fast::clamp(in.in_var_TEXCOORD0.xy + _56.xx, float2(0.0), PER_BATCH.occlusionParams.zw));
    float _124 = _123.x;
    float4 _135 = occTex.sample(ssGather, fast::clamp(in.in_var_TEXCOORD0.xy + _56.yx, float2(0.0), PER_BATCH.occlusionParams.zw));
    float _136 = _135.x;
    float4 _147 = occTex.sample(ssGather, fast::clamp(in.in_var_TEXCOORD0.xy + _56.yy, float2(0.0), PER_BATCH.occlusionParams.zw));
    float _148 = _147.x;
    float4 _159 = occTex.sample(ssGather, fast::clamp(in.in_var_TEXCOORD0.xy + _56.xy, float2(0.0), PER_BATCH.occlusionParams.zw));
    float _160 = _159.x;
    float2 _166 = fast::normalize((((((((fast::normalize((_70 * 2.0) - float2(1.0)) * _75) + (fast::normalize(float2(0.0, -0.5)) * _88)) + (fast::normalize(float2(0.0, 0.5)) * _100)) + (fast::normalize(float2(0.5, 0.0)) * _112)) + (fast::normalize(float2(-0.5)) * _124)) + (fast::normalize(float2(0.5, -0.5)) * _136)) + (fast::normalize(float2(0.5)) * _148)) + (fast::normalize(float2(-0.5, 0.5)) * _160));
    out_var_SV_Target = float2(((((((((occTex.sample(ssGather, fast::clamp(in.in_var_TEXCOORD0.xy + _56.zz, float2(0.0), PER_BATCH.occlusionParams.zw)).x + _75) + _88) + _100) + _112) + _124) + _136) + _148) + _160) * 0.111111111938953399658203125, (precise::atan2(-_166.y, -_166.x) + 3.1415927410125732421875) * 0.15915493667125701904296875);
    out.out_var_SV_Target.xy = out_var_SV_Target;
    return out;
}

