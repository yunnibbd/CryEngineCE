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

constant float4 _92 = {};
constant float4 _93 = {};

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_COLOR0 [[user(locn4)]];
    float3 out_var_TEXCOORD4 [[user(locn5)]];
    float4 gl_Position [[position]];
};

struct Common_ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_ZPassVS_out out = {};
    float4 _98 = in.in_var_TANGENT;
    float4 _99 = in.in_var_BITANGENT;
    float4 _103 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _109 = _98;
    _109.x = _98.x + 9.9999999747524270787835121154785e-07;
    _99.x = _99.x - 9.9999999747524270787835121154785e-07;
    float3 _118 = fast::normalize(cross(_109.xyz, _99.xyz)) * _98.w;
    float4x4 _124 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _124[0] = CBPerDraw.CD_WorldMatrix[0];
    _124[1] = CBPerDraw.CD_WorldMatrix[1];
    _124[2] = CBPerDraw.CD_WorldMatrix[2];
    float _132 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _124[0].w = _132;
    float _137 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _138 = _124;
    _138[1].w = _137;
    float _142 = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4x4 _143 = _138;
    _143[2].w = _142;
    float3 _145 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3 _146 = float3(_132, _137, _142) + _145;
    float2 _153 = _146.xy;
    float _157 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _173 = windGridTex.sample(ssMaterialBilinearClamp, float4((_153 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _174 = _173.xy;
    float _175 = _173.x;
    float _177 = _173.y;
    float2 _188 = sin(((float2(_157, _157 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_153 * 0.125)) * 3.141592502593994140625) * float2((_175 * 0.008000000379979610443115234375) + (_177 * 0.00200000009499490261077880859375), (_177 * 0.008000000379979610443115234375) - (_175 * 0.00200000009499490261077880859375));
    float2 _190 = (_188 * 50.0) + _174;
    float4 _191 = float4(_190.x, _190.y, _92.z, _92.w);
    _191.z = length(_174) * 2.0;
    float3 _199 = _191.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _221 = float3x3(_124[0].xyz, _138[1].xyz, _143[2].xyz);
    float3 _227 = _103.xyz;
    float _233 = in.in_var_COLOR.y + dot(_146, float3(2.0));
    float4 _250 = abs((fract(((((fract((float2(CBPerViewGlobal.CV_AnimGenParams.z) + float2(dot(_227, float3(_233)), _233)).xxyy * float4(1.97500002384185791015625, 0.7929999828338623046875, 0.375, 0.19300000369548797607421875)) * 2.0) - float4(1.0)) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.x) * (length(_188 + _174) * 0.300000011920928955078125)) + float4(0.5)) * 2.0) - float4(1.0));
    float3 _263 = _227 + ((_250.xz + _250.yw).xxy * float3(_118.xy * (in.in_var_COLOR.z * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.y), (1.0 - in.in_var_COLOR.x) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.z));
    float _266 = _263.z * _199.z;
    float2 _272 = _263.xy + (float2(((_221 * float3(_199.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_266 * _266));
    float3 _275 = fast::normalize(float3(_272.x, _272.y, _263.z)) * length(_263);
    float4 _277 = float4(_275.x, _275.y, _275.z, _103.w) * _143;
    float3 _279 = _277.xyz;
    float3 _282 = _99.xyz * _221;
    float3 _283 = _118 * _221;
    float4 _298;
    _298.w = 1.0 + (precise::max(fast::clamp((abs(dot(fast::normalize(_279), _283)) * 4.0) + (-0.20000000298023223876953125), 0.0, 1.0), PER_MATERIAL._0CapOpacityFalloff_1_2_3) * (PER_MATERIAL.CM_DetailTilingAndAlphaRef.z - 1.0));
    float3 _309 = float3(mix(1.0, in.in_var_COLOR.w, PER_MATERIAL._0VertexAlphaBlendFactor_1_2_3));
    out.gl_Position = _277 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_109.xyz * _221, _98.w);
    out.out_var_TEXCOORD2 = float4(_282.x, _282.y, _282.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_283.x, _283.y, _283.z, _298.w);
    out.out_var_COLOR0 = float4(_309.x, _309.y, _309.z, in.in_var_COLOR.w);
    out.out_var_TEXCOORD4 = (_279 + _145) - _145;
    return out;
}

