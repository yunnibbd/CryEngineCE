#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

constant float4 _22 = {};

struct MeshBakerDilate_VS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct MeshBakerDilate_VS_in
{
    float3 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex MeshBakerDilate_VS_out MeshBakerDilate_VS(MeshBakerDilate_VS_in in [[stage_in]])
{
    MeshBakerDilate_VS_out out = {};
    float2 _28 = (in.in_var_POSITION.xy * float2(2.0, -2.0)) + float2(-1.0, 1.0);
    float4 _29 = float4(_28.x, _28.y, _22.z, _22.w);
    _29.z = in.in_var_POSITION.z;
    _29.w = 1.0;
    out.gl_Position = _29;
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    return out;
}

