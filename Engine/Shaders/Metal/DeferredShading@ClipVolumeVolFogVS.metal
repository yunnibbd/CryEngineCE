#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct ClipVolumeVolFogConstants
{
    float4x4 transformMatrix;
    uint4 sliceIndex;
};

struct type_CBClipVolumeVolFog
{
    ClipVolumeVolFogConstants cbClipVolumeVolFog;
};

struct ClipVolumeVolFogVS_out
{
    float4 gl_Position [[position]];
};

struct ClipVolumeVolFogVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex ClipVolumeVolFogVS_out ClipVolumeVolFogVS(ClipVolumeVolFogVS_in in [[stage_in]], constant type_CBClipVolumeVolFog& CBClipVolumeVolFog [[buffer(0)]])
{
    ClipVolumeVolFogVS_out out = {};
    out.gl_Position = CBClipVolumeVolFog.cbClipVolumeVolFog.transformMatrix * in.in_var_POSITION;
    return out;
}

