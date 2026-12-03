#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_cbCameraOrbs
{
    float4 outputDimAndSize;
    float4 occPatternInfo;
    float4 externTint;
    float3x4 xform;
    float4 dynamics;
    float4 lightProjPos;
    float4 hdrParams;
    float4 lightColorInfo;
    float4 lensDetailParams;
    float4 lensDetailParams2;
    float4 ambientDiffuseRGBK;
    float4 advShadingParams;
};

struct type_CBCameraOrbs
{
    anon_cbCameraOrbs cbCameraOrbs;
};

constant float3 _44 = {};
constant float _45 = {};

struct CameraOrbsVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float3 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_COLOR0 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct CameraOrbsVS_in
{
    float3 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR0 [[attribute(2)]];
};

vertex CameraOrbsVS_out CameraOrbsVS(CameraOrbsVS_in in [[stage_in]], constant type_CBCameraOrbs& CBCameraOrbs [[buffer(0)]])
{
    CameraOrbsVS_out out = {};
    float3 _63 = float3(in.in_var_POSITION.xy, 1.0) * float3x3(CBCameraOrbs.cbCameraOrbs.xform[0].xyz, CBCameraOrbs.cbCameraOrbs.xform[1].xyz, CBCameraOrbs.cbCameraOrbs.xform[2].xyz);
    float3 _73 = (float3(CBCameraOrbs.cbCameraOrbs.lightProjPos.x, 1.0 - CBCameraOrbs.cbCameraOrbs.lightProjPos.y, _45) * 2.0) - float3(1.0);
    float2 _75 = (_73 - float3(_63.x, _63.y, _44.z)).xy;
    out.gl_Position = float4(_63.x, _63.y, float2(0.0, 1.0).x, float2(0.0, 1.0).y);
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    out.out_var_TEXCOORD1 = fast::normalize(float3(_73.xy - _63.xy, 1.0));
    out.out_var_COLOR0 = (in.in_var_COLOR0.zyxw * float4(CBCameraOrbs.cbCameraOrbs.lightColorInfo.xyz * exp2((-10.0) * (dot(_75, _75) / CBCameraOrbs.cbCameraOrbs.lightColorInfo.w)), 1.0)) * CBCameraOrbs.cbCameraOrbs.dynamics.x;
    return out;
}

