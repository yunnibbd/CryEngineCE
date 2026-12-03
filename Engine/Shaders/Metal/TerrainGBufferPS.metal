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

struct TerrainGBufferPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct TerrainGBufferPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment TerrainGBufferPS_out TerrainGBufferPS(TerrainGBufferPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], texture2d<float> terrainBaseTex [[texture(0)]], texture2d<float> terrainNormTex [[texture(1)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    TerrainGBufferPS_out out = {};
    float4 _69 = terrainNormTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float2 _72 = (_69.xz - float2(0.5)) * 2.0;
    float3 _73 = float3(_72.x, _72.y, _69.y);
    float _74 = _72.x;
    float _76 = _72.y;
    _73.z = sqrt(fast::clamp(1.019999980926513671875 - ((_74 * _74) + (_76 * _76)), 0.0, 1.0));
    float3 _88 = (mix(float3(in.in_var_TEXCOORD1.xyz), _73, float3(in.in_var_TEXCOORD0.z)) * 0.5) + float3(0.5);
    float4 _89 = float4(_88.x, _88.y, _88.z, float4(0.0).w);
    float3 _90 = sqrt((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz);
    float4 _91 = float4(_90.x, _90.y, _90.z, float4(0.0).w);
    _91.w = 0.0;
    _89.w = 0.500488758087158203125;
    out.out_var_SV_Target0 = _89;
    out.out_var_SV_Target1 = _91;
    out.out_var_SV_Target2 = float4(0.100000001490116119384765625, 0.0316227786242961883544921875, 0.4980392158031463623046875, 0.49804079532623291015625);
    return out;
}

