#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct FlattenDepthPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct FlattenDepthPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment FlattenDepthPS_out FlattenDepthPS(FlattenDepthPS_in in [[stage_in]], texture2d<float> LinearizeDepth_DepthTex [[texture(0)]])
{
    FlattenDepthPS_out out = {};
    float4 _30 = float4(0.0);
    _30.x = LinearizeDepth_DepthTex.read(uint2(int3(int(in.in_var_TEXCOORD0.x), int(in.in_var_TEXCOORD0.y), 0).xy), 0).x;
    out.out_var_SV_Target0 = _30;
    return out;
}

