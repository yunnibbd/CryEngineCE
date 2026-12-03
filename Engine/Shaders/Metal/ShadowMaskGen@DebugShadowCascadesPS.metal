#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 DebugCascadeColor;
};

constant float4 _15 = {};

struct DebugShadowCascadesPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment DebugShadowCascadesPS_out DebugShadowCascadesPS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]])
{
    DebugShadowCascadesPS_out out = {};
    float4 _19 = float4(PER_BATCH.DebugCascadeColor.x, PER_BATCH.DebugCascadeColor.y, PER_BATCH.DebugCascadeColor.z, _15.w);
    _19.w = 1.0;
    out.out_var_SV_Target0 = _19;
    return out;
}

