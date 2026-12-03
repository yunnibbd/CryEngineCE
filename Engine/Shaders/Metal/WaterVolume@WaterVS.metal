#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[608];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m1_pad[48];
    float4 _0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling;
    float2 _0DetailNormalsScale_1NormalsScale_2_3;
    char _m3_pad[16];
    float4 _0_1EnvCubeScale_2_3NormalsFlatten;
    char _m4_pad[16];
    float3 _0_1_2VertexWaveScale_3;
};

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

struct anon_cbWaterVolume
{
    float4x4 WorldMatrix;
    float4 OceanParams0;
    float4 OceanParams1;
    float4 vBBoxMin;
    float4 vBBoxMax;
    float4 cFogColorDensity;
    float4 cViewerColorToWaterPlane;
    float4 cFogPlane;
    float4 cPerpDist;
    float4 cFogColorShallowWaterLevel;
    float4 cUnderWaterInScatterConst;
    float4 volFogShadowRange;
    float4 vCausticParams;
};

struct type_CBWaterVolume
{
    anon_cbWaterVolume cbWaterVolume;
};

constant float4 _58 = {};

struct WaterVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct WaterVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD [[attribute(1)]];
};

vertex WaterVS_out WaterVS(WaterVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBWaterVolume& CBWaterVolume [[buffer(2)]])
{
    WaterVS_out out = {};
    float4 _70 = float4(in.in_var_POSITION.xyz, 1.0) * CBWaterVolume.cbWaterVolume.WorldMatrix;
    float _71 = _70.x;
    float3 _74 = float3(_71, _70.yz);
    float4 _75 = float4(_74.x, _74.y, _74.z, _58.w);
    float4 _80 = float4(_71, _70.yz, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
    float3 _88 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w) - _74.xyz;
    float4 _89 = float4(_88.x, _88.y, _88.z, float4(1.0).w);
    float _90 = _88.z;
    _89.w = float(int(sign(_90)));
    float4 _108;
    if (dot(_89.xyz, _89.xyz) < CBWaterVolume.cbWaterVolume.cViewerColorToWaterPlane.y)
    {
        float4 _107 = _80;
        _107.z = _80.z * fast::clamp(float(abs(_90) > 0.20000000298023223876953125), 0.0, 1.0);
        _108 = _107;
    }
    else
    {
        _108 = _80;
    }
    float2 _120 = (((_108.xy * float2(1.0, -1.0)) + _108.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float4 _121 = float4(_120.x, _120.y, _108.z, _108.w);
    float4 _122 = float4(_121.x, _121.y, float4(1.0).z, _121.w);
    _122.z = fast::clamp(1.0 - sqrt(fast::clamp(0.0199999995529651641845703125 * _108.w, 0.0, 1.0)), 0.0, 1.0);
    float4 _134 = (in.in_var_TEXCOORD.xyxy * float4(1.0, 1.0, 2.0, 2.0)) * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.y;
    float2 _138 = _134.zw * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.z;
    _75.w = in.in_var_POSITION.z;
    out.gl_Position = _108;
    out.out_var_TEXCOORD0 = float4(_134.x, _134.y, _138.x, _138.y);
    out.out_var_TEXCOORD1 = _122;
    out.out_var_TEXCOORD2 = _89;
    out.out_var_TEXCOORD3 = _75;
    return out;
}

