#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct Sync_Comp_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Sync_Comp_PS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_COLOR [[user(locn1)]];
};

fragment Sync_Comp_PS_out Sync_Comp_PS(Sync_Comp_PS_in in [[stage_in]], texture2d<float> texCompiling [[texture(0)]], sampler ssCompiling [[sampler(0)]])
{
    Sync_Comp_PS_out out = {};
    float4 _28 = texCompiling.sample(ssCompiling, in.in_var_TEXCOORD0);
    float3 _32 = _28.xyz * (in.in_var_COLOR.xyz * 2.0);
    out.out_var_SV_Target0 = float4(_32.x, _32.y, _32.z, _28.w);
    return out;
}

