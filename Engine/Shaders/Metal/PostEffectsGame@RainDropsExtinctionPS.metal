#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vRainParams;
};

struct RainDropsExtinctionPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct RainDropsExtinctionPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float2 in_var_TEXCOORD1 [[user(locn1)]];
    float2 in_var_TEXCOORD2 [[user(locn2)]];
    float2 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment RainDropsExtinctionPS_out RainDropsExtinctionPS(RainDropsExtinctionPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> texRainDrops_Target [[texture(0)]], sampler ssRainDrops_Target [[sampler(0)]])
{
    RainDropsExtinctionPS_out out = {};
    float4 _40 = texRainDrops_Target.sample(ssRainDrops_Target, in.in_var_TEXCOORD0);
    float _41 = _40.x;
    float4 _45 = texRainDrops_Target.sample(ssRainDrops_Target, in.in_var_TEXCOORD1);
    float _46 = _45.x;
    float4 _50 = texRainDrops_Target.sample(ssRainDrops_Target, in.in_var_TEXCOORD2);
    float _51 = _50.x;
    float4 _55 = texRainDrops_Target.sample(ssRainDrops_Target, in.in_var_TEXCOORD3);
    float _56 = _55.x;
    float4 _57 = float4(_41, _46, _51, _56);
    float _59 = (_41 > _46) ? _41 : _46;
    float _61 = (_51 > _56) ? _51 : _56;
    _57.y = _61;
    _57.x = (_59 > _61) ? _59 : _61;
    out.out_var_SV_Target0 = float4(dot(_57, float4(0.25)) - (0.100000001490116119384765625 * PER_BATCH.vRainParams.w));
    return out;
}

