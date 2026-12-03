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

constant float _59 = {};
constant float4 _60 = {};

struct Common_SG_VS_out
{
    float4 gl_Position [[position]];
};

struct Common_SG_VS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_SG_VS_out out = {};
    float4 _66 = float4(in.in_var_POSITION.xyz, 1.0);
    float4x4 _72 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _72[0] = CBPerDraw.CD_WorldMatrix[0];
    _72[1] = CBPerDraw.CD_WorldMatrix[1];
    _72[2] = CBPerDraw.CD_WorldMatrix[2];
    float2 _86 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, _59).xy;
    float _90 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _106 = windGridTex.sample(ssMaterialBilinearClamp, float4((_86 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _107 = _106.xy;
    float _108 = _106.x;
    float _110 = _106.y;
    float2 _123 = ((sin(((float2(_90, _90 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_86 * 0.125)) * 3.141592502593994140625) * float2((_108 * 0.008000000379979610443115234375) + (_110 * 0.00200000009499490261077880859375), (_110 * 0.008000000379979610443115234375) - (_108 * 0.00200000009499490261077880859375))) * 50.0) + _107;
    float4 _124 = float4(_123.x, _123.y, _60.z, _60.w);
    _124.z = length(_107) * 2.0;
    float3 _129 = _124.xyz * CBPerDraw.CD_CustomData.y;
    float _150 = in.in_var_POSITION.z * _129.z;
    float2 _156 = _66.xy + (float2(((float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz) * float3(_129.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_150 * _150));
    float3 _159 = fast::normalize(float3(_156.x, _156.y, _66.z)) * length(_66.xyz);
    float4 _162 = (float4(_159.x, _159.y, _159.z, _66.w) * _72) * CBPerViewGlobal.CV_ViewProjMatr;
    _162.z = (_162.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) * _162.w;
    out.gl_Position = _162;
    return out;
}

