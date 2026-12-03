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
    float _0CapOpacityFalloff_1_2_3;
    float4 TransmittanceColor;
    float2 _0NormalViewDependency_1BackDiffuseMultiplier_2_3;
    char _m7_pad[40];
    float _0VertexAlphaBlendFactor_1_2_3;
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

constant float4 _61 = {};

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_COLOR0 [[user(locn4)]];
    float3 out_var_TEXCOORD4 [[user(locn5)]];
    float4 gl_Position [[position]];
};

struct Common_ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]])
{
    Common_ZPassVS_out out = {};
    float4 _66 = in.in_var_TANGENT;
    float4 _67 = in.in_var_BITANGENT;
    float4 _71 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _77 = _66;
    _77.x = _66.x + 9.9999999747524270787835121154785e-07;
    _67.x = _67.x - 9.9999999747524270787835121154785e-07;
    float4x4 _92 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _92[0] = CBPerDraw.CD_WorldMatrix[0];
    _92[1] = CBPerDraw.CD_WorldMatrix[1];
    _92[2] = CBPerDraw.CD_WorldMatrix[2];
    _92[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _106 = _92;
    _106[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _111 = _106;
    _111[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _116 = (float4(_71.x, _71.y, _71.z, _71.w) * _111).xyz;
    float3 _117 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3x3 _125 = float3x3(_92[0].xyz, _106[1].xyz, _111[2].xyz);
    float3 _127 = _67.xyz * _125;
    float3 _128 = (fast::normalize(cross(_77.xyz, _67.xyz)) * _66.w) * _125;
    float4 _143;
    _143.w = 1.0 + (precise::max(fast::clamp((abs(dot(fast::normalize(_116), _128)) * 4.0) + (-0.20000000298023223876953125), 0.0, 1.0), PER_MATERIAL._0CapOpacityFalloff_1_2_3) * (PER_MATERIAL.CM_DetailTilingAndAlphaRef.z - 1.0));
    float3 _154 = float3(mix(1.0, in.in_var_COLOR.w, PER_MATERIAL._0VertexAlphaBlendFactor_1_2_3));
    out.gl_Position = (_71 * _111) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_77.xyz * _125, _66.w);
    out.out_var_TEXCOORD2 = float4(_127.x, _127.y, _127.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_128.x, _128.y, _128.z, _143.w);
    out.out_var_COLOR0 = float4(_154.x, _154.y, _154.z, in.in_var_COLOR.w);
    out.out_var_TEXCOORD4 = (_116 + _117) - _117;
    return out;
}

