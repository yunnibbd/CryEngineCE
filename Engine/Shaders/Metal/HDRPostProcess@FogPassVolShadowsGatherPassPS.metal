#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 volFogShadowBufSampleOffsets[8];
};

struct FogPassVolShadowsGatherPassPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct FogPassVolShadowsGatherPassPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment FogPassVolShadowsGatherPassPS_out FogPassVolShadowsGatherPassPS(FogPassVolShadowsGatherPassPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> volFogShadowGatherTex [[texture(0)]], sampler volFogPointSamplerState [[sampler(0)]])
{
    FogPassVolShadowsGatherPassPS_out out = {};
    float2 out_var_SV_Target = {};
    float4 _43 = volFogShadowGatherTex.sample(volFogPointSamplerState, (in.in_var_TEXCOORD0 + PER_BATCH.volFogShadowBufSampleOffsets[4].xy));
    float _44 = _43.x;
    float _48;
    float _51;
    _48 = 0.0;
    _51 = 0.0;
    for (int _53 = 0; _53 < 8; )
    {
        float4 _62 = volFogShadowGatherTex.sample(volFogPointSamplerState, (in.in_var_TEXCOORD0 + PER_BATCH.volFogShadowBufSampleOffsets[_53].xy));
        float _68 = exp2(abs(_62.x - _44) * (-50.0));
        _48 += _68;
        _51 += (_62.y * _68);
        _53++;
        continue;
    }
    out_var_SV_Target = float2(_44, _51 / _48);
    out.out_var_SV_Target.xy = out_var_SV_Target;
    return out;
}

