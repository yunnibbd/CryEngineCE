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
    float2 _0EmittanceMapGamma_1ObmDisplacement_2_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m6_pad[48];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

constant float _78 = {};
constant float4 _79 = {};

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
    float4 _86 = in.in_var_TANGENT;
    float4 _87 = in.in_var_BITANGENT;
    float4 _91 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _98 = _86;
    _98.x = _86.x + 9.9999999747524270787835121154785e-07;
    _87.x = _87.x - 9.9999999747524270787835121154785e-07;
    float4x4 _113 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _113[0] = CBPerDraw.CD_WorldMatrix[0];
    _113[1] = CBPerDraw.CD_WorldMatrix[1];
    _113[2] = CBPerDraw.CD_WorldMatrix[2];
    float _121 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _113[0].w = _121;
    float _126 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _127 = _113;
    _127[1].w = _126;
    float4x4 _132 = _127;
    _132[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _142 = (float3(_121, _126, _78) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _78)).xy;
    float _146 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _162 = windGridTex.sample(ssMaterialBilinearClamp, float4((_142 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _163 = _162.xy;
    float _164 = _162.x;
    float _166 = _162.y;
    float2 _179 = ((sin(((float2(_146, _146 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_142 * 0.125)) * 3.141592502593994140625) * float2((_164 * 0.008000000379979610443115234375) + (_166 * 0.00200000009499490261077880859375), (_166 * 0.008000000379979610443115234375) - (_164 * 0.00200000009499490261077880859375))) * 50.0) + _163;
    float4 _180 = float4(_179.x, _179.y, _79.z, _79.w);
    _180.z = length(_163) * 2.0;
    float3 _185 = _180.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _201 = float3x3(_113[0].xyz, _127[1].xyz, _132[2].xyz);
    float _209 = in.in_var_POSITION.z * _185.z;
    float2 _215 = _91.xy + (float2(((_201 * float3(_185.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_209 * _209));
    float3 _218 = fast::normalize(float3(_215.x, _215.y, _91.z)) * length(_91.xyz);
    float4 _220 = float4(_218.x, _218.y, _218.z, _91.w) * _132;
    float3 _223 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3 _226 = _87.xyz * _201;
    float3 _227 = (fast::normalize(cross(_98.xyz, _87.xyz)) * _86.w) * _201;
    out.gl_Position = _220 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = PER_MATERIAL.CM_MatrixTCM * float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_98.xyz * _201, _86.w);
    out.out_var_TEXCOORD2 = float4(_226.x, _226.y, _226.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_227.x, _227.y, _227.z, float4(0.0).w);
    out.out_var_COLOR0 = in.in_var_COLOR.zyxw;
    out.out_var_TEXCOORD4 = (_220.xyz + _223) - _223;
    return out;
}

