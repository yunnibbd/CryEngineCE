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
    char _m4_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m5_pad[32];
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

struct type_CBPerPassShadowGen
{
    float4 CP_ShadowGen_LightPos;
    float4 CP_ShadowGen_ViewPos;
    float4 CP_ShadowGen_DepthTestBias;
    float4 CP_ShadowGen_FrustumInfo;
    float4 CP_ShadowGen_VegetationAlphaClamp;
};

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

constant float _73 = {};
constant float4 _74 = {};

struct Common_SG_VS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float3 out_var_TEXCOORD1 [[user(locn1)]];
    float2 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct Common_SG_VS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(2)]], constant type_CBPerDraw& CBPerDraw [[buffer(3)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_SG_VS_out out = {};
    float4 _78 = in.in_var_TANGENT;
    float4 _79 = in.in_var_BITANGENT;
    float4 _83 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _89 = _78;
    _89.x = _78.x + 9.9999999747524270787835121154785e-07;
    _79.x = _79.x - 9.9999999747524270787835121154785e-07;
    float4x4 _98 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _98[0] = CBPerDraw.CD_WorldMatrix[0];
    _98[1] = CBPerDraw.CD_WorldMatrix[1];
    _98[2] = CBPerDraw.CD_WorldMatrix[2];
    float2 _112 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, _73).xy;
    float _116 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _132 = windGridTex.sample(ssMaterialBilinearClamp, float4((_112 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _133 = _132.xy;
    float _134 = _132.x;
    float _136 = _132.y;
    float2 _149 = ((sin(((float2(_116, _116 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_112 * 0.125)) * 3.141592502593994140625) * float2((_134 * 0.008000000379979610443115234375) + (_136 * 0.00200000009499490261077880859375), (_136 * 0.008000000379979610443115234375) - (_134 * 0.00200000009499490261077880859375))) * 50.0) + _133;
    float4 _150 = float4(_149.x, _149.y, _74.z, _74.w);
    _150.z = length(_133) * 2.0;
    float3 _155 = _150.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _168 = float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    float _176 = in.in_var_POSITION.z * _155.z;
    float2 _182 = _83.xy + (float2(((_168 * float3(_155.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_176 * _176));
    float3 _185 = fast::normalize(float3(_182.x, _182.y, _83.z)) * length(_83.xyz);
    float4 _188 = (float4(_185.x, _185.y, _185.z, _83.w) * _98) * CBPerViewGlobal.CV_ViewProjMatr;
    _188.z = (_188.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) * _188.w;
    out.gl_Position = _188;
    out.out_var_TEXCOORD0 = (PER_MATERIAL.CM_MatrixTCM * float4(in.in_var_TEXCOORD0, 0.0, 1.0)).xy;
    out.out_var_TEXCOORD1 = (cross(_89.xyz, _79.xyz) * _78.w) * _168;
    out.out_var_TEXCOORD2 = float2(0.0);
    return out;
}

