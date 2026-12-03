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
    uint2 _37 = uint2(gl_FragCoord.xy);
    float2 _42 = (gl_FragCoord.xy * 2.0) * PER_BATCH.DownsampleDepth_Params.xy;
    float4 _46 = DownsampleDepth_DepthTex.gather(SampStatePoint, _42, int2(0), component::x);
    float4 _50 = DownsampleDepth_DepthTex.gather(SampStatePoint, _42, int2(0), component::y);
    uint _51 = _37.x;
    uint _53 = _37.y;
    float _75 = _50.x;
    float _76 = _50.y;
    float _78 = _50.z;
    float _79 = _50.w;
    out.out_var_SV_Target0 = float4(precise::max(precise::max(_46.x, _46.y), precise::max(_46.z, _46.w)), precise::min(precise::min(_75, _76), precise::min(_78, _79)), (((_75 + _76) + _78) + _79) * 0.25, DownsampleDepth_DepthTex.read(uint2(int3(int((2u * _51) + ((_53 & 1u) ^ 1u)), int((2u * _53) + ((_51 & 1u) ^ 1u)), 0).xy), 0).x);
    return out;
}

