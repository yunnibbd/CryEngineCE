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

struct IlluminationVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_COLOR0 [[user(locn5)]];
    float4 gl_Position [[position]];
};

struct IlluminationVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex IlluminationVS_out IlluminationVS(IlluminationVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]])
{
    IlluminationVS_out out = {};
    float4 _65 = in.in_var_TANGENT;
    float4 _66 = in.in_var_BITANGENT;
    float4 _70 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _77 = _65;
    _77.x = _65.x + 9.9999999747524270787835121154785e-07;
    _66.x = _66.x - 9.9999999747524270787835121154785e-07;
    float4x4 _89 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _89[0] = CBPerDraw.CD_WorldMatrix[0];
    _89[1] = CBPerDraw.CD_WorldMatrix[1];
    _89[2] = CBPerDraw.CD_WorldMatrix[2];
    _89[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _103 = _89;
    _103[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _108 = _103;
    _108[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4 _110 = float4(_70.x, _70.y, _70.z, _70.w) * _108;
    float4 _112 = (_70 * _108) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float3x3 _122 = float3x3(_89[0].xyz, _103[1].xyz, _108[2].xyz);
    float3 _126 = fast::normalize(_66.xyz * _122);
    float4 _132 = float4(_110.x, _110.y, _110.z, float4(0.0).w);
    float2 _144 = (((_112.xy * float2(1.0, -1.0)) + _112.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _132.w = 1.0;
    out.gl_Position = _112;
    out.out_var_TEXCOORD0 = PER_MATERIAL.CM_MatrixTCM * float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_77.xyz * _122), _65.w);
    out.out_var_TEXCOORD2 = float4(_126.x, _126.y, _126.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _132;
    out.out_var_TEXCOORD4 = float4(_144.x, _144.y, _112.z, _112.w);
    out.out_var_COLOR0 = in.in_var_COLOR.zyxw;
    return out;
}

