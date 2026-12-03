#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

constant float3 _10 = {};

struct HDRFinalSceneDebugPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment HDRFinalSceneDebugPS_out HDRFinalSceneDebugPS()
{
    HDRFinalSceneDebugPS_out out = {};
    out.out_var_SV_Target0 = float4(_10, 1.0);
    return out;
}

