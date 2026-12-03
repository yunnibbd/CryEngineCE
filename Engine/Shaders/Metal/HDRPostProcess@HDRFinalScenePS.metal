#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 HDRColorBalance;
    float4 HDREyeAdaptation;
    float4 HDRFilmCurve;
    float3 HDRBloomColor;
};

struct HDRFinalScenePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct HDRFinalScenePS_in
{
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment HDRFinalScenePS_out HDRFinalScenePS(HDRFinalScenePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> luminanceTex [[texture(0)]], texture2d<float> vignettingTex [[texture(1)]], texture2d<float> hdrTex [[texture(2)]], sampler linearClampSS [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    HDRFinalScenePS_out out = {};
    float4 _82 = luminanceTex.read(uint2(int2(0)), 0);
    float _83 = _82.y;
    float3 _118 = mix(hdrTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0).xyz, float3(0.0), fast::clamp(PER_BATCH.HDRBloomColor, float3(0.0), float3(1.0))) * (vignettingTex.sample(linearClampSS, in.in_var_TEXCOORD2.xy).x * (8333.3330078125 / exp2(fast::clamp(log2(_83 * 3030.302978515625) - (((fast::clamp(log2((_83 * 10000.0) + 1.0) * 0.3010300099849700927734375, 0.100000001490116119384765625, 5.19999980926513671875) - 3.0) * 0.5) * PER_BATCH.HDREyeAdaptation.z), PER_BATCH.HDREyeAdaptation.x, PER_BATCH.HDREyeAdaptation.y))));
    float3 _120 = float3(dot(_118, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float4 _136 = float4(precise::max((_120 + ((_118 - _120) * PER_BATCH.HDRColorBalance.w)) * PER_BATCH.HDRColorBalance.xyz, float3(0.0)), PER_BATCH.HDRFilmCurve.w);
    float4 _145 = _136 * (0.2199999988079071044921875 * PER_BATCH.HDRFilmCurve.x);
    float4 _160 = (((_136 * (_145 + float4(PER_BATCH.HDRFilmCurve.y * 0.0300000011920928955078125))) + float4(PER_BATCH.HDRFilmCurve.z * 0.00200000009499490261077880859375)) / ((_136 * (_145 + float4(0.300000011920928955078125 * PER_BATCH.HDRFilmCurve.y))) + float4(0.060000002384185791015625))) - float4(PER_BATCH.HDRFilmCurve.z * 0.0333333313465118408203125);
    float3 _168 = float3(fast::clamp(_160 / float4(_160.w), float4(0.0), float4(1.0)).xyz);
    out.out_var_SV_Target0 = float4(fast::clamp(select((powr(_168, float3(0.4166666567325592041015625)) * 1.05499994754791259765625) - float3(0.054999999701976776123046875), _168 * 12.9200000762939453125, _168 < float3(0.003130800090730190277099609375)), float3(0.0), float3(1.0)), 1.0);
    return out;
}

