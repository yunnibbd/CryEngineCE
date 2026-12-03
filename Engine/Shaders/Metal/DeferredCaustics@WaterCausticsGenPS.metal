#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct WaterCausticsGenPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct WaterCausticsGenPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float3 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment WaterCausticsGenPS_out WaterCausticsGenPS(WaterCausticsGenPS_in in [[stage_in]])
{
    WaterCausticsGenPS_out out = {};
    out.out_var_SV_Target0 = float4(fast::clamp(((length(dfdx(in.in_var_TEXCOORD0.xyz)) * length(dfdy(in.in_var_TEXCOORD0.xyz))) / (length(dfdx(in.in_var_TEXCOORD1)) * length(dfdy(in.in_var_TEXCOORD1)))) * 0.20000000298023223876953125, 0.0, 1.0) * in.in_var_TEXCOORD0.w);
    return out;
}

