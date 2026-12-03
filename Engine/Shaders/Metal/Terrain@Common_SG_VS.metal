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
    float4 CD_BlendTerrainColInfo;
    float4x4 CD_TerrainLayerInfo;
};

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
    float4 in_var_NORMAL [[attribute(3)]];
};

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> terrainElevTex [[texture(0)]], sampler ssMaterialTrilinearClamp [[sampler(0)]])
{
    Common_SG_VS_out out = {};
    float4 _70 = float4(in.in_var_POSITION.xy, in.in_var_TEXCOORD0.x, 1.0);
    float4x4 _79 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _79[0] = CBPerDraw.CD_WorldMatrix[0];
    _79[1] = CBPerDraw.CD_WorldMatrix[1];
    _79[2] = CBPerDraw.CD_WorldMatrix[2];
    float4 _84 = float4(_70.x, _70.y, _70.z, _70.w);
    float4 _85 = _84 * _79;
    float4 _119;
    float4 _120;
    if (CBPerDraw.CD_BlendTerrainColInfo.w < 0.0)
    {
        float4 _114 = _84;
        _114.z = ((float4(in.in_var_TEXCOORD0.x * CBPerDraw.CD_WorldMatrix[0].x) + terrainElevTex.sample(ssMaterialTrilinearClamp, float4((CBPerDraw.CD_BlendTerrainColInfo.zz * _85.yx) + CBPerDraw.CD_BlendTerrainColInfo.xy, 0.0, 0.0).xy, level(0.0))) + float4(CBPerDraw.CD_BlendTerrainColInfo.w)).x;
        _119 = float4(_114.x, _114.y, _114.z, _114.w) * _79;
        _120 = (_114 * _79) * CBPerViewGlobal.CV_ViewProjMatr;
    }
    else
    {
        _119 = _85;
        _120 = (_70 * _79) * CBPerViewGlobal.CV_ViewProjMatr;
    }
    float4 _134 = _120;
    _134.z = precise::max((_120.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + 0.00200000009499490261077880859375, 0.001000000047497451305389404296875) * _120.w;
    out.gl_Position = _134;
    out.out_var_TEXCOORD0 = (CBPerDraw.CD_BlendTerrainColInfo.zz * _119.yx) + CBPerDraw.CD_BlendTerrainColInfo.xy;
    out.out_var_TEXCOORD1 = (in.in_var_NORMAL.xyz * 2.0) - float3(1.0);
    out.out_var_TEXCOORD2 = float2(0.0);
    return out;
}

