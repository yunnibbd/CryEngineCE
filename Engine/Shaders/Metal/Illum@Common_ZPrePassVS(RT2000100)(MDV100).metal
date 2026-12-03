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

constant float _67 = {};
constant float4 _68 = {};

struct Common_ZPrePassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct Common_ZPrePassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex Common_ZPrePassVS_out Common_ZPrePassVS(Common_ZPrePassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_ZPrePassVS_out out = {};
    float4 _75 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _78 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4x4 _84 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _84[0] = CBPerDraw.CD_WorldMatrix[0];
    _84[1] = CBPerDraw.CD_WorldMatrix[1];
    _84[2] = CBPerDraw.CD_WorldMatrix[2];
    float _92 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _84[0].w = _92;
    float _97 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _98 = _84;
    _98[1].w = _97;
    float4x4 _103 = _98;
    _103[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _113 = (float3(_92, _97, _67) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _67)).xy;
    float _117 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _133 = windGridTex.sample(ssMaterialBilinearClamp, float4((_113 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _134 = _133.xy;
    float _135 = _133.x;
    float _137 = _133.y;
    float2 _150 = ((sin(((float2(_117, _117 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_113 * 0.125)) * 3.141592502593994140625) * float2((_135 * 0.008000000379979610443115234375) + (_137 * 0.00200000009499490261077880859375), (_137 * 0.008000000379979610443115234375) - (_135 * 0.00200000009499490261077880859375))) * 50.0) + _134;
    float4 _151 = float4(_150.x, _150.y, _68.z, _68.w);
    _151.z = length(_134) * 2.0;
    float3 _156 = _151.xyz * CBPerDraw.CD_CustomData.y;
    float _180 = in.in_var_POSITION.z * _156.z;
    float2 _186 = _75.xy + (float2(((float3x3(_84[0].xyz, _98[1].xyz, _103[2].xyz) * float3(_156.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_180 * _180));
    float3 _189 = fast::normalize(float3(_186.x, _186.y, _75.z)) * length(_75.xyz);
    _78.w = PER_MATERIAL.CM_DetailTilingAndAlphaRef.z;
    out.gl_Position = (float4(_189.x, _189.y, _189.z, _75.w) * _103) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = _78;
    return out;
}

