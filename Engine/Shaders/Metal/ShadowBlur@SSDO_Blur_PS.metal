#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PS_NearFarClipDist;
    float4 SSAO_BlurKernel;
    float4 PS_ScreenSize;
    float4 BlurOffset;
};

struct SSDO_Blur_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SSDO_Blur_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SSDO_Blur_PS_out SSDO_Blur_PS(SSDO_Blur_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> BlurSrcTex [[texture(0)]], texture2d<float> DepthTex [[texture(1)]], sampler DepthSS [[sampler(0)]], sampler BlurSrcSS [[sampler(1)]])
{
    SSDO_Blur_PS_out out = {};
    float2 _49 = floor(in.in_var_TEXCOORD0.zw) * PER_BATCH.BlurOffset.zw;
    float2 _53 = _49 + PER_BATCH.SSAO_BlurKernel.xy;
    float2 _55 = _49 + PER_BATCH.SSAO_BlurKernel.yz;
    float2 _56 = _55 + PER_BATCH.SSAO_BlurKernel.xy;
    float4 _60 = BlurSrcTex.sample(BlurSrcSS, _49);
    float4 _64 = BlurSrcTex.sample(BlurSrcSS, _53);
    float4 _68 = BlurSrcTex.sample(BlurSrcSS, _55);
    float4 _72 = BlurSrcTex.sample(BlurSrcSS, _56);
    float4 _74 = float4(1.0, 1.0, -1.0, -1.0) * PER_BATCH.BlurOffset.xyxy;
    float4 _80 = DepthTex.sample(DepthSS, (_49 + _74.zw));
    float4 _87 = DepthTex.sample(DepthSS, (_53 + _74.xw));
    float4 _94 = DepthTex.sample(DepthSS, (_55 + _74.zy));
    float4 _101 = DepthTex.sample(DepthSS, (_56 + _74.xy));
    float4 _123 = fast::clamp(float4(1.0) - (abs((float4(_80.x, _87.x, _94.x, _101.x) / float4(DepthTex.read(uint2(int3(int2(in.in_var_TEXCOORD0.xy * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0).x)) - float4(1.0)) * 35.0), float4(0.0), float4(1.0));
    float _124 = dot(_123, float4(1.0));
    float4 _126 = _123 / float4(_124);
    float4 _145;
    if (_124 > 0.00999999977648258209228515625)
    {
        _145 = (((_60 * _126.x) + (_64 * _126.y)) + (_68 * _126.z)) + (_72 * _126.w);
    }
    else
    {
        _145 = (((_60 + _64) + _68) + _72) * 0.25;
    }
    out.out_var_SV_Target0 = _145;
    return out;
}

