#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct HDRFinalSceneFixedExposurePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment HDRFinalSceneFixedExposurePS_out HDRFinalSceneFixedExposurePS(texture2d<float> hdrTex [[texture(0)]], float4 gl_FragCoord [[position]])
{
    HDRFinalSceneFixedExposurePS_out out = {};
    float3 _40 = hdrTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0).xyz;
    out.out_var_SV_Target0 = float4(select((powr(_40, float3(0.4166666567325592041015625)) * 1.05499994754791259765625) - float3(0.054999999701976776123046875), _40 * 12.9200000762939453125, _40 < float3(0.003130800090730190277099609375)), 1.0);
    return out;
}

