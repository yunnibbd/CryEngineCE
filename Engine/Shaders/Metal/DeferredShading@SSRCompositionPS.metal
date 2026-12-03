#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct SSRCompositionPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SSRCompositionPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SSRCompositionPS_out SSRCompositionPS(SSRCompositionPS_in in [[stage_in]], texture2d<float> SSRComp_HDRTargSc2 [[texture(0)]], texture2d<float> SSRComp_HDRTargSc3 [[texture(1)]], texture2d<float> SSRComp_HDRTargSc1 [[texture(2)]], texture2d<float> SSRComp_Spec [[texture(3)]], texture2d<float> SSRComp_HDRTargSc0 [[texture(4)]], sampler SSRComp_Sampler [[sampler(0)]])
{
    SSRCompositionPS_out out = {};
    float4 _34 = SSRComp_Spec.sample(SSRComp_Sampler, in.in_var_TEXCOORD0.xy);
    float _35 = _34.x;
    float _36 = _35 * _35;
    float _39 = fract(precise::min(_36, 0.99989998340606689453125) * 3.0);
    float4 _43 = SSRComp_HDRTargSc0.sample(SSRComp_Sampler, in.in_var_TEXCOORD0.xy);
    float4 _47 = SSRComp_HDRTargSc1.sample(SSRComp_Sampler, in.in_var_TEXCOORD0.xy);
    float4 _51 = SSRComp_HDRTargSc2.sample(SSRComp_Sampler, in.in_var_TEXCOORD0.xy);
    float4 _55 = SSRComp_HDRTargSc3.sample(SSRComp_Sampler, in.in_var_TEXCOORD0.xy);
    float4 _72;
    if (_36 > 0.666666686534881591796875)
    {
        _72 = mix(_47, _43, float4(_39 * _39));
    }
    else
    {
        float4 _68;
        if (_36 > 0.3333333432674407958984375)
        {
            _68 = mix(_51, _47, float4(_39));
        }
        else
        {
            _68 = mix(_55, _51, float4(_39));
        }
        _72 = _68;
    }
    out.out_var_SV_Target0 = _72;
    return out;
}

