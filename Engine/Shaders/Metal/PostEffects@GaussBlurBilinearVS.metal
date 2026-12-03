#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PB_psOffsets[16];
};

struct GaussBlurBilinearVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 gl_Position [[position]];
};

vertex GaussBlurBilinearVS_out GaussBlurBilinearVS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    GaussBlurBilinearVS_out out = {};
    float _47 = float((gl_VertexIndex << 1u) & 2u);
    bool _49 = gl_VertexIndex == 0u;
    float2 _57 = float2(_47, _49 ? 2.0 : 0.0);
    float2 _61 = _57 + PER_BATCH.PB_psOffsets[0].xy;
    float2 _65 = _57 + PER_BATCH.PB_psOffsets[1].xy;
    float2 _70 = _57 + PER_BATCH.PB_psOffsets[2].xy;
    float2 _74 = _57 + PER_BATCH.PB_psOffsets[3].xy;
    float2 _79 = _57 + PER_BATCH.PB_psOffsets[4].xy;
    float2 _83 = _57 + PER_BATCH.PB_psOffsets[5].xy;
    float2 _88 = _57 + PER_BATCH.PB_psOffsets[6].xy;
    float2 _92 = _57 + PER_BATCH.PB_psOffsets[7].xy;
    out.gl_Position = float4(float2(_47 * 2.0, _49 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = float4(_61.x, _61.y, _65.x, _65.y);
    out.out_var_TEXCOORD1 = float4(_70.x, _70.y, _74.x, _74.y);
    out.out_var_TEXCOORD2 = float4(_79.x, _79.y, _83.x, _83.y);
    out.out_var_TEXCOORD3 = float4(_88.x, _88.y, _92.x, _92.y);
    out.out_var_TEXCOORD4 = float4(_57.x, _57.y, float4(0.0).z, float4(0.0).w);
    return out;
}

