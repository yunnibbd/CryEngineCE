#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 HDRParams;
    float4 PS_ScreenSize;
    float Time;
};

struct PostAAComposites_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct PostAAComposites_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment PostAAComposites_PS_out PostAAComposites_PS(PostAAComposites_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> PAAComp_CurTarg [[texture(0)]], texture3d<float> PostAA_Grain [[texture(1)]], sampler PostAA_GrainSS [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    PostAAComposites_PS_out out = {};
    float4 _56 = PAAComp_CurTarg.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0);
    float3 _60 = float3(_56.xyz);
    float _83 = mix(0.5, PostAA_Grain.sample(PostAA_GrainSS, float3((in.in_var_TEXCOORD0.xy * 4.0) * float2(PER_BATCH.PS_ScreenSize.x / PER_BATCH.PS_ScreenSize.y, 1.0), PER_BATCH.Time * 3.0)).x, PER_BATCH.HDRParams.w);
    float3 _93 = mix((_60 * _83) * 2.0, float3(1.0) - (((float3(1.0) - _60) * 2.0) * (1.0 - _83)), step(float3(0.5), _60).xyz);
    out.out_var_SV_Target0 = fast::clamp(float4(_93.x, _93.y, _93.z, _56.w), float4(0.0), float4(1.0));
    return out;
}

