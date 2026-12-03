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

constant float _71 = {};
constant float4 _72 = {};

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
    float4 _77 = in.in_var_TANGENT;
    float4 _78 = in.in_var_BITANGENT;
    float4 _82 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _88 = _77;
    _88.x = _77.x + 9.9999999747524270787835121154785e-07;
    _78.x = _78.x - 9.9999999747524270787835121154785e-07;
    float3 _94 = cross(_88.xyz, _78.xyz);
    float4x4 _103 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _103[0] = CBPerDraw.CD_WorldMatrix[0];
    _103[1] = CBPerDraw.CD_WorldMatrix[1];
    _103[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _113 = _82.xyz + ((fast::normalize(_94) * _77.w) * CBPerViewGlobal.CV_DecalZFightingRemedy.z);
    float2 _123 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, _71).xy;
    float _127 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _143 = windGridTex.sample(ssMaterialBilinearClamp, float4((_123 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _144 = _143.xy;
    float _145 = _143.x;
    float _147 = _143.y;
    float2 _160 = ((sin(((float2(_127, _127 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_123 * 0.125)) * 3.141592502593994140625) * float2((_145 * 0.008000000379979610443115234375) + (_147 * 0.00200000009499490261077880859375), (_147 * 0.008000000379979610443115234375) - (_145 * 0.00200000009499490261077880859375))) * 50.0) + _144;
    float4 _161 = float4(_160.x, _160.y, _72.z, _72.w);
    _161.z = length(_144) * 2.0;
    float3 _166 = _161.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _179 = float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    float _188 = _113.z * _166.z;
    float2 _194 = _113.xy + (float2(((_179 * float3(_166.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_188 * _188));
    float3 _197 = fast::normalize(float3(_194.x, _194.y, _113.z)) * length(_113.xyz);
    float4 _206 = (((float4(_197.x, _197.y, _197.z, _82.w) * _103) * CBPerViewGlobal.CV_ViewProjMatr) * CBPerViewGlobal.CV_DecalZFightingRemedy.x) + CBPerViewGlobal.CV_DecalZFightingRemedy.wwyw;
    _206.z = (_206.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) * _206.w;
    out.gl_Position = _206;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0).xy;
    out.out_var_TEXCOORD1 = (_94 * _77.w) * _179;
    out.out_var_TEXCOORD2 = float2(0.0);
    return out;
}

