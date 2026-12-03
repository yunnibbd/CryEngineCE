#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
};

struct type_PER_BATCH
{
    float4 SSSBlurDir;
    float4 PS_NearFarClipDist;
    float4 PS_ScreenSize;
    float4 ViewSpaceParams;
};

constant spvUnsafeArray<float3, 4> _88 = spvUnsafeArray<float3, 4>({ float3(3.2999999523162841796875, 2.7999999523162841796875, 1.39999997615814208984375), float3(3.2999999523162841796875, 1.39999997615814208984375, 1.10000002384185791015625), float3(1.0), float3(1.0) });
constant spvUnsafeArray<float4, 4> _89 = spvUnsafeArray<float4, 4>({ float4(0.02999999932944774627685546875, 0.02999999932944774627685546875, 0.07999999821186065673828125, 8.0), float4(0.014999999664723873138427734375, 0.0199999995529651641845703125, 0.02500000037252902984619140625, 1.0), float4(0.100000001490116119384765625, 0.100000001490116119384765625, 0.100000001490116119384765625, 10.0), float4(0.100000001490116119384765625, 0.100000001490116119384765625, 0.100000001490116119384765625, 10.0) });

struct SSSSS_Blur_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SSSSS_Blur_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SSSSS_Blur_PS_out SSSSS_Blur_PS(SSSSS_Blur_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> SSSSBlur_Input [[texture(0)]], texture2d<float> SSSSBlur_Norms [[texture(1)]], texture2d<float> SSSSBlur_Irrad [[texture(2)]], texture2d<float> SSSSBlur_Spec [[texture(3)]], texture2d<float> SSSSBlur_LDepth [[texture(4)]], texture2d<float> SSSSBlur_Diff [[texture(5)]], sampler SSSSBlur_Sampler [[sampler(0)]])
{
    SSSSS_Blur_PS_out out = {};
    float4 _116 = SSSSBlur_Diff.sample(SSSSBlur_Sampler, in.in_var_TEXCOORD0.xy);
    float4 _120 = SSSSBlur_Spec.sample(SSSSBlur_Sampler, in.in_var_TEXCOORD0.xy);
    float3 _125 = _116.xyz;
    float3 _135 = float3(_120.y, (_120.z * 2.007874011993408203125) - 1.0, (_120.w * 2.007874011993408203125) - 1.0);
    float3 _140;
    if (!(int(floor(SSSSBlur_Norms.sample(SSSSBlur_Sampler, in.in_var_TEXCOORD0.xy).w * 3.99609375)) == 0))
    {
        _140 = float3(_135.x, float2(0.0).x, float2(0.0).y);
    }
    else
    {
        _140 = _135;
    }
    float3 _149 = float3(_140.x + (1.401999950408935546875 * _140.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _140), _140.x + (1.77199995517730712890625 * _140.y));
    float _152 = _116.w * 3.99609375;
    if (_152 == 0.0)
    {
        discard_fragment();
    }
    float _156 = floor(_152);
    float _157 = fract(_152);
    uint _158 = uint(_156);
    float3 _172 = float3(-1.0) / (_88[_158] * 2.0);
    bool _176 = _156 != 1.0;
    float4 _189 = SSSSBlur_LDepth.read(uint2(int3(int2(in.in_var_TEXCOORD0.xy * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0);
    float _190 = _189.x;
    float3 _208 = (float3((in.in_var_TEXCOORD0.xy * PER_BATCH.ViewSpaceParams.xy) + PER_BATCH.ViewSpaceParams.zw, 1.0) * _190) * PER_BATCH.PS_NearFarClipDist.y;
    float3 _211 = cross(dfdy(_208), dfdx(_208));
    float3 _212 = -_208;
    float2 _235 = ((PER_BATCH.SSSBlurDir.xy * precise::max((PER_BATCH.SSSBlurDir.x > 0.001000000047497451305389404296875) ? dot(fast::normalize(_211.xz), fast::normalize(_212.xz)) : dot(fast::normalize(_211.yz), fast::normalize(_212.yz)), 0.300000011920928955078125)) * ((0.0054999999701976776123046875 * _89[_158].w) * (_176 ? _157 : 1.0))) / float2(_190 * PER_BATCH.PS_NearFarClipDist.y);
    float2 _243 = float4(in.in_var_TEXCOORD0.xy + (_235 * 0.064000003039836883544921875), 0.0, 0.0).xy;
    float _254 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _243, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _258 = exp(_172 * (0.123903997242450714111328125 + (_254 * _254)));
    float2 _269 = float4(in.in_var_TEXCOORD0.xy + (_235 * 0.13072727620601654052734375), 0.0, 0.0).xy;
    float _280 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _269, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _284 = exp(_172 * (0.51696097850799560546875 + (_280 * _280)));
    float2 _295 = float4(in.in_var_TEXCOORD0.xy + (_235 * 0.2030909061431884765625), 0.0, 0.0).xy;
    float _306 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _295, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _310 = exp(_172 * (1.2476890087127685546875 + (_306 * _306)));
    float2 _321 = float4(in.in_var_TEXCOORD0.xy + (_235 * 0.2870909273624420166015625), 0.0, 0.0).xy;
    float _332 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _321, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _336 = exp(_172 * (2.4932410717010498046875 + (_332 * _332)));
    float2 _347 = float4(in.in_var_TEXCOORD0.xy + (_235 * 0.3958182036876678466796875), 0.0, 0.0).xy;
    float _358 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _347, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _362 = exp(_172 * (4.73932933807373046875 + (_358 * _358)));
    float2 _373 = float4(in.in_var_TEXCOORD0.xy + (_235 * 0.584181845188140869140625), 0.0, 0.0).xy;
    float _384 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _373, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _388 = exp(_172 * (10.32336902618408203125 + (_384 * _384)));
    float2 _392 = _235 * (-1.0);
    float2 _400 = float4(in.in_var_TEXCOORD0.xy + (_392 * 0.064000003039836883544921875), 0.0, 0.0).xy;
    float _411 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _400, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _415 = exp(_172 * (0.123903997242450714111328125 + (_411 * _411)));
    float2 _426 = float4(in.in_var_TEXCOORD0.xy + (_392 * 0.13072727620601654052734375), 0.0, 0.0).xy;
    float _437 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _426, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _441 = exp(_172 * (0.51696097850799560546875 + (_437 * _437)));
    float2 _452 = float4(in.in_var_TEXCOORD0.xy + (_392 * 0.2030909061431884765625), 0.0, 0.0).xy;
    float _463 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _452, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _467 = exp(_172 * (1.2476890087127685546875 + (_463 * _463)));
    float2 _478 = float4(in.in_var_TEXCOORD0.xy + (_392 * 0.2870909273624420166015625), 0.0, 0.0).xy;
    float _489 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _478, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _493 = exp(_172 * (2.4932410717010498046875 + (_489 * _489)));
    float2 _504 = float4(in.in_var_TEXCOORD0.xy + (_392 * 0.3958182036876678466796875), 0.0, 0.0).xy;
    float _515 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _504, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _519 = exp(_172 * (4.73932933807373046875 + (_515 * _515)));
    float2 _530 = float4(in.in_var_TEXCOORD0.xy + (_392 * 0.584181845188140869140625), 0.0, 0.0).xy;
    float _541 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _530, level(0.0)).x - _190) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _545 = exp(_172 * (10.32336902618408203125 + (_541 * _541)));
    float3 _548 = (((((((((((SSSSBlur_Input.sample(SSSSBlur_Sampler, in.in_var_TEXCOORD0.xy).xyz + (_258 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _243, level(0.0)).xyz)) + (_284 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _269, level(0.0)).xyz)) + (_310 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _295, level(0.0)).xyz)) + (_336 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _321, level(0.0)).xyz)) + (_362 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _347, level(0.0)).xyz)) + (_388 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _373, level(0.0)).xyz)) + (_415 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _400, level(0.0)).xyz)) + (_441 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _426, level(0.0)).xyz)) + (_467 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _452, level(0.0)).xyz)) + (_493 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _478, level(0.0)).xyz)) + (_519 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _504, level(0.0)).xyz)) + (_545 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _530, level(0.0)).xyz);
    float3 _560 = (_125 * _125) * fast::clamp(1.0 - dot(_149 * _149, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0);
    float3 _565 = mix((_548 / ((((((((((((float3(1.0) + _258) + _284) + _310) + _336) + _362) + _388) + _415) + _441) + _467) + _493) + _519) + _545)).xyz, SSSSBlur_Irrad.sample(SSSSBlur_Sampler, in.in_var_TEXCOORD0.xy).xyz, float3(fast::clamp((_89[_158] * (1.0 - _157)) * 10.0, float4(0.0), float4(1.0)).xyz)).xyz * select(_560, sqrt(_560), bool3(_176));
    out.out_var_SV_Target0 = float4(_565.x, _565.y, _565.z, float4(0.0).w);
    return out;
}

