#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vfHeightDensityRampParams;
    float4 vfScatteringParams;
    float4 vfGlobalEnvProbeParams0;
    float4 vfScatteringBlendParams;
    float4 PS_WorldViewPos;
    float4 vfScatteringColor;
    float4 vfDistributionParams;
    float4 vfSamplingParams;
    float3 vfColGradDelta;
    float4 CloudBlockerSSParam;
    float4 vfRampParams;
    float4 vfColGradRadial;
    float4 vfGlobalEnvProbeParams1;
    float4 PS_NearFarClipDist;
    float4 vfColGradParams;
    float4 ScaledScreenSize;
    float4 vfHeightDensityParams;
    float4 volFogShadowDarkeningSunAmb;
    float4 PS_ScreenSize;
    float3 vfColGradBase;
    float4 vfDistanceParams;
    float4 vfParams;
    float4 CloudBlockerSSPos;
    float4 vfTimeParams;
    float4 volFogShadowDarkening;
    float4 vfScatteringSecondaryColor;
    float4 vfSunDir;
};

struct CloudsBlendPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct CloudsBlendPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment CloudsBlendPS_out CloudsBlendPS(CloudsBlendPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> scaledDepthBuffer [[texture(0)]], texture2d<float> scaledMinColorBuffer [[texture(1)]], texture2d<float> scaledColorBuffer [[texture(2)]], texture2d<float> fullDepthBuffer [[texture(3)]], sampler SampStatePoint [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    CloudsBlendPS_out out = {};
    float4 _71 = fullDepthBuffer.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0);
    float _72 = _71.x;
    float2 _76 = (in.in_var_TEXCOORD0.xy * PER_BATCH.ScaledScreenSize.xy) + float2(0.5);
    float2 _77 = fract(_76);
    float2 _78 = float2(1.0) - _77;
    float _79 = _78.x;
    float _80 = _77.y;
    float _82 = _77.x;
    float _84 = _78.y;
    float4 _57 = float4(_79 * _80, _82 * _80, _82 * _84, _79 * _84);
    float4x2 _58 = float4x2(float2(-0.5, 0.5), float2(0.5), float2(0.5, -0.5), float2(-0.5));
    float2 _88 = _76 - _77;
    float4 _90;
    float _93;
    _90 = float4(0.0);
    _93 = 0.0;
    for (int _95 = 0; _95 < 4; )
    {
        uint _99 = uint(_95);
        float2 _103 = PER_BATCH.ScaledScreenSize.zw * (_88 + _58[_99]);
        float2 _118 = float2(_72);
        float2 _119 = float2(scaledDepthBuffer.sample(SampStatePoint, _103, level(0.0)).xy);
        float2 _128 = float2(_57[_99]) * fast::clamp(powr(precise::min(_118, _119) / precise::max(_118, _119), float2(4.0)), float2(0.0), float2(1.0));
        float _129 = _128.y;
        float _130 = _128.x;
        _90 = (_90 + (scaledMinColorBuffer.sample(SampStatePoint, _103, level(0.0)) * _129)) + (scaledColorBuffer.sample(SampStatePoint, _103, level(0.0)) * _130);
        _93 += (_130 + _129);
        _95++;
        continue;
    }
    out.out_var_SV_Target0 = _90 / float4(_93);
    return out;
}

