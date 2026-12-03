#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float outlineWidth;
    float4 ScrSize;
};

struct SelectionSilhouetteVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

vertex SelectionSilhouetteVS_out SelectionSilhouetteVS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    SelectionSilhouetteVS_out out = {};
    float _44 = float((gl_VertexIndex << 1u) & 2u);
    bool _46 = gl_VertexIndex == 0u;
    float2 _54 = float2(_44, _46 ? 2.0 : 0.0);
    float2 _61 = _54 + ((float2(0.0, -1.0) * PER_BATCH.outlineWidth) * PER_BATCH.ScrSize.zw);
    float2 _64 = _54 + ((float2(0.0, 1.0) * PER_BATCH.outlineWidth) * PER_BATCH.ScrSize.zw);
    float2 _68 = _54 + ((float2(-1.0, 0.0) * PER_BATCH.outlineWidth) * PER_BATCH.ScrSize.zw);
    float2 _71 = _54 + ((float2(1.0, 0.0) * PER_BATCH.outlineWidth) * PER_BATCH.ScrSize.zw);
    out.gl_Position = float4(float2(_44 * 2.0, _46 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = float4(_54.x, _54.y, float4(0.0).z, float4(0.0).w);
    out.out_var_TEXCOORD1 = float4(_61.x, _61.y, _64.x, _64.y);
    out.out_var_TEXCOORD2 = float4(_68.x, _68.y, _71.x, _71.y);
    return out;
}

