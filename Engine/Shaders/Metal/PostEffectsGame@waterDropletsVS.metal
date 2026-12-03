#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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

struct waterDropletsVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

vertex waterDropletsVS_out waterDropletsVS(constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    waterDropletsVS_out out = {};
    float _42 = float((gl_VertexIndex << 1u) & 2u);
    bool _44 = gl_VertexIndex == 0u;
    float2 _52 = float2(_42, _44 ? 2.0 : 0.0);
    float2 _53 = _52 * 0.5;
    float2 _60 = ((_52 * float2(1.0, 0.25)) * 0.5) + float2(0.0, -CBPerViewGlobal.CV_AnimGenParams.w);
    float4 _61 = float4(_53.x, _53.y, _60.x, _60.y);
    _61.z = _60.x + (((sin(CBPerViewGlobal.CV_AnimGenParams.w) + sin(CBPerViewGlobal.CV_AnimGenParams.w * 0.5)) * 0.5) + 0.5);
    out.gl_Position = float4(float2(_42 * 2.0, _44 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = _52;
    out.out_var_TEXCOORD1 = _61;
    return out;
}

