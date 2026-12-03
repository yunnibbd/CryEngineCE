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

struct FogVolumeEllipsoidPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct FogVolumeEllipsoidPS_in
{
    float3 in_var_TEXCOORD0 [[user(locn0)]];
    float3 in_var_TEXCOORD1 [[user(locn1)]];
    float3 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment FogVolumeEllipsoidPS_out FogVolumeEllipsoidPS(FogVolumeEllipsoidPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBFogVolume& CBFogVolume [[buffer(1)]], texture2d<float> linearDepthTex [[texture(0)]], float4 gl_FragCoord [[position]])
{
    FogVolumeEllipsoidPS_out out = {};
    float _63 = rsqrt(dot(in.in_var_TEXCOORD1, in.in_var_TEXCOORD1));
    float _65 = dot(in.in_var_TEXCOORD2, in.in_var_TEXCOORD1 * _63);
    float _69 = (_65 * _65) - (dot(in.in_var_TEXCOORD2, in.in_var_TEXCOORD2) - 4.0);
    if (_69 < 0.0)
    {
        discard_fragment();
    }
    float _73 = sqrt(_69);
    float3 _81 = in.in_var_TEXCOORD0 * _63;
    float _82 = -_65;
    float2 _87 = precise::max(float2(0.0), float2(_82 - _73, _82 + _73) * 0.5);
    float _88 = _87.x;
    float3 _113 = _81 * (precise::max(_88, precise::min((linearDepthTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y) / dot(_81, -CBPerViewGlobal.CV_CameraFrontVector.xyz), _87.y)) - _88);
    float _125 = length(_113) * exp(-dot(((_81 * _88) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)) - CBFogVolume.cbFogVolume.heightFallOffBasePoint.xyz, CBFogVolume.cbFogVolume.heightFallOffDirScaled.xyz));
    float _126 = dot(_113, CBFogVolume.cbFogVolume.heightFallOffDirScaled.xyz);
    float _136;
    if (abs(_126) > 0.001000000047497451305389404296875)
    {
        _136 = _125 * ((1.0 - exp(-_126)) / _126);
    }
    else
    {
        _136 = _125;
    }
    float _143 = fast::clamp((_69 * CBFogVolume.cbFogVolume.outsideSoftEdgesLerp.x) + CBFogVolume.cbFogVolume.outsideSoftEdgesLerp.y, 0.0, 1.0);
    out.out_var_SV_Target0 = float4(CBFogVolume.cbFogVolume.fogColor.xyz * 1.0, 1.0 - exp2((-CBFogVolume.cbFogVolume.globalDensity.y) * precise::max((_136 * (_143 * (2.0 - _143))) - CBFogVolume.cbFogVolume.densityOffset.x, 0.0)));
    return out;
}

