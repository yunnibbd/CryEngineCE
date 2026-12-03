#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_cbChromaticRing
{
    float4 outputDimAndSize;
    float4 occPatternInfo;
    float4 externTint;
    float3x4 xform;
    float4 dynamics;
    float4 lightProjPos;
    float4 hdrParams;
    float4 meshCenterAndBrt;
};

struct type_CBChromaticRing
{
    anon_cbChromaticRing cbChromaticRing;
};

struct ChromaticRingPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct ChromaticRingPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_COLOR0 [[user(locn2)]];
};

fragment ChromaticRingPS_out ChromaticRingPS(ChromaticRingPS_in in [[stage_in]], constant type_CBChromaticRing& CBChromaticRing [[buffer(0)]], texture2d<float> spectrumTex [[texture(0)]], sampler ssSpectrum [[sampler(0)]])
{
    ChromaticRingPS_out out = {};
    float _47 = (in.in_var_TEXCOORD0.x * 2.0) - 1.0;
    float _63 = (exp(((-4.0) * _47) * _47) - 0.0183156393468379974365234375) * in.in_var_COLOR0.w;
    float4 _67 = float4(spectrumTex.sample(ssSpectrum, float2(0.5, 1.0 - in.in_var_TEXCOORD0.x)).xyz * in.in_var_COLOR0.xyz, _63);
    float3 _71 = _67.xyz * _63;
    float4 _72 = float4(_71.x, _71.y, _71.z, _67.w);
    float4 _74 = _72 * CBChromaticRing.cbChromaticRing.hdrParams.x;
    out.out_var_SV_Target0 = float4(fast::clamp((_72 * (_74 + float4(CBChromaticRing.cbChromaticRing.hdrParams.y))) / ((_72 * (_74 + float4(1.7000000476837158203125))) + float4(CBChromaticRing.cbChromaticRing.hdrParams.z)), float4(0.0), float4(1.0)).xyz, _63);
    return out;
}

