#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vDofParamsFocus1;
};

struct TileMinCoCVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_TEXCOORD5 [[user(locn5)]];
    float4 out_var_TEXCOORD6 [[user(locn6)]];
    float4 gl_Position [[position]];
};

vertex TileMinCoCVS_out TileMinCoCVS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    TileMinCoCVS_out out = {};
    float _44 = float((gl_VertexIndex << 1u) & 2u);
    bool _46 = gl_VertexIndex == 0u;
    float4 _55 = float2(_44, _46 ? 2.0 : 0.0).xyxy;
    out.gl_Position = float4(float2(_44 * 2.0, _46 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = _55 + (float4(-1.0, 0.0, 1.0, 0.0) * PER_BATCH.vDofParamsFocus1.zwzw);
    out.out_var_TEXCOORD1 = _55 + (float4(0.0, -1.0, 0.0, 1.0) * PER_BATCH.vDofParamsFocus1.zwzw);
    out.out_var_TEXCOORD2 = _55 + (float4(-1.0, -1.0, 1.0, 1.0) * PER_BATCH.vDofParamsFocus1.zwzw);
    out.out_var_TEXCOORD3 = _55 + (float4(-1.0, 1.0, 1.0, -1.0) * PER_BATCH.vDofParamsFocus1.zwzw);
    out.out_var_TEXCOORD4 = float4(0.0);
    out.out_var_TEXCOORD5 = float4(0.0);
    out.out_var_TEXCOORD6 = float4(0.0);
    return out;
}

