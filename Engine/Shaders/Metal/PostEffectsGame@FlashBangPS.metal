#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vFlashBangParams;
};

struct FlashBangPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct FlashBangPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment FlashBangPS_out FlashBangPS(FlashBangPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> fbGhostImageTex [[texture(0)]], texture2d<float> fbScreenTex [[texture(1)]], sampler fbPointClampSampler [[sampler(0)]], sampler fbLinearClampSampler [[sampler(1)]])
{
    FlashBangPS_out out = {};
    float2 _55 = (in.in_var_TEXCOORD0.xy * 2.0) - float2(1.0);
    float4 _64 = float4(0.0);
    _64.x = fbGhostImageTex.sample(fbLinearClampSampler, (in.in_var_TEXCOORD0.xy - ((_55 * 0.100000001490116119384765625) * PER_BATCH.vFlashBangParams.y)), level(0.0)).x;
    _64.y = fbGhostImageTex.sample(fbLinearClampSampler, (in.in_var_TEXCOORD0.xy - ((_55 * 0.0900000035762786865234375) * PER_BATCH.vFlashBangParams.y)), level(0.0)).y;
    _64.z = fbGhostImageTex.sample(fbLinearClampSampler, (in.in_var_TEXCOORD0.xy - ((_55 * 0.07999999821186065673828125) * PER_BATCH.vFlashBangParams.y)), level(0.0)).z;
    float4 _88 = precise::max((_64 * 2.0) - float4(0.60000002384185791015625), float4(0.0)) * PER_BATCH.vFlashBangParams.w;
    out.out_var_SV_Target0 = mix(fbScreenTex.sample(fbPointClampSampler, in.in_var_TEXCOORD0.xy, level(0.0)) + mix(float4(dot(_88.xyz, float3(0.333000004291534423828125))), _88, float4(fast::clamp(PER_BATCH.vFlashBangParams.x + 0.4000000059604644775390625, 0.0, 1.0))), float4(1.0), float4(fast::clamp(PER_BATCH.vFlashBangParams.z, 0.0, 1.0)));
    return out;
}

