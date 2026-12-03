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

struct type_CBPerPassShadowGen
{
    float4 CP_ShadowGen_LightPos;
    float4 CP_ShadowGen_ViewPos;
    float4 CP_ShadowGen_DepthTestBias;
    float4 CP_ShadowGen_FrustumInfo;
    float4 CP_ShadowGen_VegetationAlphaClamp;
};

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

struct Common_SG_VS_out
{
    float out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct Common_SG_VS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]])
{
    Common_SG_VS_out out = {};
    float4x4 _56 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _56[0] = CBPerDraw.CD_WorldMatrix[0];
    _56[1] = CBPerDraw.CD_WorldMatrix[1];
    _56[2] = CBPerDraw.CD_WorldMatrix[2];
    _56[0].w = CBPerDraw.CD_WorldMatrix[0].w + CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _56[1].w = CBPerDraw.CD_WorldMatrix[1].w + CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _56[2].w = CBPerDraw.CD_WorldMatrix[2].w + CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4 _77 = (float4(in.in_var_POSITION.xyz, 1.0) * _56) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.gl_Position = _77;
    out.out_var_TEXCOORD0 = (_77.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    return out;
}

