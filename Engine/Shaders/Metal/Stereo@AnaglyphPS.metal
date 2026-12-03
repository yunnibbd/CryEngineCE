#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

constant float4 _23 = {};

struct AnaglyphPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct AnaglyphPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment AnaglyphPS_out AnaglyphPS(AnaglyphPS_in in [[stage_in]], texture2d<float> StereoL [[texture(0)]], texture2d<float> StereoR [[texture(1)]], texture2d<float> QuadLayer0 [[texture(2)]], sampler StereoClampSamplerState [[sampler(0)]])
{
    AnaglyphPS_out out = {};
    float4 _34 = StereoR.sample(StereoClampSamplerState, in.in_var_TEXCOORD0.xy);
    float4 _38 = QuadLayer0.sample(StereoClampSamplerState, in.in_var_TEXCOORD0.xy);
    float4 _40;
    _40.x = StereoL.sample(StereoClampSamplerState, in.in_var_TEXCOORD0.xy).x;
    float4 _41 = float4(_40.x, _34.y, _34.z, _40.w);
    _41.w = 0.0;
    float3 _47 = mix(_41.xyz, _38.xyz, float3(_38.w));
    out.out_var_SV_Target = float4(_47.x, _47.y, _47.z, _41.w);
    return out;
}

