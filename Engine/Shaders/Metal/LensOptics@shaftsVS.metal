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

struct shaftsVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_COLOR0 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct shaftsVS_in
{
    float3 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex shaftsVS_out shaftsVS(shaftsVS_in in [[stage_in]], constant type_CBImageSpaceShafts& CBImageSpaceShafts [[buffer(0)]])
{
    shaftsVS_out out = {};
    float2 _42 = in.in_var_TEXCOORD0;
    float2 _54 = CBImageSpaceShafts.cbImageSpaceShafts.meshCenterAndBrt.xy;
    _54.y = 1.0 - CBImageSpaceShafts.cbImageSpaceShafts.meshCenterAndBrt.y;
    float2 _77 = ((_54 * 2.0) - float2(1.0)) + ((float3x3(CBImageSpaceShafts.cbImageSpaceShafts.xform[0].xyz, CBImageSpaceShafts.cbImageSpaceShafts.xform[1].xyz, CBImageSpaceShafts.cbImageSpaceShafts.xform[2].xyz) * float3(in.in_var_POSITION.xy * CBImageSpaceShafts.cbImageSpaceShafts.outputDimAndSize.zw, 1.0)).xy * (float2(1.0) / float2(precise::max(1.0, 1.0)))).xy;
    _42.y = 1.0 - _42.y;
    float2 _84 = (_77.xy * 0.5) + float2(0.5);
    float4 _85 = float4(CBImageSpaceShafts.cbImageSpaceShafts.meshCenterAndBrt.x, CBImageSpaceShafts.cbImageSpaceShafts.meshCenterAndBrt.y, _84.x, _84.y);
    _85.w = 1.0 - _84.y;
    out.gl_Position = float4(_77.x, _77.y, float2(0.5, 1.0).x, float2(0.5, 1.0).y);
    out.out_var_TEXCOORD0 = _42;
    out.out_var_TEXCOORD1 = _85;
    out.out_var_COLOR0 = CBImageSpaceShafts.cbImageSpaceShafts.color;
    return out;
}

