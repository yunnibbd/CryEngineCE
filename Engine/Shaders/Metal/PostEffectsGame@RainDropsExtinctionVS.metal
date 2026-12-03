#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vRainNormalMapParams;
    float4 ScrSize;
};

struct RainDropsExtinctionVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float2 out_var_TEXCOORD1 [[user(locn1)]];
    float2 out_var_TEXCOORD2 [[user(locn2)]];
    float2 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

vertex RainDropsExtinctionVS_out RainDropsExtinctionVS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    RainDropsExtinctionVS_out out = {};
    float _38 = float((gl_VertexIndex << 1u) & 2u);
    bool _40 = gl_VertexIndex == 0u;
    float2 _48 = float2(_38, _40 ? 2.0 : 0.0);
    float2 _57 = (PER_BATCH.vRainNormalMapParams.xw - PER_BATCH.vRainNormalMapParams.yz) / PER_BATCH.ScrSize.xy;
    float2 _62 = (PER_BATCH.vRainNormalMapParams.wx - PER_BATCH.vRainNormalMapParams.yz) / PER_BATCH.ScrSize.xy;
    out.gl_Position = float4(float2(_38 * 2.0, _40 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = _48 + _57;
    out.out_var_TEXCOORD1 = _48 - _57;
    out.out_var_TEXCOORD2 = _48 + _62;
    out.out_var_TEXCOORD3 = _48 - _62;
    return out;
}

