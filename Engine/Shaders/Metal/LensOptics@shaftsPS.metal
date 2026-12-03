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

struct shaftsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct shaftsPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_COLOR0 [[user(locn2)]];
};

fragment shaftsPS_out shaftsPS(shaftsPS_in in [[stage_in]], constant type_CBImageSpaceShafts& CBImageSpaceShafts [[buffer(0)]], texture2d<float> shaftOcclusionTex [[texture(0)]], sampler ssShafts [[sampler(0)]])
{
    shaftsPS_out out = {};
    float2 _57 = (in.in_var_TEXCOORD1.zw - in.in_var_TEXCOORD1.xy) * float2(0.0333333350718021392822265625);
    float4 _68;
    float2 _71;
    _68 = float4(shaftOcclusionTex.sample(ssShafts, in.in_var_TEXCOORD1.zw).xyz, 1.0) * 0.980000019073486328125;
    _71 = in.in_var_TEXCOORD1.zw;
    for (int _73 = 0; _73 < 30; )
    {
        float2 _72 = _71 - _57;
        float3 _85 = _68.xyz + (shaftOcclusionTex.sample(ssShafts, _72).xyz * _68.w);
        float4 _86 = float4(_85.x, _85.y, _85.z, _68.w);
        _86.w = _68.w * 0.980000019073486328125;
        _68 = _86;
        _71 = _72;
        _73++;
        continue;
    }
    float2 _89 = (in.in_var_TEXCOORD0 * 2.0) - float2(1.0);
    float4 _104 = float4(((_68.xyz * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - powr(dot(_89, _89), 0.25), 0.0, 1.0)) * float3(0.0333333350718021392822265625), in.in_var_COLOR0.w);
    float3 _108 = _104.xyz * in.in_var_COLOR0.w;
    float4 _109 = float4(_108.x, _108.y, _108.z, _104.w);
    float4 _111 = _109 * CBImageSpaceShafts.cbImageSpaceShafts.hdrParams.x;
    out.out_var_SV_Target0 = float4(fast::clamp((_109 * (_111 + float4(CBImageSpaceShafts.cbImageSpaceShafts.hdrParams.y))) / ((_109 * (_111 + float4(1.7000000476837158203125))) + float4(CBImageSpaceShafts.cbImageSpaceShafts.hdrParams.z)), float4(0.0), float4(1.0)).xyz, in.in_var_COLOR0.w);
    return out;
}

