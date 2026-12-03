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

constant float _84 = {};
constant float4 _85 = {};

struct VegetationVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_TEXCOORD5 [[user(locn5)]];
    float4 gl_Position [[position]];
};

struct VegetationVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex VegetationVS_out VegetationVS(VegetationVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    VegetationVS_out out = {};
    float4 _90 = in.in_var_TANGENT;
    float4 _91 = in.in_var_BITANGENT;
    float4 _95 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _101 = _90;
    _101.x = _90.x + 9.9999999747524270787835121154785e-07;
    _91.x = _91.x - 9.9999999747524270787835121154785e-07;
    float4x4 _116 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _116[0] = CBPerDraw.CD_WorldMatrix[0];
    _116[1] = CBPerDraw.CD_WorldMatrix[1];
    _116[2] = CBPerDraw.CD_WorldMatrix[2];
    float _124 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _116[0].w = _124;
    float _129 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _130 = _116;
    _130[1].w = _129;
    float4x4 _135 = _130;
    _135[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _145 = (float3(_124, _129, _84) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _84)).xy;
    float _149 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _165 = windGridTex.sample(ssMaterialBilinearClamp, float4((_145 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _166 = _165.xy;
    float _167 = _165.x;
    float _169 = _165.y;
    float2 _182 = ((sin(((float2(_149, _149 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_145 * 0.125)) * 3.141592502593994140625) * float2((_167 * 0.008000000379979610443115234375) + (_169 * 0.00200000009499490261077880859375), (_169 * 0.008000000379979610443115234375) - (_167 * 0.00200000009499490261077880859375))) * 50.0) + _166;
    float4 _183 = float4(_182.x, _182.y, _85.z, _85.w);
    _183.z = length(_166) * 2.0;
    float3 _188 = _183.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _204 = float3x3(_116[0].xyz, _130[1].xyz, _135[2].xyz);
    float _212 = in.in_var_POSITION.z * _188.z;
    float2 _218 = _95.xy + (float2(((_204 * float3(_188.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_212 * _212));
    float3 _221 = fast::normalize(float3(_218.x, _218.y, _95.z)) * length(_95.xyz);
    float4 _223 = float4(_221.x, _221.y, _221.z, _95.w) * _135;
    float4 _224 = _223 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float2 _236 = (((_224.xy * float2(1.0, -1.0)) + _224.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3 _241 = fast::normalize(_91.xyz * _204);
    float4 _252 = float4(_241.x, _241.y, _241.z, float4(0.0).w);
    float4 _257 = float4(0.0);
    _257.w = mix(1.0, in.in_var_COLOR.w, PER_MATERIAL._0VertexAlphaBlendFactor_1_2_3);
    _252.w = 1.0 + (precise::max(fast::clamp((abs(dot(fast::normalize((_223.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).xyz), fast::normalize((fast::normalize(cross(_101.xyz, _91.xyz)) * _90.w) * _204))) * 4.0) + (-0.20000000298023223876953125), 0.0, 1.0), PER_MATERIAL._0CapOpacityFalloff_1_2_3) * (PER_MATERIAL.CM_DetailTilingAndAlphaRef.z - 1.0));
    out.gl_Position = _224;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_223.x, _223.y, _223.z, float4(0.0).w);
    out.out_var_TEXCOORD2 = float4(_236.x, _236.y, _224.z, _224.w);
    out.out_var_TEXCOORD3 = _257;
    out.out_var_TEXCOORD4 = float4(fast::normalize(_101.xyz * _204), _90.w);
    out.out_var_TEXCOORD5 = _252;
    return out;
}

