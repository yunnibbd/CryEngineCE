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

constant float _69 = {};

struct TerrainVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3_centroid [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct TerrainVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_NORMAL [[attribute(3)]];
};

vertex TerrainVS_out TerrainVS(TerrainVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> terrainElevTex [[texture(0)]], sampler ssMaterialTrilinearClamp [[sampler(0)]])
{
    TerrainVS_out out = {};
    float4 _77 = float4(in.in_var_POSITION.xy, in.in_var_TEXCOORD0.x, 1.0);
    float3 _80 = (in.in_var_NORMAL.xyz * 2.0) - float3(1.0);
    float4x4 _90 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _90[0] = CBPerDraw.CD_WorldMatrix[0];
    _90[1] = CBPerDraw.CD_WorldMatrix[1];
    _90[2] = CBPerDraw.CD_WorldMatrix[2];
    _90[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _90[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _90[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4 _110 = _77 * _90;
    float4 _111 = _110 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float _115 = ((in.in_var_NORMAL.w != 0.0) ? 0.0005000000237487256526947021484375 : (-0.004999999888241291046142578125)) * (CBPerViewGlobal.CV_NearFarClipDist.x * 4.0);
    _111.z = _111.z + _115;
    float4 _154;
    if (CBPerDraw.CD_BlendTerrainColInfo.w < 0.0)
    {
        float4 _148 = _77;
        _148.z = (float4(in.in_var_TEXCOORD0.x * CBPerDraw.CD_WorldMatrix[0].x) + terrainElevTex.sample(ssMaterialTrilinearClamp, float4((CBPerDraw.CD_BlendTerrainColInfo.zz * (float3(_110.xy, _69) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _69)).yx) + CBPerDraw.CD_BlendTerrainColInfo.xy, 0.0, 0.0).xy, level(0.0))).x;
        float4 _150 = (_148 * _90) * CBPerViewGlobal.CV_ViewProjZeroMatr;
        _150.z = _150.z + _115;
        _154 = _150;
    }
    else
    {
        _154 = _111;
    }
    float3 _155 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3 _157 = _110.xyz + _155;
    float3 _165 = float3((CBPerDraw.CD_BlendTerrainColInfo.zz * _157.yx) + CBPerDraw.CD_BlendTerrainColInfo.xy, 1.0);
    float4 _166 = float4(_165.x, _165.y, _165.z, float4(0.0).w);
    float4 _177;
    if (CBPerDraw.CD_BlendTerrainColInfo.w >= 0.0)
    {
        float4 _176 = _166;
        _176.z = fast::clamp((length(_155 - _157.xyz) * 0.001302083372138440608978271484375) - 1.0, 0.0, 1.0);
        _177 = _176;
    }
    else
    {
        _177 = _166;
    }
    float2 _189 = (((_154.xy * float2(1.0, -1.0)) + _154.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3 _192 = _157.xyz - _155;
    out.gl_Position = _154;
    out.out_var_TEXCOORD0 = _177;
    out.out_var_TEXCOORD1 = float4(_80.x, _80.y, _80.z, in.in_var_NORMAL.w);
    out.out_var_TEXCOORD2 = float4(_192.x, _192.y, _192.z, float4(0.0).w);
    out.out_var_TEXCOORD3_centroid = float4(_189.x, _189.y, _154.z, _154.w);
    return out;
}

