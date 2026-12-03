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

constant float _73 = {};
constant float4 _74 = {};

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

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_SG_VS_out out = {};
    float4 _79 = in.in_var_TANGENT;
    float4 _80 = in.in_var_BITANGENT;
    float4 _84 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _90 = _79;
    _90.x = _79.x + 9.9999999747524270787835121154785e-07;
    _80.x = _80.x - 9.9999999747524270787835121154785e-07;
    float3 _96 = cross(_90.xyz, _80.xyz);
    float4x4 _105 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _105[0] = CBPerDraw.CD_WorldMatrix[0];
    _105[1] = CBPerDraw.CD_WorldMatrix[1];
    _105[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _115 = _84.xyz + ((fast::normalize(_96) * _79.w) * CBPerViewGlobal.CV_DecalZFightingRemedy.z);
    float2 _125 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, _73).xy;
    float _129 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _145 = windGridTex.sample(ssMaterialBilinearClamp, float4((_125 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _146 = _145.xy;
    float _147 = _145.x;
    float _149 = _145.y;
    float2 _162 = ((sin(((float2(_129, _129 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_125 * 0.125)) * 3.141592502593994140625) * float2((_147 * 0.008000000379979610443115234375) + (_149 * 0.00200000009499490261077880859375), (_149 * 0.008000000379979610443115234375) - (_147 * 0.00200000009499490261077880859375))) * 50.0) + _146;
    float4 _163 = float4(_162.x, _162.y, _74.z, _74.w);
    _163.z = length(_146) * 2.0;
    float3 _168 = _163.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _181 = float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    float _190 = _115.z * _168.z;
    float2 _196 = _115.xy + (float2(((_181 * float3(_168.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_190 * _190));
    float3 _199 = fast::normalize(float3(_196.x, _196.y, _115.z)) * length(_115.xyz);
    float4 _208 = (((float4(_199.x, _199.y, _199.z, _84.w) * _105) * CBPerViewGlobal.CV_ViewProjMatr) * CBPerViewGlobal.CV_DecalZFightingRemedy.x) + CBPerViewGlobal.CV_DecalZFightingRemedy.wwyw;
    out.gl_Position = _208;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0).xy;
    out.out_var_TEXCOORD1 = (_208.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    out.out_var_TEXCOORD2 = (_96 * _79.w) * _181;
    out.out_var_TEXCOORD3 = float2(0.0);
    return out;
}

