#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 HDRColorBalance;
    float4 SunShafts_SunCol;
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

fragment HDRFinalScenePS_out HDRFinalScenePS(HDRFinalScenePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> luminanceTex [[texture(0)]], texture2d<float> sunShaftsTex [[texture(1)]], texture2d<float> bloomTex [[texture(2)]], texture2d<float> colorChartTex [[texture(3)]], texture2d<float> hdrTex [[texture(4)]], sampler linearClampSS [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    HDRFinalScenePS_out out = {};
    float4 _98 = luminanceTex.read(uint2(int2(0)), 0);
    float _99 = _98.x;
    float3 _124 = mix(hdrTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0).xyz, bloomTex.sample(linearClampSS, in.in_var_TEXCOORD2.xy).xyz, fast::clamp(PER_BATCH.HDRBloomColor, float3(0.0), float3(1.0))) * fast::clamp((1.0299999713897705078125 - (2.0 / (2.0 + log2(_99 + 1.0)))) / _99, PER_BATCH.HDREyeAdaptation.y, PER_BATCH.HDREyeAdaptation.z);
    float3 _126 = float3(dot(_124, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float4 _142 = float4(precise::max((_126 + ((_124 - _126) * PER_BATCH.HDRColorBalance.w)) * PER_BATCH.HDRColorBalance.xyz, float3(0.0)), PER_BATCH.HDRFilmCurve.w);
    float4 _151 = _142 * (0.2199999988079071044921875 * PER_BATCH.HDRFilmCurve.x);
    float4 _166 = (((_142 * (_151 + float4(PER_BATCH.HDRFilmCurve.y * 0.0300000011920928955078125))) + float4(PER_BATCH.HDRFilmCurve.z * 0.00200000009499490261077880859375)) / ((_142 * (_151 + float4(0.300000011920928955078125 * PER_BATCH.HDRFilmCurve.y))) + float4(0.060000002384185791015625))) - float4(PER_BATCH.HDRFilmCurve.z * 0.0333333313465118408203125);
    float3 _174 = float3(fast::clamp(_166 / float4(_166.w), float4(0.0), float4(1.0)).xyz);
    float3 _181 = fast::clamp(select((powr(_174, float3(0.4166666567325592041015625)) * 1.05499994754791259765625) - float3(0.054999999701976776123046875), _174 * 12.9200000762939453125, _174 < float3(0.003130800090730190277099609375)), float3(0.0), float3(1.0));
    float3 _200 = (fast::clamp(_181 + (float3((sunShaftsTex.sample(linearClampSS, in.in_var_TEXCOORD2.xy) * PER_BATCH.SunShafts_SunCol).xyz) * (float3(1.0) - _181)), float3(0.0), float3(1.0)) * float3(0.9375)) + float3(0.03125, 0.03125, 0.0);
    float _202 = _200.z * 16.0;
    float _203 = fract(_202);
    float _207 = (_200.x + (_202 - _203)) * 0.0625;
    float3 _208 = _200;
    _208.x = _207;
    float3 _215 = float3(colorChartTex.sample(linearClampSS, _208.xy).xyz);
    float3 _217 = _208;
    _217.x = _207 + 0.0625;
    float3 _241 = (_215 + ((float3(colorChartTex.sample(linearClampSS, _217.xy).xyz) - _215) * _203)) + (((fract(float3(29156.4765625, 38273.5625, 47843.75390625) * sin(dot(gl_FragCoord.xy, float2(34.483001708984375, 89.63700103759765625)))) + fract(float3(29156.4765625, 38273.5625, 47843.75390625) * sin(dot(gl_FragCoord.xy + float2(0.57889997959136962890625), float2(34.483001708984375, 89.63700103759765625))))) - float3(0.5)) * float3(0.0039215688593685626983642578125));
    out.out_var_SV_Target0 = float4(_241, 1.0);
    return out;
}

