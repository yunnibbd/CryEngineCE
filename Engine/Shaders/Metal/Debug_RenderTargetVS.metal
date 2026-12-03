#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_cbDebugRenderTarget
{
    float4 colorMultiplier;
    float4 showRTFlags;
    float4 transform;
};

struct type_CBDebugRenderTarget
{
    anon_cbDebugRenderTarget cbDebugRenderTarget;
};

struct Debug_RenderTargetVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct Debug_RenderTargetVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex Debug_RenderTargetVS_out Debug_RenderTargetVS(Debug_RenderTargetVS_in in [[stage_in]], constant type_CBDebugRenderTarget& CBDebugRenderTarget [[buffer(0)]])
{
    Debug_RenderTargetVS_out out = {};
    float2 _35 = (in.in_var_POSITION.xy * CBDebugRenderTarget.cbDebugRenderTarget.transform.xy) + CBDebugRenderTarget.cbDebugRenderTarget.transform.zw;
    out.gl_Position = float4(_35.x, _35.y, float2(0.0, 1.0).x, float2(0.0, 1.0).y);
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    return out;
}

