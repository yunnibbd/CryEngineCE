#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_c_ShadowMaskConstants
{
    float4x4 unitMeshTransform;
    float4 vCamPos;
    float4x4 ScreenToShadowBasis;
    float4x4 NoiseProjection;
    float4 BlendTcNormalize;
    float4 fOneDivFarDist;
    float4 fDepthTestBias;
    float4 irreg_kernel_2d[8];
    float4 fKernelRadius;
    float4 vAdaption;
    float4 vInvShadowMapSize;
    float4 fShadowFadingDist;
    float4x4 BlendTexGen;
    float4 BlendInfo;
    float4 lightPos;
};

struct type_CBShadowMask
{
    anon_c_ShadowMaskConstants c_ShadowMaskConstants;
};

struct ShadowMaskVolumeVS_out
{
    float4 gl_Position [[position]];
};

struct ShadowMaskVolumeVS_in
{
    float3 in_var_POSITION [[attribute(0)]];
};

vertex ShadowMaskVolumeVS_out ShadowMaskVolumeVS(ShadowMaskVolumeVS_in in [[stage_in]], constant type_CBShadowMask& CBShadowMask [[buffer(0)]])
{
    ShadowMaskVolumeVS_out out = {};
    out.gl_Position = CBShadowMask.c_ShadowMaskConstants.unitMeshTransform * float4(in.in_var_POSITION, 1.0);
    return out;
}

