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

struct anon_cbFogVolume
{
    float4x4 objMatrix;
    float3x4 invObjSpaceMatrix;
    float4 globalDensity;
    float4 densityOffset;
    float4 nearCutoff;
    float4 outsideSoftEdgesLerp;
    float4 fogColor;
    float4 heightFallOffBasePoint;
    float4 heightFallOffDirScaled;
};

struct type_CBFogVolume
{
    anon_cbFogVolume cbFogVolume;
};

struct FogVolumeBoxPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct FogVolumeBoxPS_in
{
    float4 in_var_POSITION [[user(locn0)]];
    float3 in_var_TEXCOORD0 [[user(locn1)]];
    float3 in_var_TEXCOORD1 [[user(locn2)]];
    float3 in_var_TEXCOORD2 [[user(locn3)]];
    float3 in_var_TEXCOORD3 [[user(locn4)]];
};

fragment FogVolumeBoxPS_out FogVolumeBoxPS(FogVolumeBoxPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBFogVolume& CBFogVolume [[buffer(1)]], texture2d<float> linearDepthTex [[texture(0)]])
{
    FogVolumeBoxPS_out out = {};
    float _68 = rsqrt(dot(in.in_var_TEXCOORD1, in.in_var_TEXCOORD1));
    float3 _69 = in.in_var_TEXCOORD1 * _68;
    float3 _70 = float3(1.0) / _69;
    float3 _71 = in.in_var_TEXCOORD2 * _70;
    float3 _72 = in.in_var_TEXCOORD3 * _70;
    bool3 _73 = _69 > float3(0.0);
    float3 _77 = precise::max(precise::min(select(_71, _72, _73), float3(10000000.0)), float3(-10000000.0));
    float3 _79 = precise::max(precise::min(select(_72, _71, _73), float3(10000000.0)), float3(-10000000.0));
    float2 _91 = precise::max(float2(0.0), float2(precise::max(_77.x, precise::max(_77.y, _77.z)), precise::min(_79.x, precise::min(_79.y, _79.z))));
    float _92 = _91.x;
    float3 _101 = in.in_var_TEXCOORD0 * _68;
    float3 _125 = _101 * (precise::max(_92, precise::min((linearDepthTex.read(uint2(int3(int(in.in_var_POSITION.x), int(in.in_var_POSITION.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y) / dot(_101, -CBPerViewGlobal.CV_CameraFrontVector.xyz), _91.y)) - _92);
    float _137 = length(_125) * exp(-dot(((_101 * _92) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)) - CBFogVolume.cbFogVolume.heightFallOffBasePoint.xyz, CBFogVolume.cbFogVolume.heightFallOffDirScaled.xyz));
    float _138 = dot(_125, CBFogVolume.cbFogVolume.heightFallOffDirScaled.xyz);
    float _148;
    if (abs(_138) > 0.001000000047497451305389404296875)
    {
        _148 = _137 * ((1.0 - exp(-_138)) / _138);
    }
    else
    {
        _148 = _137;
    }
    out.out_var_SV_Target0 = float4(CBFogVolume.cbFogVolume.fogColor.xyz * 1.0, 1.0 - exp2((-CBFogVolume.cbFogVolume.globalDensity.y) * precise::max(_148 - CBFogVolume.cbFogVolume.densityOffset.x, 0.0)));
    return out;
}

