#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PB_psOffsets[16];
};

struct GaussAlphaBlurVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float2 out_var_TEXCOORD1 [[user(locn1)]];
    float2 out_var_TEXCOORD2 [[user(locn2)]];
    float2 out_var_TEXCOORD3 [[user(locn3)]];
    float2 out_var_TEXCOORD4 [[user(locn4)]];
    float2 out_var_TEXCOORD5 [[user(locn5)]];
    float2 out_var_TEXCOORD6 [[user(locn6)]];
    float2 out_var_TEXCOORD7 [[user(locn7)]];
    float4 gl_Position [[position]];
};

vertex GaussAlphaBlurVS_out GaussAlphaBlurVS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    GaussAlphaBlurVS_out out = {};
    float _50 = float((gl_VertexIndex << 1u) & 2u);
    bool _52 = gl_VertexIndex == 0u;
    float2 _60 = float2(_50, _52 ? 2.0 : 0.0);
    float2 _64 = _60 + PER_BATCH.PB_psOffsets[0].xy;
    out.gl_Position = float4(float2(_50 * 2.0, _52 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = float4(_64.x, _64.y, _60.x, _60.y);
    out.out_var_TEXCOORD1 = _60 + PER_BATCH.PB_psOffsets[1].xy;
    out.out_var_TEXCOORD2 = _60 + PER_BATCH.PB_psOffsets[2].xy;
    out.out_var_TEXCOORD3 = _60 + PER_BATCH.PB_psOffsets[3].xy;
    out.out_var_TEXCOORD4 = _60 + PER_BATCH.PB_psOffsets[4].xy;
    out.out_var_TEXCOORD5 = _60 + PER_BATCH.PB_psOffsets[5].xy;
    out.out_var_TEXCOORD6 = _60 + PER_BATCH.PB_psOffsets[6].xy;
    out.out_var_TEXCOORD7 = _60 + PER_BATCH.PB_psOffsets[7].xy;
    return out;
}

