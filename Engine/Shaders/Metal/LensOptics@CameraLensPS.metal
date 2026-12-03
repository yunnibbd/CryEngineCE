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

struct CameraLensPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct CameraLensPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_COLOR0 [[user(locn2)]];
};

fragment CameraLensPS_out CameraLensPS(CameraLensPS_in in [[stage_in]], constant type_CBCameraOrbs& CBCameraOrbs [[buffer(0)]], texture2d<float> lensTex [[texture(0)]], sampler ssOrb [[sampler(0)]])
{
    CameraLensPS_out out = {};
    float4 _49 = in.in_var_COLOR0 * (lensTex.sample(ssOrb, in.in_var_TEXCOORD0) * CBCameraOrbs.cbCameraOrbs.lensDetailParams2.x);
    float _52 = _49.w;
    float3 _54 = _49.xyz * _52;
    float4 _55 = float4(_54.x, _54.y, _54.z, _49.w);
    float4 _57 = _55 * CBCameraOrbs.cbCameraOrbs.hdrParams.x;
    out.out_var_SV_Target0 = float4(fast::clamp((_55 * (_57 + float4(CBCameraOrbs.cbCameraOrbs.hdrParams.y))) / ((_55 * (_57 + float4(1.7000000476837158203125))) + float4(CBCameraOrbs.cbCameraOrbs.hdrParams.z)), float4(0.0), float4(1.0)).xyz, _52);
    return out;
}

