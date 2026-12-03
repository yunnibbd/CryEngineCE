#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 ScrSize;
};

struct RainDropsFinalVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float2 out_var_TEXCOORD1 [[user(locn1)]];
    float2 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

vertex RainDropsFinalVS_out RainDropsFinalVS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    RainDropsFinalVS_out out = {};
    float _39 = float((gl_VertexIndex << 1u) & 2u);
    bool _41 = gl_VertexIndex == 0u;
    float2 _49 = float2(_39, _41 ? 2.0 : 0.0);
    out.gl_Position = float4(float2(_39 * 2.0, _41 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = _49;
    out.out_var_TEXCOORD1 = _49 + ((float2(1.0, 0.0) * PER_BATCH.ScrSize.zw) * 4.0);
    out.out_var_TEXCOORD2 = _49 + ((float2(0.0, 1.0) * PER_BATCH.ScrSize.zw) * 4.0);
    return out;
}

