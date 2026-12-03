#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[496];
    float4x4 CM_MatrixTCM;
    float4 CM_DeformWave;
    char _m2_pad[32];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float _0EmittanceMapGamma_1_2_3;
    char _m4_pad[88];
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

struct IlluminationVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 gl_Position [[position]];
};

struct IlluminationVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex IlluminationVS_out IlluminationVS(IlluminationVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]])
{
    IlluminationVS_out out = {};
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
    float3 _133 = _71.xyz + ((fast::normalize(cross(_77.xyz, _67.xyz)) * _66.w) * ((sin(((((in.in_var_POSITION.x + in.in_var_POSITION.y) + in.in_var_POSITION.z) * PER_MATERIAL.CM_DeformWave.w) + (PER_MATERIAL.CM_DeformWave.x * CBPerViewGlobal.CV_AnimGenParams.z)) * 3.141592502593994140625) * PER_MATERIAL.CM_DeformWave.y) + PER_MATERIAL.CM_DeformWave.z));
    float4 _135 = float4(_133.x, _133.y, _133.z, _71.w) * _111;
    float4 _136 = _135 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float3x3 _143 = float3x3(_92[0].xyz, _106[1].xyz, _111[2].xyz);
    float3 _147 = fast::normalize(_67.xyz * _143);
    float4 _153 = float4(_135.x, _135.y, _135.z, float4(0.0).w);
    float2 _165 = (((_136.xy * float2(1.0, -1.0)) + _136.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _153.w = 1.0;
    out.gl_Position = _136;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_77.xyz * _143), _66.w);
    out.out_var_TEXCOORD2 = float4(_147.x, _147.y, _147.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _153;
    out.out_var_TEXCOORD4 = float4(_165.x, _165.y, _136.z, _136.w);
    return out;
}

