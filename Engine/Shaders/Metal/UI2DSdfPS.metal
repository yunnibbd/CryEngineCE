#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 UI_SoftClipSoftness;
    float4 UI_SoftClipRectangle;
};

struct UI2DSdfPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct UI2DSdfPS_in
{
    float4 in_var_COLOR0 [[user(locn0)]];
    float2 in_var_TEXCOORD0 [[user(locn1)]];
};

fragment UI2DSdfPS_out UI2DSdfPS(UI2DSdfPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> Texture0 [[texture(0)]], sampler Texture0Sampler [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    UI2DSdfPS_out out = {};
    float4 _72 = mix(float4(1.0), fast::clamp(float4(gl_FragCoord.x - PER_BATCH.UI_SoftClipRectangle.x, gl_FragCoord.y - PER_BATCH.UI_SoftClipRectangle.y, PER_BATCH.UI_SoftClipRectangle.z - gl_FragCoord.x, PER_BATCH.UI_SoftClipRectangle.w - gl_FragCoord.y) / precise::max(PER_BATCH.UI_SoftClipSoftness, float4(9.9999997473787516355514526367188e-05)), float4(0.0), float4(1.0)), step(float4(9.9999997473787516355514526367188e-05), PER_BATCH.UI_SoftClipSoftness));
    out.out_var_SV_Target0 = (in.in_var_COLOR0 * smoothstep(0.449999988079071044921875, 0.550000011920928955078125, Texture0.sample(Texture0Sampler, in.in_var_TEXCOORD0).w)) * precise::min(precise::min(_72.x, _72.y), precise::min(_72.z, _72.w));
    return out;
}

