#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PB_GodRaysParamsPS;
};

struct UnderwaterGodRaysPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct UnderwaterGodRaysPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment UnderwaterGodRaysPS_out UnderwaterGodRaysPS(UnderwaterGodRaysPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> CausticsTex [[texture(0)]], texture2d<float> CausticsScreenTex [[texture(1)]], texture2d<float> WavesTex [[texture(2)]], sampler ugTrilinearWrapSampler [[sampler(0)]], sampler ugLinearClampSampler [[sampler(1)]])
{
    UnderwaterGodRaysPS_out out = {};
    float2 _67 = (WavesTex.sample(ugTrilinearWrapSampler, in.in_var_TEXCOORD1.xy).yx + WavesTex.sample(ugTrilinearWrapSampler, in.in_var_TEXCOORD1.wz).yx) * 0.0199999995529651641845703125;
    float2 _99 = ((WavesTex.sample(ugTrilinearWrapSampler, (in.in_var_TEXCOORD2.xy + _67)).yx + WavesTex.sample(ugTrilinearWrapSampler, (in.in_var_TEXCOORD2.wz + _67)).yx) * 0.5) + (WavesTex.sample(ugTrilinearWrapSampler, (in.in_var_TEXCOORD3.xy + _67)).yx + WavesTex.sample(ugTrilinearWrapSampler, (in.in_var_TEXCOORD3.wz + _67)).yx);
    float3 _121 = float3(CausticsTex.sample(ugLinearClampSampler, ((_99 * 0.550000011920928955078125) + float2(0.550000011920928955078125)), level(0.0)).x, CausticsTex.sample(ugLinearClampSampler, ((_99 * 0.52499997615814208984375) + float2(0.52499997615814208984375)), level(0.0)).x, CausticsTex.sample(ugLinearClampSampler, ((_99 * 0.5) + float2(0.5)), level(0.0)).x);
    float3 _127 = _121 * _121;
    float3 _144 = ((((_127 + powr(_127, float3(8.0))) * PER_BATCH.PB_GodRaysParamsPS.w) * PER_BATCH.PB_GodRaysParamsPS.y) * 0.25).xyz * ((PER_BATCH.PB_GodRaysParamsPS.z * PER_BATCH.PB_GodRaysParamsPS.w) * precise::min(abs(1.0), 2.0));
    out.out_var_SV_Target0 = float4(_144.x, _144.y, _144.z, CausticsScreenTex.sample(ugLinearClampSampler, in.in_var_TEXCOORD0.xy, level(0.0)).w);
    return out;
}

