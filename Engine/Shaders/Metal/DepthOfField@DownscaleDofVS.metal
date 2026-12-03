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

struct DownscaleDofVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_TEXCOORD5 [[user(locn5)]];
    float4 out_var_TEXCOORD6 [[user(locn6)]];
    float4 gl_Position [[position]];
};

vertex DownscaleDofVS_out DownscaleDofVS(constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    DownscaleDofVS_out out = {};
    float _49 = float((gl_VertexIndex << 1u) & 2u);
    bool _51 = gl_VertexIndex == 0u;
    float2 _59 = float2(_49, _51 ? 2.0 : 0.0);
    float4 _60 = _59.xyxy;
    out.gl_Position = float4(float2(_49 * 2.0, _51 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = _60 + ((float4(-1.0, -1.0, 1.0, 1.0) * CBPerViewGlobal.CV_ScreenSize.zwzw) * 0.5);
    out.out_var_TEXCOORD1 = _60 + ((float4(1.0, -1.0, -1.0, 1.0) * CBPerViewGlobal.CV_ScreenSize.zwzw) * 0.5);
    out.out_var_TEXCOORD2 = float4(_59.x, _59.y, float4(0.0).z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _60 + (float4(-1.0, 0.0, 1.0, 0.0) * CBPerViewGlobal.CV_ScreenSize.zwzw);
    out.out_var_TEXCOORD4 = _60 + (float4(0.0, -1.0, 0.0, 1.0) * CBPerViewGlobal.CV_ScreenSize.zwzw);
    out.out_var_TEXCOORD5 = _60 + (float4(1.0, 1.0, -1.0, -1.0) * CBPerViewGlobal.CV_ScreenSize.zwzw);
    out.out_var_TEXCOORD6 = _60 + (float4(-1.0, 1.0, 1.0, -1.0) * CBPerViewGlobal.CV_ScreenSize.zwzw);
    return out;
}

