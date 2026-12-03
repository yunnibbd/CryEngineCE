#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_CBRainOccluder
{
    float4x4 matRainOccluder;
};

struct DeferredRainOccVS_out
{
    float out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct DeferredRainOccVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex DeferredRainOccVS_out DeferredRainOccVS(DeferredRainOccVS_in in [[stage_in]], constant type_CBRainOccluder& CBRainOccluder [[buffer(0)]])
{
    DeferredRainOccVS_out out = {};
    float3 _32 = in.in_var_POSITION * float3x4(CBRainOccluder.matRainOccluder[0], CBRainOccluder.matRainOccluder[1], CBRainOccluder.matRainOccluder[2]);
    float4 _36 = float4(_32, 1.0);
    float _37 = 1.0 - _32.z;
    _36.z = _37;
    out.gl_Position = _36;
    out.out_var_TEXCOORD0 = precise::min(_37, 0.996078431606292724609375);
    return out;
}

