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

constant float4 _85 = {};

struct Common_ZPrePassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct Common_ZPrePassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_ZPrePassVS_out Common_ZPrePassVS(Common_ZPrePassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_ZPrePassVS_out out = {};
    float4 _90 = in.in_var_TANGENT;
    float4 _91 = in.in_var_BITANGENT;
    float4 _95 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _98 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4 _101 = _90;
    _101.x = _90.x + 9.9999999747524270787835121154785e-07;
    _91.x = _91.x - 9.9999999747524270787835121154785e-07;
    float3 _110 = fast::normalize(cross(_101.xyz, _91.xyz)) * _90.w;
    float4x4 _116 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _116[0] = CBPerDraw.CD_WorldMatrix[0];
    _116[1] = CBPerDraw.CD_WorldMatrix[1];
    _116[2] = CBPerDraw.CD_WorldMatrix[2];
    float _124 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _116[0].w = _124;
    float _129 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _130 = _116;
    _130[1].w = _129;
    float _134 = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4x4 _135 = _130;
    _135[2].w = _134;
    float3 _138 = float3(_124, _129, _134) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _145 = _138.xy;
    float _149 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _165 = windGridTex.sample(ssMaterialBilinearClamp, float4((_145 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _166 = _165.xy;
    float _167 = _165.x;
    float _169 = _165.y;
    float2 _180 = sin(((float2(_149, _149 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_145 * 0.125)) * 3.141592502593994140625) * float2((_167 * 0.008000000379979610443115234375) + (_169 * 0.00200000009499490261077880859375), (_169 * 0.008000000379979610443115234375) - (_167 * 0.00200000009499490261077880859375));
    float2 _182 = (_180 * 50.0) + _166;
    float4 _183 = float4(_182.x, _182.y, _85.z, _85.w);
    _183.z = length(_166) * 2.0;
    float3 _191 = _183.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _213 = float3x3(_116[0].xyz, _130[1].xyz, _135[2].xyz);
    float3 _219 = _95.xyz;
    float _225 = in.in_var_COLOR.y + dot(_138, float3(2.0));
    float4 _242 = abs((fract(((((fract((float2(CBPerViewGlobal.CV_AnimGenParams.z) + float2(dot(_219, float3(_225)), _225)).xxyy * float4(1.97500002384185791015625, 0.7929999828338623046875, 0.375, 0.19300000369548797607421875)) * 2.0) - float4(1.0)) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.x) * (length(_180 + _166) * 0.300000011920928955078125)) + float4(0.5)) * 2.0) - float4(1.0));
    float3 _255 = _219 + ((_242.xz + _242.yw).xxy * float3(_110.xy * (in.in_var_COLOR.z * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.y), (1.0 - in.in_var_COLOR.x) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.z));
    float _258 = _255.z * _191.z;
    float2 _264 = _255.xy + (float2(((_213 * float3(_191.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_258 * _258));
    float3 _267 = fast::normalize(float3(_264.x, _264.y, _255.z)) * length(_255);
    float4 _269 = float4(_267.x, _267.y, _267.z, _95.w) * _135;
    _98.w = 1.0 + (precise::max(fast::clamp((abs(dot(fast::normalize(_269.xyz), _110 * _213)) * 4.0) + (-0.20000000298023223876953125), 0.0, 1.0), PER_MATERIAL._0CapOpacityFalloff_1_2_3) * (PER_MATERIAL.CM_DetailTilingAndAlphaRef.z - 1.0));
    out.gl_Position = _269 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = _98;
    return out;
}

