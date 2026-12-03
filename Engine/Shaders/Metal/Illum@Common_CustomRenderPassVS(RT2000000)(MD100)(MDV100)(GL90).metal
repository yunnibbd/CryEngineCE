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

constant float _77 = {};
constant float4 _78 = {};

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
};

vertex Common_CustomRenderPassVS_out Common_CustomRenderPassVS(Common_CustomRenderPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_CustomRenderPassVS_out out = {};
    float4 _85 = float4(in.in_var_POSITION.xyz, 1.0);
    float4x4 _96 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _96[0] = CBPerDraw.CD_WorldMatrix[0];
    _96[1] = CBPerDraw.CD_WorldMatrix[1];
    _96[2] = CBPerDraw.CD_WorldMatrix[2];
    float _104 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _96[0].w = _104;
    float _109 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _110 = _96;
    _110[1].w = _109;
    float _114 = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4x4 _115 = _110;
    _115[2].w = _114;
    float2 _125 = (float3(_104, _109, _77) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _77)).xy;
    float _129 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _145 = windGridTex.sample(ssMaterialBilinearClamp, float4((_125 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _146 = _145.xy;
    float _147 = _145.x;
    float _149 = _145.y;
    float2 _162 = ((sin(((float2(_129, _129 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_125 * 0.125)) * 3.141592502593994140625) * float2((_147 * 0.008000000379979610443115234375) + (_149 * 0.00200000009499490261077880859375), (_149 * 0.008000000379979610443115234375) - (_147 * 0.00200000009499490261077880859375))) * 50.0) + _146;
    float4 _163 = float4(_162.x, _162.y, _78.z, _78.w);
    _163.z = length(_146) * 2.0;
    float3 _168 = _163.xyz * CBPerDraw.CD_CustomData.y;
    float _192 = in.in_var_POSITION.z * _168.z;
    float2 _198 = _85.xy + (float2(((float3x3(_96[0].xyz, _110[1].xyz, _115[2].xyz) * float3(_168.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_192 * _192));
    float3 _201 = fast::normalize(float3(_198.x, _198.y, _85.z)) * length(_85.xyz);
    float4 _203 = float4(_201.x, _201.y, _201.z, _85.w) * _115;
    float4 _204 = _203 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float4 _208 = PER_MATERIAL.CM_MatrixTCM * float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    _208.z = _204.w;
    _208.w = fract(length(float3(_104, _109, _114) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w))) + 0.00999999977648258209228515625;
    float2 _229 = (((_204.xy * float2(1.0, -1.0)) + _204.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    out.gl_Position = _204;
    out.out_var_TEXCOORD0 = _208;
    out.out_var_TEXCOORD1_centroid = float4(_229.x, _229.y, _204.z, _204.w);
    out.out_var_TEXCOORD2 = CBPerDraw.CD_CustomData1;
    out.out_var_TEXCOORD3 = float4(_203.x, _203.y, _203.z, float4(0.0).w);
    return out;
}

