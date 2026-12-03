#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct MsaaDebugPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct MsaaDebugPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment MsaaDebugPS_out MsaaDebugPS(MsaaDebugPS_in in [[stage_in]], texture2d<float> MSAA_Dbg [[texture(0)]], sampler MSAA_DbgSampler [[sampler(0)]])
{
    MsaaDebugPS_out out = {};
    float4 _28 = MSAA_Dbg.sample(MSAA_DbgSampler, in.in_var_TEXCOORD0.xy);
    float _29 = _28.x;
    if ((_29 - 0.5) < 0.0)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = float4(_29, 0.0, 0.0, 1.0);
    return out;
}

