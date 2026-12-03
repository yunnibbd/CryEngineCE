#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct SideBySidePS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct SideBySidePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SideBySidePS_out SideBySidePS(SideBySidePS_in in [[stage_in]], texture2d<float> StereoL [[texture(0)]], texture2d<float> StereoR [[texture(1)]], texture2d<float> QuadLayer0 [[texture(2)]], sampler StereoClampSamplerState [[sampler(0)]])
{
    SideBySidePS_out out = {};
    float2 _39 = fast::clamp(in.in_var_TEXCOORD0.xy * float2(2.0, 1.0), float2(0.0), float2(1.0));
    float2 _42 = fast::clamp((in.in_var_TEXCOORD0.xy - float2(0.5, 0.0)) * float2(2.0, 1.0), float2(0.0), float2(1.0));
    bool _55 = in.in_var_TEXCOORD0.x < 0.5;
    float4 _59 = QuadLayer0.sample(StereoClampSamplerState, select(_42, _39, bool2(_55)));
    out.out_var_SV_Target = mix(select(StereoR.sample(StereoClampSamplerState, _42), StereoL.sample(StereoClampSamplerState, _39), bool4(_55)), _59, float4(_59.w));
    return out;
}

