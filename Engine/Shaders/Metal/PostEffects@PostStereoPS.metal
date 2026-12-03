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
    float4 StereoParams;
    float4 HPosScale;
};

constant spvUnsafeArray<float, 4> _48 = spvUnsafeArray<float, 4>({ 0.5, 0.660000026226043701171875, 1.0, 1.10000002384185791015625 });

struct PostStereoPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
};

struct PostStereoPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment PostStereoPS_out PostStereoPS(PostStereoPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> psScreenTex [[texture(0)]], texture2d<float> psNearMaskTex [[texture(1)]], texture2d<float> psDepthTex [[texture(2)]], sampler psPointClampSampler [[sampler(0)]], sampler psLinearMirrorSampler [[sampler(1)]])
{
    PostStereoPS_out out = {};
    float2 _56 = in.in_var_TEXCOORD0.xy * PER_BATCH.HPosScale.xy;
    float2 _58;
    float _61;
    float _63;
    _58 = float2(0.0);
    _61 = 1.0;
    _63 = 1.0;
    for (int _65 = 0; _65 < 4; )
    {
        float2 _59 = _58;
        _59.x = (_48[_65] * PER_BATCH.StereoParams.x) * PER_BATCH.HPosScale.x;
        float2 _78 = _56 + _59;
        float4 _81 = psDepthTex.sample(psPointClampSampler, _78, level(0.0));
        float _82 = _81.x;
        float2 _98 = _56 - _59;
        float4 _101 = psDepthTex.sample(psPointClampSampler, _98, level(0.0));
        float _102 = _101.x;
        _58 = _59;
        _61 = precise::min(_61, (!(psNearMaskTex.sample(psPointClampSampler, _98, level(0.0)).x > 0.0)) ? _102 : ((_102 * PER_BATCH.StereoParams.w) + PER_BATCH.StereoParams.z));
        _63 = precise::min(_63, (!(psNearMaskTex.sample(psPointClampSampler, _78, level(0.0)).x > 0.0)) ? _82 : ((_82 * PER_BATCH.StereoParams.w) + PER_BATCH.StereoParams.z));
        _65++;
        continue;
    }
    float2 _126 = in.in_var_TEXCOORD0.xy + float2(PER_BATCH.StereoParams.x * (1.0 - (PER_BATCH.StereoParams.y / _63)), 0.0);
    float3 _132 = float3(psScreenTex.sample(psLinearMirrorSampler, _126, level(0.0)).xyz);
    float4 _133 = float4(_132.x, _132.y, _132.z, float4(0.0).w);
    float2 _137 = in.in_var_TEXCOORD0.xy - float2(PER_BATCH.StereoParams.x * (1.0 - (PER_BATCH.StereoParams.y / _61)), 0.0);
    float3 _143 = float3(psScreenTex.sample(psLinearMirrorSampler, _137, level(0.0)).xyz);
    float4 _144 = float4(_143.x, _143.y, _143.z, float4(0.0).w);
    _133.w = (psNearMaskTex.sample(psPointClampSampler, _126, level(0.0)).x > 0.0) ? 0.0 : 1.0;
    _144.w = (psNearMaskTex.sample(psPointClampSampler, _137, level(0.0)).x > 0.0) ? 0.0 : 1.0;
    out.out_var_SV_Target0 = _133;
    out.out_var_SV_Target1 = _144;
    return out;
}

