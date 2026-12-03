#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vsParams[16];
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

struct SilhouettesVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

vertex SilhouettesVS_out SilhouettesVS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], uint gl_VertexIndex [[vertex_id]])
{
    SilhouettesVS_out out = {};
    float _50 = float((gl_VertexIndex << 1u) & 2u);
    bool _52 = gl_VertexIndex == 0u;
    float2 _60 = float2(_50, _52 ? 2.0 : 0.0);
    float2 _67 = _60 + ((float2(0.0, -1.0) * PER_BATCH.vsParams[0].x) * CBPerViewGlobal.CV_ScreenSize.zw);
    float2 _71 = _60 + ((float2(-1.0, 1.0) * PER_BATCH.vsParams[0].x) * CBPerViewGlobal.CV_ScreenSize.zw);
    float2 _75 = _60 + ((float2(1.0) * PER_BATCH.vsParams[0].x) * CBPerViewGlobal.CV_ScreenSize.zw);
    out.gl_Position = float4(float2(_50 * 2.0, _52 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = float4(_60.x, _60.y, float4(0.0).z, float4(0.0).w);
    out.out_var_TEXCOORD1 = float4(_67.x, _67.y, float4(0.0).z, float4(0.0).w);
    out.out_var_TEXCOORD2 = float4(_71.x, _71.y, float4(0.0).z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_75.x, _75.y, float4(0.0).z, float4(0.0).w);
    return out;
}

