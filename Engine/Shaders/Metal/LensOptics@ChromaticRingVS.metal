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

constant float4 _39 = {};

struct ChromaticRingVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float3 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_COLOR0 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct ChromaticRingVS_in
{
    float3 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR0 [[attribute(2)]];
};

vertex ChromaticRingVS_out ChromaticRingVS(ChromaticRingVS_in in [[stage_in]], constant type_CBGlow& CBGlow [[buffer(0)]])
{
    ChromaticRingVS_out out = {};
    float3 _70 = ((float3x3(CBGlow.cbGlow.xform[0].xyz, CBGlow.cbGlow.xform[1].xyz, CBGlow.cbGlow.xform[2].xyz) * float3(in.in_var_POSITION.xy * CBGlow.cbGlow.outputDimAndSize.zw, 1.0)) * 0.5) + CBGlow.cbGlow.meshCenterAndBrt.xyz;
    float4 _71 = float4(_70.x, _70.y, _70.z, _39.w);
    _71.y = 1.0 - _70.y;
    float2 _77 = (_71.xy * 2.0) - float2(1.0);
    float4 _78 = float4(_77.x, _77.y, _71.z, _71.w);
    _78.z = 0.0;
    _78.w = 1.0;
    float3 _92 = float3(CBGlow.cbGlow.meshCenterAndBrt.x, 1.0 - CBGlow.cbGlow.meshCenterAndBrt.y, CBGlow.cbGlow.meshCenterAndBrt.z);
    float2 _95 = (_92.xy * 2.0) - float2(1.0);
    out.gl_Position = _78;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0.x, in.in_var_TEXCOORD0.y, _78.x, _78.y);
    out.out_var_TEXCOORD1 = float3(_95.x, _95.y, _92.z);
    out.out_var_COLOR0 = ((in.in_var_COLOR0.zyxw * CBGlow.cbGlow.meshCenterAndBrt.w) * CBGlow.cbGlow.externTint) * CBGlow.cbGlow.dynamics.x;
    return out;
}

