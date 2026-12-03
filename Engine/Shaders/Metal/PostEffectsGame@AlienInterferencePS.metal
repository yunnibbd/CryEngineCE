#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psParams[16];
    float4 AlienInterferenceTint;
    float AnimGenParams;
    float4 PS_ScreenSize;
};

constant float4 _72 = {};

struct AlienInterferencePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct AlienInterferencePS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment AlienInterferencePS_out AlienInterferencePS(AlienInterferencePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> texAlienInt_noise [[texture(0)]], texture2d<float> texAlienInt_sceneTarget [[texture(1)]], texture2d<float> texAlienInt_perlinNoise [[texture(2)]], sampler ssAlienInt_sceneTarget [[sampler(0)]], sampler ssAlienInt_noise [[sampler(1)]], sampler ssAlienInt_perlinNoise [[sampler(2)]])
{
    AlienInterferencePS_out out = {};
    float2 _80 = PER_BATCH.PS_ScreenSize.xy * float2(0.015625);
    float2 _83 = in.in_var_TEXCOORD0 - float2(0.5);
    float4 _139 = (((texAlienInt_noise.sample(ssAlienInt_noise, (((_83 * (1.0 + (((fract(PER_BATCH.AnimGenParams) * 2.0) - 1.0) * 0.0500000007450580596923828125))) + float2(0.5)) * _80)) + texAlienInt_noise.sample(ssAlienInt_noise, (((_83 * (1.0 + (((fract(PER_BATCH.AnimGenParams + 0.100000001490116119384765625) * 2.0) - 1.0) * 0.07500000298023223876953125))) + float2(0.5)) * _80))) + texAlienInt_noise.sample(ssAlienInt_noise, (((_83 * (1.0 + (((fract(PER_BATCH.AnimGenParams + 0.20000000298023223876953125) * 2.0) - 1.0) * 0.085000000894069671630859375))) + float2(0.5)) * _80))) + texAlienInt_noise.sample(ssAlienInt_noise, (((_83 * (1.0 + (((fract(PER_BATCH.AnimGenParams + 0.300000011920928955078125) * 2.0) - 1.0) * 0.0949999988079071044921875))) + float2(0.5)) * _80))) * 0.25;
    float2 _142 = in.in_var_TEXCOORD0 * float2(9.9999997473787516355514526367188e-05, 0.02999999932944774627685546875);
    float2 _165 = _139.xy * float2(0.1500000059604644775390625, 3.0);
    float4 _168 = (float4(fast::clamp((((texAlienInt_perlinNoise.sample(ssAlienInt_perlinNoise, (_142 + (float2(1.0, 0.0) * (PER_BATCH.AnimGenParams * 0.4000000059604644775390625)))) + texAlienInt_perlinNoise.sample(ssAlienInt_perlinNoise, ((_142 * 0.9900000095367431640625) - ((float2(1.10000002384185791015625, 0.0) * (8.0 * PER_BATCH.AnimGenParams)) * 0.0500000007450580596923828125)))) * 0.5).x * 2.0) - 1.64999997615814208984375, 0.0, 1.0) * 2.0) * 2.0) * PER_BATCH.psParams[0].w;
    float4 _169 = float4(_165.x, _165.y, _139.z, _139.w) * PER_BATCH.psParams[0].w;
    float _180 = _168.x;
    float2 _182 = float2(0.0, _169.x * _180);
    float4 _187 = float4(texAlienInt_sceneTarget.sample(ssAlienInt_sceneTarget, (((_83 * float2((float4(1.0) - (_169 * 0.012500000186264514923095703125)).xy)) + float2(0.5)) + _182)).x);
    _187.y = texAlienInt_sceneTarget.sample(ssAlienInt_sceneTarget, (((_83 * float2((float4(1.0) - (_169 * 0.02500000037252902984619140625)).xy)) + float2(0.5)) + _182)).y;
    _187.z = texAlienInt_sceneTarget.sample(ssAlienInt_sceneTarget, (((_83 * float2((float4(1.0) - (_169 * 0.0500000007450580596923828125)).xy)) + float2(0.5)) + _182)).z;
    float4 _226 = texAlienInt_sceneTarget.sample(ssAlienInt_sceneTarget, (in.in_var_TEXCOORD0 + ((float2((_168 * 0.20000000298023223876953125).xy) * float2(0.0, 1.0)) * 0.5)));
    _226.y = texAlienInt_sceneTarget.sample(ssAlienInt_sceneTarget, (in.in_var_TEXCOORD0 + ((float2((_168 * 0.100000001490116119384765625).xy) * float2(0.0, 1.0)) * 0.5))).x;
    _226.z = texAlienInt_sceneTarget.sample(ssAlienInt_sceneTarget, (in.in_var_TEXCOORD0 + ((float2((_168 * 0.0500000007450580596923828125).xy) * float2(0.0, 1.0)) * 0.5))).x;
    float3 _276 = float3(precise::max(mix(_226, ((_226 * 0.100000001490116119384765625) * PER_BATCH.psParams[0].w) + _187, float4((((1.2000000476837158203125 * fast::clamp((_180 * 0.5) + 0.5, 0.0, 1.0)) * PER_BATCH.psParams[0].w) + 1.0) - PER_BATCH.psParams[0].w)), float4(0.0)).xyz) * mix(float3(1.0), PER_BATCH.AlienInterferenceTint.xyz, float3(sqrt(PER_BATCH.psParams[0].w)));
    float4 _277 = float4(_276.x, _276.y, _276.z, _72.w);
    _277.w = 1.0;
    out.out_var_SV_Target0 = _277;
    return out;
}

