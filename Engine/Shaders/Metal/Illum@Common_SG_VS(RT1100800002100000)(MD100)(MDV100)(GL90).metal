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

constant float _75 = {};
constant float4 _76 = {};

struct Common_SG_VS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float out_var_TEXCOORD1 [[user(locn1)]];
    float3 out_var_TEXCOORD2 [[user(locn2)]];
    float2 out_var_TEXCOORD3 [[user(locn3)]];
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
    float4 _80 = in.in_var_TANGENT;
    float4 _81 = in.in_var_BITANGENT;
    float4 _85 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _91 = _80;
    _91.x = _80.x + 9.9999999747524270787835121154785e-07;
    _81.x = _81.x - 9.9999999747524270787835121154785e-07;
    float4x4 _100 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _100[0] = CBPerDraw.CD_WorldMatrix[0];
    _100[1] = CBPerDraw.CD_WorldMatrix[1];
    _100[2] = CBPerDraw.CD_WorldMatrix[2];
    float2 _114 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, _75).xy;
    float _118 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _134 = windGridTex.sample(ssMaterialBilinearClamp, float4((_114 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _135 = _134.xy;
    float _136 = _134.x;
    float _138 = _134.y;
    float2 _151 = ((sin(((float2(_118, _118 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_114 * 0.125)) * 3.141592502593994140625) * float2((_136 * 0.008000000379979610443115234375) + (_138 * 0.00200000009499490261077880859375), (_138 * 0.008000000379979610443115234375) - (_136 * 0.00200000009499490261077880859375))) * 50.0) + _135;
    float4 _152 = float4(_151.x, _151.y, _76.z, _76.w);
    _152.z = length(_135) * 2.0;
    float3 _157 = _152.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _170 = float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    float _178 = in.in_var_POSITION.z * _157.z;
    float2 _184 = _85.xy + (float2(((_170 * float3(_157.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_178 * _178));
    float3 _187 = fast::normalize(float3(_184.x, _184.y, _85.z)) * length(_85.xyz);
    float4 _190 = (float4(_187.x, _187.y, _187.z, _85.w) * _100) * CBPerViewGlobal.CV_ViewProjMatr;
    out.gl_Position = _190;
    out.out_var_TEXCOORD0 = (PER_MATERIAL.CM_MatrixTCM * float4(in.in_var_TEXCOORD0, 0.0, 1.0)).xy;
    out.out_var_TEXCOORD1 = (_190.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    out.out_var_TEXCOORD2 = (cross(_91.xyz, _81.xyz) * _80.w) * _170;
    out.out_var_TEXCOORD3 = float2(0.0);
    return out;
}

