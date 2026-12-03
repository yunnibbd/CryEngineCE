#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_cbGlow
{
    float4 outputDimAndSize;
    float4 occPatternInfo;
    float4 externTint;
    float3x4 xform;
    float4 dynamics;
    float4 lightProjPos;
    float4 hdrParams;
    float4 meshCenterAndBrt;
    float4 lumaParams;
};

struct type_CBGlow
{
    anon_cbGlow cbGlow;
};

struct IrisShaftsGlowPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct IrisShaftsGlowPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_COLOR0 [[user(locn2)]];
};

fragment IrisShaftsGlowPS_out IrisShaftsGlowPS(IrisShaftsGlowPS_in in [[stage_in]], constant type_CBGlow& CBGlow [[buffer(0)]], texture2d<float> irisTex [[texture(0)]], sampler ssIrisShafts [[sampler(0)]])
{
    IrisShaftsGlowPS_out out = {};
    float4 _59 = float4(irisTex.sample(ssIrisShafts, float2(in.in_var_TEXCOORD0.x, 1.0 - in.in_var_TEXCOORD0.y)).xyz * in.in_var_COLOR0.xyz, in.in_var_COLOR0.w);
    float3 _63 = _59.xyz * in.in_var_COLOR0.w;
    float4 _64 = float4(_63.x, _63.y, _63.z, _59.w);
    float4 _66 = _64 * CBGlow.cbGlow.hdrParams.x;
    out.out_var_SV_Target0 = float4(fast::clamp((_64 * (_66 + float4(CBGlow.cbGlow.hdrParams.y))) / ((_64 * (_66 + float4(1.7000000476837158203125))) + float4(CBGlow.cbGlow.hdrParams.z)), float4(0.0), float4(1.0)).xyz, in.in_var_COLOR0.w);
    return out;
}

