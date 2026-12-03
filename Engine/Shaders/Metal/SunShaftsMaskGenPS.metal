#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct SunShaftsMaskGenPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SunShaftsMaskGenPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SunShaftsMaskGenPS_out SunShaftsMaskGenPS(SunShaftsMaskGenPS_in in [[stage_in]], texture2d<float> SSHFTM_Target [[texture(0)]], texture2d<float> SSHFTM_LDepth [[texture(1)]], sampler SSHFTM_PCSampler [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    SunShaftsMaskGenPS_out out = {};
    float4 _38 = SSHFTM_LDepth.read(uint2(int3(int2(gl_FragCoord.xy), 0).xy), 0);
    float _39 = _38.x;
    float4 _41 = float4(_39, _39, _39, 1.0 - _39);
    float3 _53 = _41.xyz * dot(float3(SSHFTM_Target.sample(SSHFTM_PCSampler, in.in_var_TEXCOORD0.xy).xyz), float3(1.32000005245208740234375));
    out.out_var_SV_Target0 = float4(_53.x, _53.y, _53.z, _41.w);
    return out;
}

