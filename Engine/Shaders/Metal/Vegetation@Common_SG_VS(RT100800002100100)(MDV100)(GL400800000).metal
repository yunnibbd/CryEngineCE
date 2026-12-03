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

constant float _65 = {};
constant float4 _66 = {};

struct Common_SG_VS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct Common_SG_VS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_SG_VS_out out = {};
    float4 _73 = float4(in.in_var_POSITION.xyz, 1.0);
    float4x4 _79 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _79[0] = CBPerDraw.CD_WorldMatrix[0];
    _79[1] = CBPerDraw.CD_WorldMatrix[1];
    _79[2] = CBPerDraw.CD_WorldMatrix[2];
    float2 _93 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, _65).xy;
    float _97 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _113 = windGridTex.sample(ssMaterialBilinearClamp, float4((_93 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _114 = _113.xy;
    float _115 = _113.x;
    float _117 = _113.y;
    float2 _130 = ((sin(((float2(_97, _97 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_93 * 0.125)) * 3.141592502593994140625) * float2((_115 * 0.008000000379979610443115234375) + (_117 * 0.00200000009499490261077880859375), (_117 * 0.008000000379979610443115234375) - (_115 * 0.00200000009499490261077880859375))) * 50.0) + _114;
    float4 _131 = float4(_130.x, _130.y, _66.z, _66.w);
    _131.z = length(_114) * 2.0;
    float3 _136 = _131.xyz * CBPerDraw.CD_CustomData.y;
    float _157 = in.in_var_POSITION.z * _136.z;
    float2 _163 = _73.xy + (float2(((float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz) * float3(_136.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_157 * _157));
    float3 _166 = fast::normalize(float3(_163.x, _163.y, _73.z)) * length(_73.xyz);
    float4 _169 = (float4(_166.x, _166.y, _166.z, _73.w) * _79) * CBPerViewGlobal.CV_ViewProjMatr;
    out.gl_Position = _169;
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    out.out_var_TEXCOORD1 = (_169.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    return out;
}

