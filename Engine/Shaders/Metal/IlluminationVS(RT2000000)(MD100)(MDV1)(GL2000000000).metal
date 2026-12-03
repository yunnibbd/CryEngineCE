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
    float4 out_var_COLOR0 [[user(locn5)]];
    float4 gl_Position [[position]];
};

struct IlluminationVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex IlluminationVS_out IlluminationVS(IlluminationVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]])
{
    IlluminationVS_out out = {};
    float4 _69 = in.in_var_TANGENT;
    float4 _70 = in.in_var_BITANGENT;
    float4 _74 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _81 = _69;
    _81.x = _69.x + 9.9999999747524270787835121154785e-07;
    _70.x = _70.x - 9.9999999747524270787835121154785e-07;
    float4x4 _96 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _96[0] = CBPerDraw.CD_WorldMatrix[0];
    _96[1] = CBPerDraw.CD_WorldMatrix[1];
    _96[2] = CBPerDraw.CD_WorldMatrix[2];
    _96[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _110 = _96;
    _110[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _115 = _110;
    _115[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _137 = _74.xyz + ((fast::normalize(cross(_81.xyz, _70.xyz)) * _69.w) * ((sin(((((in.in_var_POSITION.x + in.in_var_POSITION.y) + in.in_var_POSITION.z) * PER_MATERIAL.CM_DeformWave.w) + (PER_MATERIAL.CM_DeformWave.x * CBPerViewGlobal.CV_AnimGenParams.z)) * 3.141592502593994140625) * PER_MATERIAL.CM_DeformWave.y) + PER_MATERIAL.CM_DeformWave.z));
    float4 _139 = float4(_137.x, _137.y, _137.z, _74.w) * _115;
    float4 _140 = _139 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float3x3 _150 = float3x3(_96[0].xyz, _110[1].xyz, _115[2].xyz);
    float3 _154 = fast::normalize(_70.xyz * _150);
    float4 _160 = float4(_139.x, _139.y, _139.z, float4(0.0).w);
    float2 _172 = (((_140.xy * float2(1.0, -1.0)) + _140.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _160.w = 1.0;
    out.gl_Position = _140;
    out.out_var_TEXCOORD0 = PER_MATERIAL.CM_MatrixTCM * float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_81.xyz * _150), _69.w);
    out.out_var_TEXCOORD2 = float4(_154.x, _154.y, _154.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _160;
    out.out_var_TEXCOORD4 = float4(_172.x, _172.y, _140.z, _140.w);
    out.out_var_COLOR0 = in.in_var_COLOR.zyxw;
    return out;
}

