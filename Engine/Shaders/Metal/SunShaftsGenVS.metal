#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct SunShaftsGenVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

vertex SunShaftsGenVS_out SunShaftsGenVS(uint gl_VertexIndex [[vertex_id]])
{
    SunShaftsGenVS_out out = {};
    float _28 = float((gl_VertexIndex << 1u) & 2u);
    bool _30 = gl_VertexIndex == 0u;
    out.gl_Position = float4(float2(_28 * 2.0, _30 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = float2(_28, _30 ? 2.0 : 0.0);
    return out;
}

