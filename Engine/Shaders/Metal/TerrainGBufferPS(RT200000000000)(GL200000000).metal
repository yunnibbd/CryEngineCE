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
};

struct TerrainGBufferPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment TerrainGBufferPS_out TerrainGBufferPS(TerrainGBufferPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], texture2d<float> terrainBaseTex [[texture(0)]], texture2d<float> terrainNormTex [[texture(1)]], sampler ssMaterialBilinearClamp [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    TerrainGBufferPS_out out = {};
    float4 _83 = terrainNormTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float2 _86 = (_83.xz - float2(0.5)) * 2.0;
    float3 _87 = float3(_86.x, _86.y, _83.y);
    float _88 = _86.x;
    float _90 = _86.y;
    _87.z = sqrt(fast::clamp(1.019999980926513671875 - ((_88 * _88) + (_90 * _90)), 0.0, 1.0));
    int2 _102 = int2(gl_FragCoord.xy);
    float3 _112 = mix(float3(in.in_var_TEXCOORD1.xyz), _87, float3(in.in_var_TEXCOORD0.z)) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _119 = (_112.xy * rsqrt((8.0 * _112.z) + 8.0)) + float2(0.5);
    bool _124 = (_102.x & 1) == (_102.y & 1);
    float3 _125 = sqrt((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz);
    float3 _133 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _125), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _125) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _125) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _137 = select(_133.xz, _133.xy, bool2(_124));
    float4 _138 = float4(_137.x, _137.y, float4(0.0).z, float4(0.0).w);
    _138.z = _124 ? 0.100000001490116119384765625 : _119.x;
    _138.w = _124 ? 0.001000000047497451305389404296875 : _119.y;
    out.out_var_SV_Target0 = _138;
    return out;
}

