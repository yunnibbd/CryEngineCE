#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4x4 mViewProjPrev;
    float4 WorldViewPos;
    float4 PS_NearFarClipDist;
    float4 vMotionBlurParams;
    float4 PS_ScreenSize;
};

struct PackVelocitiesPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct PackVelocitiesPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment PackVelocitiesPS_out PackVelocitiesPS(PackVelocitiesPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> PkVel_LinDepth [[texture(0)]], texture2d<float> PkVel_VelObj [[texture(1)]], sampler PkVel_Sampler [[sampler(0)]])
{
    PackVelocitiesPS_out out = {};
    float4 _72 = PkVel_LinDepth.read(uint2(int3(int2(in.in_var_TEXCOORD0.xy * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0);
    float _73 = _72.x;
    float3 _79 = PER_BATCH.WorldViewPos.xyz + (in.in_var_TEXCOORD1.xyz * _73);
    float3 _100 = (PER_BATCH.mViewProjPrev[0u].xyw * _79.x) + ((PER_BATCH.mViewProjPrev[1u].xyw * _79.y) + ((PER_BATCH.mViewProjPrev[2u].xyw * _79.z) + PER_BATCH.mViewProjPrev[3u].xyw));
    float4 _108 = PkVel_VelObj.sample(PkVel_Sampler, in.in_var_TEXCOORD0.xy);
    float _109 = _108.x;
    bool _110 = _109 == 0.0;
    bool2 _111 = bool2(_110);
    float2 _117 = (float2(_109, _108.y) - float2(0.4980392158031463623046875)) * 2.0;
    float2 _126 = (select((_117 * _117) * select(float2(-1.0), float2(1.0), _117 > float2(0.0)), (_100.xy / float2(_100.z)).xy, _111) - select(float2(0.0), in.in_var_TEXCOORD0.xy, _111)) * PER_BATCH.vMotionBlurParams.x;
    float2 _137 = _126 * fast::clamp((_110 ? PER_BATCH.vMotionBlurParams.z : PER_BATCH.vMotionBlurParams.y) * rsqrt(dot(_126, _126) + 9.9999999747524270787835121154785e-07), 0.0, 1.0);
    float2 _144 = ((sqrt(abs(_137)) * select(float2(-1.0), float2(1.0), _137 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    float4 _145 = float4(_144.x, _144.y, float4(0.0).z, float4(0.0).w);
    _145.z = sqrt(length(_137) * 32.0);
    _145.w = (_73 * PER_BATCH.PS_NearFarClipDist.y) * 0.0039215688593685626983642578125;
    out.out_var_SV_Target0 = _145;
    return out;
}

