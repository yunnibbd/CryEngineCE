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

struct shaftsOccPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct shaftsOccPS_in
{
    float3 in_var_TEXCOORD0 [[user(locn0)]];
    float2 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment shaftsOccPS_out shaftsOccPS(shaftsOccPS_in in [[stage_in]], constant type_CBImageSpaceShafts& CBImageSpaceShafts [[buffer(0)]], texture2d<float> depthTex [[texture(0)]], texture2d<float> shaftTex [[texture(1)]], sampler ssShafts [[sampler(0)]])
{
    shaftsOccPS_out out = {};
    float4 _67 = shaftTex.sample(ssShafts, in.in_var_TEXCOORD0.xy) * (fast::clamp(float(int(sign(depthTex.sample(ssShafts, in.in_var_TEXCOORD1).x - in.in_var_TEXCOORD0.z))), 0.0, 1.0) * (1.0 - length((in.in_var_TEXCOORD0.xy * 2.0) - float2(1.0))));
    float _70 = _67.w;
    float3 _72 = _67.xyz * _70;
    float4 _73 = float4(_72.x, _72.y, _72.z, _67.w);
    float4 _75 = _73 * CBImageSpaceShafts.cbImageSpaceShafts.hdrParams.x;
    out.out_var_SV_Target0 = float4(fast::clamp((_73 * (_75 + float4(CBImageSpaceShafts.cbImageSpaceShafts.hdrParams.y))) / ((_73 * (_75 + float4(1.7000000476837158203125))) + float4(CBImageSpaceShafts.cbImageSpaceShafts.hdrParams.z)), float4(0.0), float4(1.0)).xyz, _70);
    return out;
}

