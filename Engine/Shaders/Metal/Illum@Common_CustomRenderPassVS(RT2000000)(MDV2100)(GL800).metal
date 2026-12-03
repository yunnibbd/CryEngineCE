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

constant float _78 = {};
constant float4 _79 = {};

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

vertex Common_CustomRenderPassVS_out Common_CustomRenderPassVS(Common_CustomRenderPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_CustomRenderPassVS_out out = {};
    float4 _83 = in.in_var_TANGENT;
    float4 _84 = in.in_var_BITANGENT;
    float4 _88 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _91 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4 _94 = _83;
    _94.x = _83.x + 9.9999999747524270787835121154785e-07;
    _84.x = _84.x - 9.9999999747524270787835121154785e-07;
    float4x4 _111 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _111[0] = CBPerDraw.CD_WorldMatrix[0];
    _111[1] = CBPerDraw.CD_WorldMatrix[1];
    _111[2] = CBPerDraw.CD_WorldMatrix[2];
    float _119 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _111[0].w = _119;
    float _124 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _125 = _111;
    _125[1].w = _124;
    float _129 = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4x4 _130 = _125;
    _130[2].w = _129;
    float3 _136 = _88.xyz + ((fast::normalize(cross(_94.xyz, _84.xyz)) * _83.w) * CBPerViewGlobal.CV_DecalZFightingRemedy.z);
    float2 _146 = (float3(_119, _124, _78) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _78)).xy;
    float _150 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _166 = windGridTex.sample(ssMaterialBilinearClamp, float4((_146 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _167 = _166.xy;
    float _168 = _166.x;
    float _170 = _166.y;
    float2 _183 = ((sin(((float2(_150, _150 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_146 * 0.125)) * 3.141592502593994140625) * float2((_168 * 0.008000000379979610443115234375) + (_170 * 0.00200000009499490261077880859375), (_170 * 0.008000000379979610443115234375) - (_168 * 0.00200000009499490261077880859375))) * 50.0) + _167;
    float4 _184 = float4(_183.x, _183.y, _79.z, _79.w);
    _184.z = length(_167) * 2.0;
    float3 _189 = _184.xyz * CBPerDraw.CD_CustomData.y;
    float _214 = _136.z * _189.z;
    float2 _220 = _136.xy + (float2(((float3x3(_111[0].xyz, _125[1].xyz, _130[2].xyz) * float3(_189.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_214 * _214));
    float3 _223 = fast::normalize(float3(_220.x, _220.y, _136.z)) * length(_136.xyz);
    float4 _225 = float4(_223.x, _223.y, _223.z, _88.w) * _130;
    float4 _232 = ((_225 * CBPerViewGlobal.CV_ViewProjZeroMatr) * CBPerViewGlobal.CV_DecalZFightingRemedy.x) + CBPerViewGlobal.CV_DecalZFightingRemedy.wwyw;
    _91.z = _232.w;
    _91.w = fract(length(float3(_119, _124, _129) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w))) + 0.00999999977648258209228515625;
    float2 _254 = (((_232.xy * float2(1.0, -1.0)) + _232.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    out.gl_Position = _232;
    out.out_var_TEXCOORD0 = _91;
    out.out_var_TEXCOORD1_centroid = float4(_254.x, _254.y, _232.z, _232.w);
    out.out_var_TEXCOORD2 = CBPerDraw.CD_CustomData1;
    out.out_var_TEXCOORD3 = float4(_225.x, _225.y, _225.z, float4(0.0).w);
    return out;
}

