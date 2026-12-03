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

struct waterFlowVS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

vertex waterFlowVS_out waterFlowVS(constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], uint gl_VertexIndex [[vertex_id]])
{
    waterFlowVS_out out = {};
    float _52 = float((gl_VertexIndex << 1u) & 2u);
    bool _54 = gl_VertexIndex == 0u;
    float2 _62 = float2(_52, _54 ? 2.0 : 0.0);
    float2 _72 = ((_62 * float2(1.0, 0.5)) * 0.25) + ((float2(0.0, CBPerViewGlobal.CV_AnimGenParams.w * (-0.699999988079071044921875)) * 0.20000000298023223876953125) * 0.5);
    float2 _75 = float2(0.0, -CBPerViewGlobal.CV_AnimGenParams.w);
    float2 _78 = ((_62 * float2(1.25, 0.100000001490116119384765625)) * 0.25) + ((_75 * 0.89999997615814208984375) * 0.75);
    float2 _80 = _62 * 0.125;
    float2 _83 = ((_80 * 0.5) * 2.0) - _75;
    float2 _88 = ((_80 * 0.4000000059604644775390625) * 2.0) + float2(0.0, CBPerViewGlobal.CV_AnimGenParams.w * (-1.10000002384185791015625));
    out.gl_Position = float4(float2(_52 * 2.0, _54 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0);
    out.out_var_TEXCOORD0 = _62;
    out.out_var_TEXCOORD1 = float4(_72.x, _72.y, _78.x, _78.y);
    out.out_var_TEXCOORD2 = float4(_83.x, _83.y, _88.x, _88.y);
    return out;
}

