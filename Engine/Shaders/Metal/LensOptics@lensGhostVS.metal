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

struct lensGhostVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_COLOR0 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct lensGhostVS_in
{
    float3 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex lensGhostVS_out lensGhostVS(lensGhostVS_in in [[stage_in]], constant type_CBGhost& CBGhost [[buffer(0)]])
{
    lensGhostVS_out out = {};
    float2 _59 = CBGhost.cbGhost.meshCenterAndBrt.xy;
    _59.y = 1.0 - CBGhost.cbGhost.meshCenterAndBrt.y;
    float2 _82 = ((_59 * 2.0) - float2(1.0)) + ((float3x3(CBGhost.cbGhost.xform[0].xyz, CBGhost.cbGhost.xform[1].xyz, CBGhost.cbGhost.xform[2].xyz) * float3(in.in_var_POSITION.xy * CBGhost.cbGhost.outputDimAndSize.zw, 1.0)).xy * (float2(CBGhost.cbGhost.baseTexSize.xy) / float2(precise::max(CBGhost.cbGhost.baseTexSize.x, CBGhost.cbGhost.baseTexSize.y)))).xy;
    out.gl_Position = float4(_82.x, _82.y, float2(0.5, 1.0).x, float2(0.5, 1.0).y);
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    out.out_var_COLOR0 = CBGhost.cbGhost.color * CBGhost.cbGhost.dynamics.x;
    return out;
}

