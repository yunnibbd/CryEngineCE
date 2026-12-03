#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 DownsampleDepth_Params;
};

struct DownsampleDepthPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment DownsampleDepthPS_out DownsampleDepthPS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> DownsampleDepth_DepthTex [[texture(0)]], sampler SampStatePoint [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    DownsampleDepthPS_out out = {};
    uint2 _36 = uint2(gl_FragCoord.xy);
    float4 _45 = DownsampleDepth_DepthTex.gather(SampStatePoint, ((gl_FragCoord.xy * 2.0) * PER_BATCH.DownsampleDepth_Params.xy), int2(0), component::x);
    uint _46 = _36.x;
    uint _48 = _36.y;
    float _63 = _45.x;
    float _64 = _45.y;
    float _66 = _45.z;
    float _67 = _45.w;
    out.out_var_SV_Target0 = float4(precise::max(precise::max(_63, _64), precise::max(_66, _67)), precise::min(precise::min(_63, _64), precise::min(_66, _67)), (((_63 + _64) + _66) + _67) * 0.25, DownsampleDepth_DepthTex.read(uint2(int3(int((2u * _46) + ((_48 & 1u) ^ 1u)), int((2u * _48) + ((_46 & 1u) ^ 1u)), 0).xy), 0).x);
    return out;
}

