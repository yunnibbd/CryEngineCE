#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 ElapsedTime;
};

struct HDRCalculateAdaptedLumPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

fragment HDRCalculateAdaptedLumPS_out HDRCalculateAdaptedLumPS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> HDRCalc_TMap [[texture(0)]], texture2d<float> HDRCalc_Prev [[texture(1)]])
{
    HDRCalculateAdaptedLumPS_out out = {};
    float2 out_var_SV_Target = {};
    float2 _27 = HDRCalc_Prev.read(uint2(int2(0)), 0).xy;
    out_var_SV_Target = precise::max(float2(0.0), _27 + ((HDRCalc_TMap.read(uint2(int2(0)), 0).xy - _27) * float2(PER_BATCH.ElapsedTime.y)));
    out.out_var_SV_Target.xy = out_var_SV_Target;
    return out;
}

