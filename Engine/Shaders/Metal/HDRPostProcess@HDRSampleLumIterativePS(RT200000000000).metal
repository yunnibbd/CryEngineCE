#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 SampleOffsets[16];
};

struct HDRSampleLumIterativePS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct HDRSampleLumIterativePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment HDRSampleLumIterativePS_out HDRSampleLumIterativePS(HDRSampleLumIterativePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> HDRLum_Targ [[texture(0)]], sampler HDRLum_LClampSampler [[sampler(0)]])
{
    HDRSampleLumIterativePS_out out = {};
    float2 out_var_SV_Target = {};
    float2 _37;
    _37 = float2(0.0);
    for (int _40 = 0; _40 < 4; )
    {
        _37 += HDRLum_Targ.sample(HDRLum_LClampSampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.SampleOffsets[_40].xy)).xy;
        _40++;
        continue;
    }
    out_var_SV_Target = exp(_37 * 0.25);
    out.out_var_SV_Target.xy = out_var_SV_Target;
    return out;
}

