#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 texToTexParams0;
    float4 texToTexParams1;
    float4 texToTexParams2;
};

constant float2 _31 = {};

struct TexToTexSampledFilterPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TexToTexSampledFilterPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment TexToTexSampledFilterPS_out TexToTexSampledFilterPS(TexToTexSampledFilterPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> Tx2Tx_Source [[texture(0)]], sampler Tx2Tx_Sampler [[sampler(0)]])
{
    TexToTexSampledFilterPS_out out = {};
    float2 _37 = in.in_var_TEXCOORD0 + PER_BATCH.texToTexParams1.zw;
    float2 _42;
    float2 _45;
    float _47;
    float4 _49;
    _42 = _37;
    _45 = PER_BATCH.texToTexParams2.zw;
    _47 = 0.0;
    _49 = float4(0.0);
    float2 _43;
    float2 _46;
    float _48;
    float4 _50;
    float2 _67;
    for (; _45.y < PER_BATCH.texToTexParams0.y; _46.y = _67.y + PER_BATCH.texToTexParams2.y, _42 = _43, _45 = _46, _47 = _48, _49 = _50)
    {
        float2 _59 = _42;
        _59.x = _37.x;
        float2 _62 = _45;
        _62.x = PER_BATCH.texToTexParams2.z;
        float2 _64;
        _64 = _59;
        _67 = _62;
        _48 = _47;
        _50 = _49;
        for (; _67.x < PER_BATCH.texToTexParams0.x; )
        {
            float2 _80 = _64 * PER_BATCH.texToTexParams0.zw;
            float2 _65 = _64;
            _65.x = _64.x + PER_BATCH.texToTexParams1.x;
            float2 _68 = _67;
            _68.x = _67.x + PER_BATCH.texToTexParams2.x;
            _64 = _65;
            _67 = _68;
            _48 += 1.0;
            _50 += (Tx2Tx_Source.sample(Tx2Tx_Sampler, float4(_80, 0.0, 0.0).xy, level(0.0)) * 1.0);
            continue;
        }
        _43.y = _64.y + PER_BATCH.texToTexParams1.y;
    }
    out.out_var_SV_Target0 = _49 / float4(_47);
    return out;
}

