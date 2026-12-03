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

struct GlowPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct GlowPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_COLOR0 [[user(locn2)]];
};

fragment GlowPS_out GlowPS(GlowPS_in in [[stage_in]], constant type_CBGlow& CBGlow [[buffer(0)]])
{
    GlowPS_out out = {};
    float4 _51 = in.in_var_COLOR0 * mix(1.0, powr(mix(1.0, 0.0, fast::clamp((in.in_var_TEXCOORD0.x - CBGlow.cbGlow.lumaParams.x) / (1.0 - CBGlow.cbGlow.lumaParams.x), 0.0, 1.0)), CBGlow.cbGlow.lumaParams.y), fast::clamp(mix(1.0, 0.0, (CBGlow.cbGlow.lumaParams.x - in.in_var_TEXCOORD0.x) * 999.99993896484375), 0.0, 1.0));
    float _54 = _51.w;
    float3 _56 = _51.xyz * _54;
    float4 _57 = float4(_56.x, _56.y, _56.z, _51.w);
    float4 _59 = _57 * CBGlow.cbGlow.hdrParams.x;
    out.out_var_SV_Target0 = float4(fast::clamp((_57 * (_59 + float4(CBGlow.cbGlow.hdrParams.y))) / ((_57 * (_59 + float4(1.7000000476837158203125))) + float4(CBGlow.cbGlow.hdrParams.z)), float4(0.0), float4(1.0)).xyz, _54);
    return out;
}

