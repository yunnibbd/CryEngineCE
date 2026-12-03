#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_cbGhost
{
    float4 outputDimAndSize;
    float4 occPatternInfo;
    float4 externTint;
    float3x4 xform;
    float4 dynamics;
    float4 lightProjPos;
    float4 hdrParams;
    float4 meshCenterAndBrt;
    float4 baseTexSize;
    float4 ghostTileInfo;
    float4 color;
};

struct type_CBGhost
{
    anon_cbGhost cbGhost;
};

struct lensGhostPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct lensGhostPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_COLOR0 [[user(locn1)]];
};

fragment lensGhostPS_out lensGhostPS(lensGhostPS_in in [[stage_in]], constant type_CBGhost& CBGhost [[buffer(0)]], texture2d<float> ghostTex [[texture(0)]], sampler ssGhost [[sampler(0)]])
{
    lensGhostPS_out out = {};
    float4 _44 = ghostTex.sample(ssGhost, in.in_var_TEXCOORD0);
    float3 _48 = _44.xyz * (_44.w * 32.0);
    float4 _50 = float4(_48.x, _48.y, _48.z, _44.w) * in.in_var_COLOR0;
    float _53 = _50.w;
    float3 _55 = _50.xyz * _53;
    float4 _56 = float4(_55.x, _55.y, _55.z, _50.w);
    float4 _58 = _56 * CBGhost.cbGhost.hdrParams.x;
    out.out_var_SV_Target0 = float4(fast::clamp((_56 * (_58 + float4(CBGhost.cbGhost.hdrParams.y))) / ((_56 * (_58 + float4(1.7000000476837158203125))) + float4(CBGhost.cbGhost.hdrParams.z)), float4(0.0), float4(1.0)).xyz, _53);
    return out;
}

