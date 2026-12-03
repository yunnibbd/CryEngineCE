#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_cbImageSpaceShafts
{
    float4 outputDimAndSize;
    float4 occPatternInfo;
    float4 externTint;
    float3x4 xform;
    float4 dynamics;
    float4 lightProjPos;
    float4 hdrParams;
    float4 meshCenterAndBrt;
    float4 color;
    float4 sceneDepth;
};

struct type_CBImageSpaceShafts
{
    anon_cbImageSpaceShafts cbImageSpaceShafts;
};

struct shaftBlendPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct shaftBlendPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment shaftBlendPS_out shaftBlendPS(shaftBlendPS_in in [[stage_in]], constant type_CBImageSpaceShafts& CBImageSpaceShafts [[buffer(0)]], texture2d<float> shaftTex [[texture(0)]], sampler ssShafts [[sampler(0)]])
{
    shaftBlendPS_out out = {};
    float4 _40 = shaftTex.sample(ssShafts, in.in_var_TEXCOORD0);
    float4 _47 = float4(_40.xyz * _40.w, 1.0);
    float3 _51 = _47.xyz * 1.0;
    float4 _52 = float4(_51.x, _51.y, _51.z, _47.w);
    float4 _54 = _52 * CBImageSpaceShafts.cbImageSpaceShafts.hdrParams.x;
    out.out_var_SV_Target0 = float4(fast::clamp((_52 * (_54 + float4(CBImageSpaceShafts.cbImageSpaceShafts.hdrParams.y))) / ((_52 * (_54 + float4(1.7000000476837158203125))) + float4(CBImageSpaceShafts.cbImageSpaceShafts.hdrParams.z)), float4(0.0), float4(1.0)).xyz, 1.0);
    return out;
}

