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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

constant float _69 = {};
constant float4 _70 = {};

struct Common_DebugPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct Common_DebugPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex Common_DebugPassVS_out Common_DebugPassVS(Common_DebugPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_DebugPassVS_out out = {};
    float4 _77 = float4(in.in_var_POSITION.xyz, 1.0);
    float4x4 _86 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _86[0] = CBPerDraw.CD_WorldMatrix[0];
    _86[1] = CBPerDraw.CD_WorldMatrix[1];
    _86[2] = CBPerDraw.CD_WorldMatrix[2];
    float _94 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _86[0].w = _94;
    float _99 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _100 = _86;
    _100[1].w = _99;
    float4x4 _105 = _100;
    _105[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _115 = (float3(_94, _99, _69) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _69)).xy;
    float _119 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _135 = windGridTex.sample(ssMaterialBilinearClamp, float4((_115 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _136 = _135.xy;
    float _137 = _135.x;
    float _139 = _135.y;
    float2 _152 = ((sin(((float2(_119, _119 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_115 * 0.125)) * 3.141592502593994140625) * float2((_137 * 0.008000000379979610443115234375) + (_139 * 0.00200000009499490261077880859375), (_139 * 0.008000000379979610443115234375) - (_137 * 0.00200000009499490261077880859375))) * 50.0) + _136;
    float4 _153 = float4(_152.x, _152.y, _70.z, _70.w);
    _153.z = length(_136) * 2.0;
    float3 _158 = _153.xyz * CBPerDraw.CD_CustomData.y;
    float _182 = in.in_var_POSITION.z * _158.z;
    float2 _188 = _77.xy + (float2(((float3x3(_86[0].xyz, _100[1].xyz, _105[2].xyz) * float3(_158.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_182 * _182));
    float3 _191 = fast::normalize(float3(_188.x, _188.y, _77.z)) * length(_77.xyz);
    float4 _193 = float4(_191.x, _191.y, _191.z, _77.w) * _105;
    out.gl_Position = _193 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = PER_MATERIAL.CM_MatrixTCM * float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_193.x, _193.y, _193.z, float4(0.0).w);
    return out;
}

