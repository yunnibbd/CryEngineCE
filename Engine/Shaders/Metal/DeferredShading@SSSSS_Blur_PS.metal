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

constant spvUnsafeArray<float3, 4> _71 = spvUnsafeArray<float3, 4>({ float3(3.2999999523162841796875, 2.7999999523162841796875, 1.39999997615814208984375), float3(3.2999999523162841796875, 1.39999997615814208984375, 1.10000002384185791015625), float3(1.0), float3(1.0) });
constant spvUnsafeArray<float4, 4> _72 = spvUnsafeArray<float4, 4>({ float4(0.02999999932944774627685546875, 0.02999999932944774627685546875, 0.07999999821186065673828125, 8.0), float4(0.014999999664723873138427734375, 0.0199999995529651641845703125, 0.02500000037252902984619140625, 1.0), float4(0.100000001490116119384765625, 0.100000001490116119384765625, 0.100000001490116119384765625, 10.0), float4(0.100000001490116119384765625, 0.100000001490116119384765625, 0.100000001490116119384765625, 10.0) });

struct SSSSS_Blur_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SSSSS_Blur_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SSSSS_Blur_PS_out SSSSS_Blur_PS(SSSSS_Blur_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> SSSSBlur_Input [[texture(0)]], texture2d<float> SSSSBlur_LDepth [[texture(1)]], texture2d<float> SSSSBlur_Diff [[texture(2)]], sampler SSSSBlur_Sampler [[sampler(0)]])
{
    SSSSS_Blur_PS_out out = {};
    float4 _94 = SSSSBlur_Diff.sample(SSSSBlur_Sampler, in.in_var_TEXCOORD0.xy);
    float _96 = _94.w * 3.99609375;
    if (_96 == 0.0)
    {
        discard_fragment();
    }
    float _100 = floor(_96);
    uint _102 = uint(_100);
    float3 _106 = float3(-1.0) / (_71[_102] * 2.0);
    float4 _123 = SSSSBlur_LDepth.read(uint2(int3(int2(in.in_var_TEXCOORD0.xy * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0);
    float _124 = _123.x;
    float3 _142 = (float3((in.in_var_TEXCOORD0.xy * PER_BATCH.ViewSpaceParams.xy) + PER_BATCH.ViewSpaceParams.zw, 1.0) * _124) * PER_BATCH.PS_NearFarClipDist.y;
    float3 _145 = cross(dfdy(_142), dfdx(_142));
    float3 _146 = -_142;
    float2 _169 = ((PER_BATCH.SSSBlurDir.xy * precise::max((PER_BATCH.SSSBlurDir.x > 0.001000000047497451305389404296875) ? dot(fast::normalize(_145.xz), fast::normalize(_146.xz)) : dot(fast::normalize(_145.yz), fast::normalize(_146.yz)), 0.300000011920928955078125)) * ((0.0054999999701976776123046875 * _72[_102].w) * ((_100 != 1.0) ? fract(_96) : 1.0))) / float2(_124 * PER_BATCH.PS_NearFarClipDist.y);
    float2 _177 = float4(in.in_var_TEXCOORD0.xy + (_169 * 0.064000003039836883544921875), 0.0, 0.0).xy;
    float _188 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _177, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _192 = exp(_106 * (0.123903997242450714111328125 + (_188 * _188)));
    float2 _203 = float4(in.in_var_TEXCOORD0.xy + (_169 * 0.13072727620601654052734375), 0.0, 0.0).xy;
    float _214 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _203, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _218 = exp(_106 * (0.51696097850799560546875 + (_214 * _214)));
    float2 _229 = float4(in.in_var_TEXCOORD0.xy + (_169 * 0.2030909061431884765625), 0.0, 0.0).xy;
    float _240 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _229, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _244 = exp(_106 * (1.2476890087127685546875 + (_240 * _240)));
    float2 _255 = float4(in.in_var_TEXCOORD0.xy + (_169 * 0.2870909273624420166015625), 0.0, 0.0).xy;
    float _266 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _255, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _270 = exp(_106 * (2.4932410717010498046875 + (_266 * _266)));
    float2 _281 = float4(in.in_var_TEXCOORD0.xy + (_169 * 0.3958182036876678466796875), 0.0, 0.0).xy;
    float _292 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _281, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _296 = exp(_106 * (4.73932933807373046875 + (_292 * _292)));
    float2 _307 = float4(in.in_var_TEXCOORD0.xy + (_169 * 0.584181845188140869140625), 0.0, 0.0).xy;
    float _318 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _307, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _322 = exp(_106 * (10.32336902618408203125 + (_318 * _318)));
    float2 _326 = _169 * (-1.0);
    float2 _334 = float4(in.in_var_TEXCOORD0.xy + (_326 * 0.064000003039836883544921875), 0.0, 0.0).xy;
    float _345 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _334, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _349 = exp(_106 * (0.123903997242450714111328125 + (_345 * _345)));
    float2 _360 = float4(in.in_var_TEXCOORD0.xy + (_326 * 0.13072727620601654052734375), 0.0, 0.0).xy;
    float _371 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _360, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _375 = exp(_106 * (0.51696097850799560546875 + (_371 * _371)));
    float2 _386 = float4(in.in_var_TEXCOORD0.xy + (_326 * 0.2030909061431884765625), 0.0, 0.0).xy;
    float _397 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _386, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _401 = exp(_106 * (1.2476890087127685546875 + (_397 * _397)));
    float2 _412 = float4(in.in_var_TEXCOORD0.xy + (_326 * 0.2870909273624420166015625), 0.0, 0.0).xy;
    float _423 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _412, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _427 = exp(_106 * (2.4932410717010498046875 + (_423 * _423)));
    float2 _438 = float4(in.in_var_TEXCOORD0.xy + (_326 * 0.3958182036876678466796875), 0.0, 0.0).xy;
    float _449 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _438, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _453 = exp(_106 * (4.73932933807373046875 + (_449 * _449)));
    float2 _464 = float4(in.in_var_TEXCOORD0.xy + (_326 * 0.584181845188140869140625), 0.0, 0.0).xy;
    float _475 = ((SSSSBlur_LDepth.sample(SSSSBlur_Sampler, _464, level(0.0)).x - _124) * PER_BATCH.PS_NearFarClipDist.y) * 1000.0;
    float3 _479 = exp(_106 * (10.32336902618408203125 + (_475 * _475)));
    float3 _482 = (((((((((((SSSSBlur_Input.sample(SSSSBlur_Sampler, in.in_var_TEXCOORD0.xy).xyz + (_192 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _177, level(0.0)).xyz)) + (_218 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _203, level(0.0)).xyz)) + (_244 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _229, level(0.0)).xyz)) + (_270 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _255, level(0.0)).xyz)) + (_296 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _281, level(0.0)).xyz)) + (_322 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _307, level(0.0)).xyz)) + (_349 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _334, level(0.0)).xyz)) + (_375 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _360, level(0.0)).xyz)) + (_401 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _386, level(0.0)).xyz)) + (_427 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _412, level(0.0)).xyz)) + (_453 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _438, level(0.0)).xyz)) + (_479 * SSSSBlur_Input.sample(SSSSBlur_Sampler, _464, level(0.0)).xyz);
    float3 _483 = _482 / ((((((((((((float3(1.0) + _192) + _218) + _244) + _270) + _296) + _322) + _349) + _375) + _401) + _427) + _453) + _479);
    out.out_var_SV_Target0 = float4(_483.x, _483.y, _483.z, float4(0.0).w);
    return out;
}

