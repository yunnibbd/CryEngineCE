#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct CubeTexToTexPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct CubeTexToTexPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment CubeTexToTexPS_out CubeTexToTexPS(CubeTexToTexPS_in in [[stage_in]], texture2d<float> Tx2TxCube_Source [[texture(0)]], sampler Tx2TxCube_Sampler [[sampler(0)]])
{
    CubeTexToTexPS_out out = {};
    float _28 = in.in_var_TEXCOORD0.y * 3.141499996185302734375;
    out.out_var_SV_Target0 = Tx2TxCube_Source.sample(Tx2TxCube_Sampler, float2(cos(1.0 - (in.in_var_TEXCOORD0.x * 6.28299999237060546875)) * sin(_28), cos(_28)));
    return out;
}

