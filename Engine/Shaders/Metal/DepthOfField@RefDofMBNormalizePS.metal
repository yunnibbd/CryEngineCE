#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vDofParamsFocus1;
    float4 vDofParamsFocus0;
    float4 PS_NearFarClipDist;
    float4 PS_ScreenSize;
};

struct type_CBPerViewGlobal
{
    float4x4 CV_ViewProjZeroMatr;
    float4 CV_AnimGenParams;
    float4x4 CV_ViewProjMatr;
    float4x4 CV_ViewProjNearestMatr;
    float4x4 CV_InvViewProj;
    float4x4 CV_PrevViewProjMatr;
    float4x4 CV_PrevViewProjNearestMatr;
    float3x4 CV_ScreenToWorldBasis;
    float4 CV_TessInfo;
    float4 CV_WorldViewPosition;
    float4 CV_CameraRightVector;
    float4 CV_CameraFrontVector;
    float4 CV_CameraUpVector;
    float4 CV_ScreenSize;
    float4 CV_HPosScale;
    float4 CV_ProjRatio;
    float4 CV_NearestScaled;
    float4 CV_NearFarClipDist;
    float4 CV_SunLightDir;
    float4 CV_SunColor;
    float4 CV_SkyColor;
    float4 CV_FogColor;
    float4 CV_TerrainInfo;
    float4 CV_DecalZFightingRemedy;
    float4x4 CV_FrustumPlaneEquation;
    float4 CV_WindGridOffset;
    float4x4 CV_ViewMatr;
    float4x4 CV_InvViewMatr;
    float4x4 CV_ProjMatr;
    float4x4 CV_ProjMatrUnjittered;
};

struct RefDofMBNormalizePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct RefDofMBNormalizePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment RefDofMBNormalizePS_out RefDofMBNormalizePS(RefDofMBNormalizePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> texDofNrm_SceneTarget [[texture(0)]], texture2d<float> texDofNrm_DepthTarget [[texture(1)]], texture2d<float> texDofNrm_DofLayer1 [[texture(2)]], texture2d<float> texDofNrm_DofLayer0 [[texture(3)]], sampler ssDofNrm_DofLayer1 [[sampler(0)]], sampler ssDofNrm_DepthTarget [[sampler(1)]], sampler ssDofNrm_DofLayer0 [[sampler(2)]], sampler ssDofNrm_SceneTarget [[sampler(3)]])
{
    RefDofMBNormalizePS_out out = {};
    float2 _58 = PER_BATCH.PS_ScreenSize.zw * 2.0;
    float2 _75 = in.in_var_TEXCOORD0.xy / CBPerViewGlobal.CV_HPosScale.xy;
    float2 _79 = _75 + (_58 * float2(-1.0));
    float4 _81 = texDofNrm_DofLayer0.sample(ssDofNrm_DofLayer0, _79);
    float _82 = _81.w;
    float4 _112 = (((texDofNrm_DofLayer1.sample(ssDofNrm_DofLayer1, _79) + texDofNrm_DofLayer1.sample(ssDofNrm_DofLayer1, (_75 + (_58 * float2(1.0, -1.0))))) + texDofNrm_DofLayer1.sample(ssDofNrm_DofLayer1, (_75 + (_58 * float2(-1.0, 1.0))))) + texDofNrm_DofLayer1.sample(ssDofNrm_DofLayer1, (_75 + _58))) * 0.25;
    float _113 = _112.w;
    float4 _126 = fast::clamp((float4(texDofNrm_DepthTarget.sample(ssDofNrm_DepthTarget, in.in_var_TEXCOORD0.xy).x * PER_BATCH.PS_NearFarClipDist.y) * PER_BATCH.vDofParamsFocus0.xzxz) + PER_BATCH.vDofParamsFocus0.ywyw, float4(0.0), float4(1.0));
    float _127 = _126.x;
    out.out_var_SV_Target0 = mix(mix(float4(texDofNrm_SceneTarget.sample(ssDofNrm_SceneTarget, in.in_var_TEXCOORD0.xy).xyz, 0.0), float4(_112.xyz / float3((_113 > 0.0) ? _113 : 1.0), 1.0), float4(fast::clamp(fast::clamp(_127 * _127, 0.0, 1.0) * PER_BATCH.vDofParamsFocus1.w, 0.0, 1.0))), float4(_81.xyz / float3((_82 > 0.0) ? _82 : 1.0), 1.0), float4(fast::clamp(sqrt(2.0 * _82), 0.0, 1.0)));
    return out;
}

