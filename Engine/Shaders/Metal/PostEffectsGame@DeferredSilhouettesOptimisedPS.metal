#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psParams[16];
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

struct DeferredSilhouettesOptimisedPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DeferredSilhouettesOptimisedPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment DeferredSilhouettesOptimisedPS_out DeferredSilhouettesOptimisedPS(DeferredSilhouettesOptimisedPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> SolidFillBufferTex [[texture(0)]], sampler SolidFillBufferSampler [[sampler(0)]])
{
    DeferredSilhouettesOptimisedPS_out out = {};
    float4 _118;
    do
    {
        float4 _68 = SolidFillBufferTex.sample(SolidFillBufferSampler, in.in_var_TEXCOORD0.xy, level(0.0));
        if (_68.w <= 0.0)
        {
            _118 = _68;
            break;
        }
        float _97 = 1.0 - dot(abs(_68.www - float3(SolidFillBufferTex.sample(SolidFillBufferSampler, in.in_var_TEXCOORD1.xy, level(0.0)).w, SolidFillBufferTex.sample(SolidFillBufferSampler, in.in_var_TEXCOORD2.xy, level(0.0)).w, SolidFillBufferTex.sample(SolidFillBufferSampler, in.in_var_TEXCOORD3.xy, level(0.0)).w)), float3(PER_BATCH.psParams[0].z));
        _118 = (_68 * (PER_BATCH.psParams[0].w + ((1.0 - (_97 * _97)) * PER_BATCH.psParams[0].y))) * ((PER_BATCH.psParams[0].x * ((fract((in.in_var_TEXCOORD0.y * CBPerViewGlobal.CV_ScreenSize.y) * 0.5) > 0.5) ? 1.2000000476837158203125 : 0.800000011920928955078125)) * fast::clamp(1.0 - length(in.in_var_TEXCOORD0.xy - float2(0.5)), 0.0, 1.0));
        break;
    } while(false);
    out.out_var_SV_Target0 = _118;
    return out;
}

