#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct ClipVolumeConstants
{
    float4x4 transformMatrix;
    float4 projRatioScreenScale;
    float4 blendPlane0;
    float4 blendPlane1;
};

struct type_CBClipVolume
{
    ClipVolumeConstants cbClipVolume;
};

struct ClipVolumeVS_out
{
    float4 gl_Position [[position]];
};

struct ClipVolumeVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex ClipVolumeVS_out ClipVolumeVS(ClipVolumeVS_in in [[stage_in]], constant type_CBClipVolume& CBClipVolume [[buffer(0)]])
{
    ClipVolumeVS_out out = {};
    out.gl_Position = CBClipVolume.cbClipVolume.transformMatrix * in.in_var_POSITION;
    return out;
}

