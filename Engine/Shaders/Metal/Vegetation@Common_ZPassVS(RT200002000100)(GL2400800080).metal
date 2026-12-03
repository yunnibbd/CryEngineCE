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
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m8_pad[16];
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

constant float4 _62 = {};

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
    float4 _67 = in.in_var_TANGENT;
    float4 _68 = in.in_var_BITANGENT;
    float4 _72 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _78 = _67;
    _78.x = _67.x + 9.9999999747524270787835121154785e-07;
    _68.x = _68.x - 9.9999999747524270787835121154785e-07;
    float4x4 _93 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _93[0] = CBPerDraw.CD_WorldMatrix[0];
    _93[1] = CBPerDraw.CD_WorldMatrix[1];
    _93[2] = CBPerDraw.CD_WorldMatrix[2];
    _93[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _107 = _93;
    _107[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _112 = _107;
    _112[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _117 = (float4(_72.x, _72.y, _72.z, _72.w) * _112).xyz;
    float3 _118 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3x3 _126 = float3x3(_93[0].xyz, _107[1].xyz, _112[2].xyz);
    float3 _128 = _68.xyz * _126;
    float3 _129 = (fast::normalize(cross(_78.xyz, _68.xyz)) * _67.w) * _126;
    float4 _144;
    _144.w = 1.0 + (precise::max(fast::clamp((abs(dot(fast::normalize(_117), _129)) * 4.0) + (-0.20000000298023223876953125), 0.0, 1.0), PER_MATERIAL._0CapOpacityFalloff_1_2_3) * (PER_MATERIAL.CM_DetailTilingAndAlphaRef.z - 1.0));
    float3 _155 = float3(mix(1.0, in.in_var_COLOR.w, PER_MATERIAL._0VertexAlphaBlendFactor_1_2_3));
    out.gl_Position = (_72 * _112) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_78.xyz * _126, _67.w);
    out.out_var_TEXCOORD2 = float4(_128.x, _128.y, _128.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_129.x, _129.y, _129.z, _144.w);
    out.out_var_COLOR0 = float4(_155.x, _155.y, _155.z, in.in_var_COLOR.w);
    out.out_var_TEXCOORD4 = (_117 + _118) - _118;
    return out;
}

