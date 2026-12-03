#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PB_psOffsets[16];
    float4 ScrSize;
};

struct MaskedGaussBlurBilinearVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float2 out_var_TEXCOORD2 [[user(locn2)]];
    float2 out_var_TEXCOORD3 [[user(locn3)]];
    float2 out_var_TEXCOORD4 [[user(locn4)]];
    float2 out_var_TEXCOORD5 [[user(locn5)]];
    float2 out_var_TEXCOORD6 [[user(locn6)]];
    float2 out_var_TEXCOORD7 [[user(locn7)]];
    float4 gl_Position [[position]];
};

vertex MaskedGaussBlurBilinearVS_out MaskedGaussBlurBilinearVS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    MaskedGaussBlurBilinearVS_out out = {};
    float _54 = float((gl_VertexIndex << 1u) & 2u);
    bool _56 = gl_VertexIndex == 0u;
    float2 _64 = float2(_54, _56 ? 2.0 : 0.0);
    float2 _68 = _64 + PER_BATCH.PB_psOffsets[0].xy;
    float2 _72 = _64 + PER_BATCH.PB_psOffsets[1].xy;
    float2 _107 = ((_64 - float2(0.5)) * float2(0.75 * (PER_BATCH.ScrSize.x / PER_BATCH.ScrSize.y), 1.0)) + float2(0.5);
    out.gl_Position = float4(float2(_54 * 2.0, _56 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = float4(_68.x, _68.y, _64.y, _64.x);
    out.out_var_TEXCOORD1 = float4(_72.x, _72.y, _107.y, _107.x);
    out.out_var_TEXCOORD2 = _64 + PER_BATCH.PB_psOffsets[2].xy;
    out.out_var_TEXCOORD3 = _64 + PER_BATCH.PB_psOffsets[3].xy;
    out.out_var_TEXCOORD4 = _64 + PER_BATCH.PB_psOffsets[4].xy;
    out.out_var_TEXCOORD5 = _64 + PER_BATCH.PB_psOffsets[5].xy;
    out.out_var_TEXCOORD6 = _64 + PER_BATCH.PB_psOffsets[6].xy;
    out.out_var_TEXCOORD7 = _64 + PER_BATCH.PB_psOffsets[7].xy;
    return out;
}

