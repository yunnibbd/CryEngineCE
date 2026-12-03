#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PixelOffset;
};

struct SSDO_Blur_VS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

vertex SSDO_Blur_VS_out SSDO_Blur_VS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    SSDO_Blur_VS_out out = {};
    float _34 = float((gl_VertexIndex << 1u) & 2u);
    bool _36 = gl_VertexIndex == 0u;
    float2 _48 = float2(_34, _36 ? 2.0 : 0.0) + PER_BATCH.PixelOffset.xy;
    float2 _51 = _48.xy * PER_BATCH.PixelOffset.zw;
    out.gl_Position = float4(float2(_34 * 2.0, _36 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = float4(_48.x, _48.y, _51.x, _51.y);
    return out;
}

