#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct StereoNearMaskVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct StereoNearMaskVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex StereoNearMaskVS_out StereoNearMaskVS(StereoNearMaskVS_in in [[stage_in]], uint gl_VertexIndex [[vertex_id]])
{
    StereoNearMaskVS_out out = {};
    float _31 = float((gl_VertexIndex << 1u) & 2u);
    bool _33 = gl_VertexIndex == 0u;
    float4 _39 = float4(float2(_31 * 2.0, _33 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    float2 _41 = float2(_31, _33 ? 2.0 : 0.0);
    _39.z = in.in_var_POSITION.z;
    out.gl_Position = _39;
    out.out_var_TEXCOORD0 = float4(_41.x, _41.y, float4(0.0).z, float4(0.0).w);
    return out;
}

