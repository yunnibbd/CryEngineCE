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

struct ClipVolumeBlendValuePS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

fragment ClipVolumeBlendValuePS_out ClipVolumeBlendValuePS(constant type_CBClipVolume& CBClipVolume [[buffer(0)]], texture2d<float> DepthTex [[texture(0)]], float4 gl_FragCoord [[position]])
{
    ClipVolumeBlendValuePS_out out = {};
    float2 out_var_SV_Target = {};
    float2 _54 = float2(gl_FragCoord.xy) * CBClipVolume.cbClipVolume.projRatioScreenScale.zw;
    float4 _61 = float4((_54.x * 2.0) - 1.0, 1.0 - (_54.y * 2.0), (CBClipVolume.cbClipVolume.projRatioScreenScale.y / DepthTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0).x) + CBClipVolume.cbClipVolume.projRatioScreenScale.x, 1.0);
    float _65 = precise::max(dot(CBClipVolume.cbClipVolume.blendPlane0, _61), 0.0);
    out_var_SV_Target = float2(0.0, _65 / precise::max(_65 + precise::max(dot(CBClipVolume.cbClipVolume.blendPlane1, _61), 0.0), 9.9999997473787516355514526367188e-06));
    out.out_var_SV_Target.xy = out_var_SV_Target;
    return out;
}

