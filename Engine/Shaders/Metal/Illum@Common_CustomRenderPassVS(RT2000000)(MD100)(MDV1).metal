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

struct Common_CustomRenderPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1_centroid [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct Common_CustomRenderPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_CustomRenderPassVS_out Common_CustomRenderPassVS(Common_CustomRenderPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]])
{
    Common_CustomRenderPassVS_out out = {};
    float4 _65 = in.in_var_TANGENT;
    float4 _66 = in.in_var_BITANGENT;
    float4 _70 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _76 = _65;
    _76.x = _65.x + 9.9999999747524270787835121154785e-07;
    _66.x = _66.x - 9.9999999747524270787835121154785e-07;
    float4x4 _93 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _93[0] = CBPerDraw.CD_WorldMatrix[0];
    _93[1] = CBPerDraw.CD_WorldMatrix[1];
    _93[2] = CBPerDraw.CD_WorldMatrix[2];
    float _101 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _93[0].w = _101;
    float _106 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _93[1].w = _106;
    float _111 = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    _93[2].w = _111;
    float3 _134 = _70.xyz + ((fast::normalize(cross(_76.xyz, _66.xyz)) * _65.w) * ((sin(((((in.in_var_POSITION.x + in.in_var_POSITION.y) + in.in_var_POSITION.z) * PER_MATERIAL.CM_DeformWave.w) + (PER_MATERIAL.CM_DeformWave.x * CBPerViewGlobal.CV_AnimGenParams.z)) * 3.141592502593994140625) * PER_MATERIAL.CM_DeformWave.y) + PER_MATERIAL.CM_DeformWave.z));
    float4 _136 = float4(_134.x, _134.y, _134.z, _70.w) * _93;
    float4 _137 = _136 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float4 _141 = PER_MATERIAL.CM_MatrixTCM * float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    _141.z = _137.w;
    _141.w = fract(length(float3(_101, _106, _111) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w))) + 0.00999999977648258209228515625;
    float2 _162 = (((_137.xy * float2(1.0, -1.0)) + _137.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    out.gl_Position = _137;
    out.out_var_TEXCOORD0 = _141;
    out.out_var_TEXCOORD1_centroid = float4(_162.x, _162.y, _137.z, _137.w);
    out.out_var_TEXCOORD2 = CBPerDraw.CD_CustomData1;
    out.out_var_TEXCOORD3 = float4(_136.x, _136.y, _136.z, float4(0.0).w);
    return out;
}

