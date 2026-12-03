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

constant float _74 = {};
constant float4 _75 = {};

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float3 out_var_TEXCOORD4 [[user(locn4)]];
    float4 gl_Position [[position]];
};

struct Common_ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_ZPassVS_out out = {};
    float4 _81 = in.in_var_TANGENT;
    float4 _82 = in.in_var_BITANGENT;
    float4 _86 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _89 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4 _92 = _81;
    _92.x = _81.x + 9.9999999747524270787835121154785e-07;
    _82.x = _82.x - 9.9999999747524270787835121154785e-07;
    float3 _101 = fast::normalize(cross(_92.xyz, _82.xyz)) * _81.w;
    float4x4 _107 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _107[0] = CBPerDraw.CD_WorldMatrix[0];
    _107[1] = CBPerDraw.CD_WorldMatrix[1];
    _107[2] = CBPerDraw.CD_WorldMatrix[2];
    float _115 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _107[0].w = _115;
    float _120 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _121 = _107;
    _121[1].w = _120;
    float4x4 _126 = _121;
    _126[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _132 = _86.xyz + (_101 * CBPerViewGlobal.CV_DecalZFightingRemedy.z);
    float2 _142 = (float3(_115, _120, _74) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _74)).xy;
    float _146 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _162 = windGridTex.sample(ssMaterialBilinearClamp, float4((_142 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _163 = _162.xy;
    float _164 = _162.x;
    float _166 = _162.y;
    float2 _179 = ((sin(((float2(_146, _146 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_142 * 0.125)) * 3.141592502593994140625) * float2((_164 * 0.008000000379979610443115234375) + (_166 * 0.00200000009499490261077880859375), (_166 * 0.008000000379979610443115234375) - (_164 * 0.00200000009499490261077880859375))) * 50.0) + _163;
    float4 _180 = float4(_179.x, _179.y, _75.z, _75.w);
    _180.z = length(_163) * 2.0;
    float3 _185 = _180.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _201 = float3x3(_107[0].xyz, _121[1].xyz, _126[2].xyz);
    float _210 = _132.z * _185.z;
    float2 _216 = _132.xy + (float2(((_201 * float3(_185.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_210 * _210));
    float3 _219 = fast::normalize(float3(_216.x, _216.y, _132.z)) * length(_132.xyz);
    float4 _221 = float4(_219.x, _219.y, _219.z, _86.w) * _126;
    float3 _230 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3 _233 = _82.xyz * _201;
    float3 _234 = _101 * _201;
    out.gl_Position = ((_221 * CBPerViewGlobal.CV_ViewProjZeroMatr) * CBPerViewGlobal.CV_DecalZFightingRemedy.x) + CBPerViewGlobal.CV_DecalZFightingRemedy.wwyw;
    out.out_var_TEXCOORD0 = float4(_89.x, _89.y, _89.x, _89.y);
    out.out_var_TEXCOORD1 = float4(_92.xyz * _201, _81.w);
    out.out_var_TEXCOORD2 = float4(_233.x, _233.y, _233.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_234.x, _234.y, _234.z, float4(0.0).w);
    out.out_var_TEXCOORD4 = (_221.xyz + _230) - _230;
    return out;
}

