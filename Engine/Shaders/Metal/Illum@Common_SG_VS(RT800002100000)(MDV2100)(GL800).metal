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

constant float _63 = {};
constant float4 _64 = {};

struct Common_SG_VS_out
{
    float4 gl_Position [[position]];
};

struct Common_SG_VS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_SG_VS_out out = {};
    float4 _68 = in.in_var_TANGENT;
    float4 _69 = in.in_var_BITANGENT;
    float4 _73 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _76 = _68;
    _76.x = _68.x + 9.9999999747524270787835121154785e-07;
    _69.x = _69.x - 9.9999999747524270787835121154785e-07;
    float4x4 _91 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _91[0] = CBPerDraw.CD_WorldMatrix[0];
    _91[1] = CBPerDraw.CD_WorldMatrix[1];
    _91[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _101 = _73.xyz + ((fast::normalize(cross(_76.xyz, _69.xyz)) * _68.w) * CBPerViewGlobal.CV_DecalZFightingRemedy.z);
    float2 _111 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, _63).xy;
    float _115 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _131 = windGridTex.sample(ssMaterialBilinearClamp, float4((_111 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _132 = _131.xy;
    float _133 = _131.x;
    float _135 = _131.y;
    float2 _148 = ((sin(((float2(_115, _115 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_111 * 0.125)) * 3.141592502593994140625) * float2((_133 * 0.008000000379979610443115234375) + (_135 * 0.00200000009499490261077880859375), (_135 * 0.008000000379979610443115234375) - (_133 * 0.00200000009499490261077880859375))) * 50.0) + _132;
    float4 _149 = float4(_148.x, _148.y, _64.z, _64.w);
    _149.z = length(_132) * 2.0;
    float3 _154 = _149.xyz * CBPerDraw.CD_CustomData.y;
    float _176 = _101.z * _154.z;
    float2 _182 = _101.xy + (float2(((float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz) * float3(_154.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_176 * _176));
    float3 _185 = fast::normalize(float3(_182.x, _182.y, _101.z)) * length(_101.xyz);
    float4 _194 = (((float4(_185.x, _185.y, _185.z, _73.w) * _91) * CBPerViewGlobal.CV_ViewProjMatr) * CBPerViewGlobal.CV_DecalZFightingRemedy.x) + CBPerViewGlobal.CV_DecalZFightingRemedy.wwyw;
    _194.z = (_194.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) * _194.w;
    out.gl_Position = _194;
    return out;
}

