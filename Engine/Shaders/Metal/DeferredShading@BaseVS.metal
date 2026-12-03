#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 ScrSize;
};

struct BaseVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

vertex BaseVS_out BaseVS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    BaseVS_out out = {};
    float _37 = float((gl_VertexIndex << 1u) & 2u);
    bool _39 = gl_VertexIndex == 0u;
    float2 _47 = float2(_37, _39 ? 2.0 : 0.0);
    float2 _57 = ((_47 - float2(0.5)) * float2(0.75 * (PER_BATCH.ScrSize.x / PER_BATCH.ScrSize.y), 1.0)) + float2(0.5);
    out.gl_Position = float4(float2(_37 * 2.0, _39 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = float4(_47.x, _47.y, _57.y, _57.x);
    return out;
}

