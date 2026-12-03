#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float AnimGenParams;
    float4 PB_GodRaysParamsPS;
};

struct UnderwaterGodRaysFinalPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct UnderwaterGodRaysFinalPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment UnderwaterGodRaysFinalPS_out UnderwaterGodRaysFinalPS(UnderwaterGodRaysFinalPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> UnderwaterBumpTex [[texture(0)]], texture2d<float> CausticsScreenTex [[texture(1)]], texture2d<float> ScreenScaledTex [[texture(2)]], sampler ugTrilinearWrapSampler [[sampler(0)]], sampler ugLinearClampSampler [[sampler(1)]])
{
    UnderwaterGodRaysFinalPS_out out = {};
    float2 _48 = float2(fract(PER_BATCH.AnimGenParams * 0.00999999977648258209228515625));
    float2 _67 = fast::normalize(((UnderwaterBumpTex.sample(ugTrilinearWrapSampler, ((in.in_var_TEXCOORD0.xy * 0.02500000037252902984619140625) + _48)) * 2.0) - float4(1.0)) + ((UnderwaterBumpTex.sample(ugTrilinearWrapSampler, ((in.in_var_TEXCOORD0.yx * 0.032999999821186065673828125) - _48)) * 2.0) - float4(1.0))).xy;
    out.out_var_SV_Target0 = CausticsScreenTex.sample(ugLinearClampSampler, (in.in_var_TEXCOORD0.xy + ((_67 * 0.012500000186264514923095703125) * PER_BATCH.PB_GodRaysParamsPS.x)), level(0.0)) + ScreenScaledTex.sample(ugLinearClampSampler, (in.in_var_TEXCOORD0.xy + (_67 * 0.00999999977648258209228515625)), level(0.0));
    return out;
}

