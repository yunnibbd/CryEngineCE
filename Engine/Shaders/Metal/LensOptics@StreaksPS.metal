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

struct StreaksPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct StreaksPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_COLOR0 [[user(locn2)]];
};

fragment StreaksPS_out StreaksPS(StreaksPS_in in [[stage_in]], constant type_CBGlow& CBGlow [[buffer(0)]])
{
    StreaksPS_out out = {};
    float4 _44 = float4(float3(fast::clamp(exp(((-8.0) * in.in_var_TEXCOORD0.x) * in.in_var_TEXCOORD0.x), 0.0, 1.0)) * in.in_var_COLOR0.xyz, in.in_var_COLOR0.w);
    float3 _48 = _44.xyz * in.in_var_COLOR0.w;
    float4 _49 = float4(_48.x, _48.y, _48.z, _44.w);
    float4 _51 = _49 * CBGlow.cbGlow.hdrParams.x;
    out.out_var_SV_Target0 = float4(fast::clamp((_49 * (_51 + float4(CBGlow.cbGlow.hdrParams.y))) / ((_49 * (_51 + float4(1.7000000476837158203125))) + float4(CBGlow.cbGlow.hdrParams.z)), float4(0.0), float4(1.0)).xyz, in.in_var_COLOR0.w);
    return out;
}

