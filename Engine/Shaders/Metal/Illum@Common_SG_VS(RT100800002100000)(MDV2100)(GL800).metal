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
    float out_var_TEXCOORD0 [[user(locn0)]];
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
    float4 _70 = in.in_var_TANGENT;
    float4 _71 = in.in_var_BITANGENT;
    float4 _75 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _78 = _70;
    _78.x = _70.x + 9.9999999747524270787835121154785e-07;
    _71.x = _71.x - 9.9999999747524270787835121154785e-07;
    float4x4 _93 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _93[0] = CBPerDraw.CD_WorldMatrix[0];
    _93[1] = CBPerDraw.CD_WorldMatrix[1];
    _93[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _103 = _75.xyz + ((fast::normalize(cross(_78.xyz, _71.xyz)) * _70.w) * CBPerViewGlobal.CV_DecalZFightingRemedy.z);
    float2 _113 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, _65).xy;
    float _117 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _133 = windGridTex.sample(ssMaterialBilinearClamp, float4((_113 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _134 = _133.xy;
    float _135 = _133.x;
    float _137 = _133.y;
    float2 _150 = ((sin(((float2(_117, _117 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_113 * 0.125)) * 3.141592502593994140625) * float2((_135 * 0.008000000379979610443115234375) + (_137 * 0.00200000009499490261077880859375), (_137 * 0.008000000379979610443115234375) - (_135 * 0.00200000009499490261077880859375))) * 50.0) + _134;
    float4 _151 = float4(_150.x, _150.y, _66.z, _66.w);
    _151.z = length(_134) * 2.0;
    float3 _156 = _151.xyz * CBPerDraw.CD_CustomData.y;
    float _178 = _103.z * _156.z;
    float2 _184 = _103.xy + (float2(((float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz) * float3(_156.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_178 * _178));
    float3 _187 = fast::normalize(float3(_184.x, _184.y, _103.z)) * length(_103.xyz);
    float4 _196 = (((float4(_187.x, _187.y, _187.z, _75.w) * _93) * CBPerViewGlobal.CV_ViewProjMatr) * CBPerViewGlobal.CV_DecalZFightingRemedy.x) + CBPerViewGlobal.CV_DecalZFightingRemedy.wwyw;
    out.gl_Position = _196;
    out.out_var_TEXCOORD0 = (_196.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    return out;
}

