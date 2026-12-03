#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[496];
    float4x4 CM_MatrixTCM;
    float4 CM_DeformWave;
    float4 CM_DetailTilingAndAlphaRef;
    char _m3_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m4_pad[48];
    float _0EmittanceMapGamma_1_2_3;
    char _m5_pad[88];
    float2 _0_1SSSIndex_2_3;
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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

constant float4 _57 = {};

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct Common_ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]])
{
    Common_ZPassVS_out out = {};
    float4 _61 = in.in_var_TANGENT;
    float4 _62 = in.in_var_BITANGENT;
    float4 _66 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _72 = _61;
    _72.x = _61.x + 9.9999999747524270787835121154785e-07;
    _62.x = _62.x - 9.9999999747524270787835121154785e-07;
    float3 _81 = fast::normalize(cross(_72.xyz, _62.xyz)) * _61.w;
    float4x4 _87 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _87[0] = CBPerDraw.CD_WorldMatrix[0];
    _87[1] = CBPerDraw.CD_WorldMatrix[1];
    _87[2] = CBPerDraw.CD_WorldMatrix[2];
    _87[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _101 = _87;
    _101[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _106 = _101;
    _106[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _128 = _66.xyz + (_81 * ((sin(((((in.in_var_POSITION.x + in.in_var_POSITION.y) + in.in_var_POSITION.z) * PER_MATERIAL.CM_DeformWave.w) + (PER_MATERIAL.CM_DeformWave.x * CBPerViewGlobal.CV_AnimGenParams.z)) * 3.141592502593994140625) * PER_MATERIAL.CM_DeformWave.y) + PER_MATERIAL.CM_DeformWave.z));
    float3x3 _138 = float3x3(_87[0].xyz, _101[1].xyz, _106[2].xyz);
    float3 _140 = _62.xyz * _138;
    float3 _141 = _81 * _138;
    float4 _144;
    _144.w = PER_MATERIAL.CM_DetailTilingAndAlphaRef.z;
    out.gl_Position = (float4(_128.x, _128.y, _128.z, _66.w) * _106) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_72.xyz * _138, _61.w);
    out.out_var_TEXCOORD2 = float4(_140.x, _140.y, _140.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_141.x, _141.y, _141.z, _144.w);
    return out;
}

