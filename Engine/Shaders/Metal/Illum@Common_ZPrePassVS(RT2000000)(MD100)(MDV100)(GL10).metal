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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

constant float _61 = {};
constant float4 _62 = {};

struct Common_ZPrePassVS_out
{
    float4 gl_Position [[position]];
};

struct Common_ZPrePassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex Common_ZPrePassVS_out Common_ZPrePassVS(Common_ZPrePassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_ZPrePassVS_out out = {};
    float4 _68 = float4(in.in_var_POSITION.xyz, 1.0);
    float4x4 _74 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _74[0] = CBPerDraw.CD_WorldMatrix[0];
    _74[1] = CBPerDraw.CD_WorldMatrix[1];
    _74[2] = CBPerDraw.CD_WorldMatrix[2];
    float _82 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _74[0].w = _82;
    float _87 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _88 = _74;
    _88[1].w = _87;
    float4x4 _93 = _88;
    _93[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _103 = (float3(_82, _87, _61) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _61)).xy;
    float _107 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _123 = windGridTex.sample(ssMaterialBilinearClamp, float4((_103 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _124 = _123.xy;
    float _125 = _123.x;
    float _127 = _123.y;
    float2 _140 = ((sin(((float2(_107, _107 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_103 * 0.125)) * 3.141592502593994140625) * float2((_125 * 0.008000000379979610443115234375) + (_127 * 0.00200000009499490261077880859375), (_127 * 0.008000000379979610443115234375) - (_125 * 0.00200000009499490261077880859375))) * 50.0) + _124;
    float4 _141 = float4(_140.x, _140.y, _62.z, _62.w);
    _141.z = length(_124) * 2.0;
    float3 _146 = _141.xyz * CBPerDraw.CD_CustomData.y;
    float _170 = in.in_var_POSITION.z * _146.z;
    float2 _176 = _68.xy + (float2(((float3x3(_74[0].xyz, _88[1].xyz, _93[2].xyz) * float3(_146.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_170 * _170));
    float3 _179 = fast::normalize(float3(_176.x, _176.y, _68.z)) * length(_68.xyz);
    out.gl_Position = (float4(_179.x, _179.y, _179.z, _68.w) * _93) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    return out;
}

