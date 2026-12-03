#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4x4 g_mReprojDstToSrc;
    float4x4 g_mReprojSrcToDst;
};

struct ReprojectShadowMap_out
{
    float gl_FragDepth [[depth(any)]];
};

struct ReprojectShadowMap_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment ReprojectShadowMap_out ReprojectShadowMap(ReprojectShadowMap_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> ReprojSM_Dpth [[texture(0)]], sampler ReprojSM_SSDpth [[sampler(0)]])
{
    ReprojectShadowMap_out out = {};
    float4 _50 = PER_BATCH.g_mReprojDstToSrc * float4((in.in_var_TEXCOORD0.xy * float2(2.0, -2.0)) - float2(1.0, -1.0), 0.0, 1.0);
    float2 _54 = _50.xy / float2(_50.w);
    float2 _57 = (_54.xy * float2(0.5, -0.5)) + float2(0.5);
    float4 _61 = ReprojSM_Dpth.sample(ReprojSM_SSDpth, _57);
    float _62 = _61.x;
    float4 _68 = PER_BATCH.g_mReprojSrcToDst * float4(_54, _62, 1.0);
    float _72 = _57.x;
    float _76 = _57.y;
    float _86;
    if (((((_72 >= 0.0) && (_72 <= 1.0)) && (_76 >= 0.0)) && (_76 <= 1.0)) && (_62 < 1.0))
    {
        _86 = fast::clamp(_68.z / _68.w, 0.0, 1.0);
    }
    else
    {
        _86 = 1.0;
    }
    out.gl_FragDepth = _86;
    return out;
}

