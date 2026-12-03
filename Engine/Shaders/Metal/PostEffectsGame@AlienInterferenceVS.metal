#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct AlienInterferenceVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float2 out_var_TEXCOORD1 [[user(locn1)]];
    float2 out_var_TEXCOORD2 [[user(locn2)]];
    float2 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

vertex AlienInterferenceVS_out AlienInterferenceVS(uint gl_VertexIndex [[vertex_id]])
{
    AlienInterferenceVS_out out = {};
    float _32 = float((gl_VertexIndex << 1u) & 2u);
    bool _34 = gl_VertexIndex == 0u;
    out.gl_Position = float4(float2(_32 * 2.0, _34 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = float2(_32, _34 ? 2.0 : 0.0);
    out.out_var_TEXCOORD1 = float2(0.0);
    out.out_var_TEXCOORD2 = float2(0.0);
    out.out_var_TEXCOORD3 = float2(0.0);
    return out;
}

