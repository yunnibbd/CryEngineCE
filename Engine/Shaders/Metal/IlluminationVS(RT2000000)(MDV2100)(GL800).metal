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

constant float _77 = {};
constant float4 _78 = {};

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

vertex IlluminationVS_out IlluminationVS(IlluminationVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    IlluminationVS_out out = {};
    float4 _82 = in.in_var_TANGENT;
    float4 _83 = in.in_var_BITANGENT;
    float4 _87 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _90 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4 _93 = _82;
    _93.x = _82.x + 9.9999999747524270787835121154785e-07;
    _83.x = _83.x - 9.9999999747524270787835121154785e-07;
    float4x4 _108 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _108[0] = CBPerDraw.CD_WorldMatrix[0];
    _108[1] = CBPerDraw.CD_WorldMatrix[1];
    _108[2] = CBPerDraw.CD_WorldMatrix[2];
    float _116 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _108[0].w = _116;
    float _121 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _122 = _108;
    _122[1].w = _121;
    float4x4 _127 = _122;
    _127[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _133 = _87.xyz + ((fast::normalize(cross(_93.xyz, _83.xyz)) * _82.w) * CBPerViewGlobal.CV_DecalZFightingRemedy.z);
    float2 _143 = (float3(_116, _121, _77) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _77)).xy;
    float _147 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _163 = windGridTex.sample(ssMaterialBilinearClamp, float4((_143 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _164 = _163.xy;
    float _165 = _163.x;
    float _167 = _163.y;
    float2 _180 = ((sin(((float2(_147, _147 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_143 * 0.125)) * 3.141592502593994140625) * float2((_165 * 0.008000000379979610443115234375) + (_167 * 0.00200000009499490261077880859375), (_167 * 0.008000000379979610443115234375) - (_165 * 0.00200000009499490261077880859375))) * 50.0) + _164;
    float4 _181 = float4(_180.x, _180.y, _78.z, _78.w);
    _181.z = length(_164) * 2.0;
    float3 _186 = _181.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _202 = float3x3(_108[0].xyz, _122[1].xyz, _127[2].xyz);
    float _211 = _133.z * _186.z;
    float2 _217 = _133.xy + (float2(((_202 * float3(_186.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_211 * _211));
    float3 _220 = fast::normalize(float3(_217.x, _217.y, _133.z)) * length(_133.xyz);
    float4 _222 = float4(_220.x, _220.y, _220.z, _87.w) * _127;
    float4 _229 = ((_222 * CBPerViewGlobal.CV_ViewProjZeroMatr) * CBPerViewGlobal.CV_DecalZFightingRemedy.x) + CBPerViewGlobal.CV_DecalZFightingRemedy.wwyw;
    float3 _233 = fast::normalize(_83.xyz * _202);
    float4 _239 = float4(_222.x, _222.y, _222.z, float4(0.0).w);
    float2 _251 = (((_229.xy * float2(1.0, -1.0)) + _229.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _239.w = 1.0;
    out.gl_Position = _229;
    out.out_var_TEXCOORD0 = float4(_90.x, _90.y, in.in_var_TEXCOORD0.x, in.in_var_TEXCOORD0.y);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_93.xyz * _202), _82.w);
    out.out_var_TEXCOORD2 = float4(_233.x, _233.y, _233.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _239;
    out.out_var_TEXCOORD4 = float4(_251.x, _251.y, _229.z, _229.w);
    return out;
}

