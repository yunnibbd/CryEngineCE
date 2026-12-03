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

constant float _72 = {};
constant float4 _73 = {};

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
    float4 _77 = in.in_var_TANGENT;
    float4 _78 = in.in_var_BITANGENT;
    float4 _82 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _85 = _77;
    _85.x = _77.x + 9.9999999747524270787835121154785e-07;
    _78.x = _78.x - 9.9999999747524270787835121154785e-07;
    float4x4 _94 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _94[0] = CBPerDraw.CD_WorldMatrix[0];
    _94[1] = CBPerDraw.CD_WorldMatrix[1];
    _94[2] = CBPerDraw.CD_WorldMatrix[2];
    float2 _108 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, _72).xy;
    float _112 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _128 = windGridTex.sample(ssMaterialBilinearClamp, float4((_108 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _129 = _128.xy;
    float _130 = _128.x;
    float _132 = _128.y;
    float2 _145 = ((sin(((float2(_112, _112 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_108 * 0.125)) * 3.141592502593994140625) * float2((_130 * 0.008000000379979610443115234375) + (_132 * 0.00200000009499490261077880859375), (_132 * 0.008000000379979610443115234375) - (_130 * 0.00200000009499490261077880859375))) * 50.0) + _129;
    float4 _146 = float4(_145.x, _145.y, _73.z, _73.w);
    _146.z = length(_129) * 2.0;
    float3 _151 = _146.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _164 = float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    float _172 = in.in_var_POSITION.z * _151.z;
    float2 _178 = _82.xy + (float2(((_164 * float3(_151.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_172 * _172));
    float3 _181 = fast::normalize(float3(_178.x, _178.y, _82.z)) * length(_82.xyz);
    float4 _184 = (float4(_181.x, _181.y, _181.z, _82.w) * _94) * CBPerViewGlobal.CV_ViewProjMatr;
    out.gl_Position = _184;
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    out.out_var_TEXCOORD1 = (_184.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    out.out_var_TEXCOORD2 = (cross(_85.xyz, _78.xyz) * _77.w) * _164;
    out.out_var_TEXCOORD3 = float2(0.0);
    return out;
}

