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

constant float _70 = {};
constant float4 _71 = {};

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

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_SG_VS_out out = {};
    float4 _75 = in.in_var_TANGENT;
    float4 _76 = in.in_var_BITANGENT;
    float4 _80 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _83 = _75;
    _83.x = _75.x + 9.9999999747524270787835121154785e-07;
    _76.x = _76.x - 9.9999999747524270787835121154785e-07;
    float4x4 _92 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _92[0] = CBPerDraw.CD_WorldMatrix[0];
    _92[1] = CBPerDraw.CD_WorldMatrix[1];
    _92[2] = CBPerDraw.CD_WorldMatrix[2];
    float2 _106 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, _70).xy;
    float _110 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _126 = windGridTex.sample(ssMaterialBilinearClamp, float4((_106 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _127 = _126.xy;
    float _128 = _126.x;
    float _130 = _126.y;
    float2 _143 = ((sin(((float2(_110, _110 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_106 * 0.125)) * 3.141592502593994140625) * float2((_128 * 0.008000000379979610443115234375) + (_130 * 0.00200000009499490261077880859375), (_130 * 0.008000000379979610443115234375) - (_128 * 0.00200000009499490261077880859375))) * 50.0) + _127;
    float4 _144 = float4(_143.x, _143.y, _71.z, _71.w);
    _144.z = length(_127) * 2.0;
    float3 _149 = _144.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _162 = float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    float _170 = in.in_var_POSITION.z * _149.z;
    float2 _176 = _80.xy + (float2(((_162 * float3(_149.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_170 * _170));
    float3 _179 = fast::normalize(float3(_176.x, _176.y, _80.z)) * length(_80.xyz);
    float4 _182 = (float4(_179.x, _179.y, _179.z, _80.w) * _92) * CBPerViewGlobal.CV_ViewProjMatr;
    _182.z = (_182.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) * _182.w;
    out.gl_Position = _182;
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    out.out_var_TEXCOORD1 = (cross(_83.xyz, _76.xyz) * _75.w) * _162;
    out.out_var_TEXCOORD2 = float2(0.0);
    return out;
}

