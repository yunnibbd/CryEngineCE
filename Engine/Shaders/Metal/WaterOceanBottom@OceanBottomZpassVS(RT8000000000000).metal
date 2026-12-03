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

constant float _41 = {};

struct OceanBottomZpassVS_out
{
    float4 out_var_POSITION [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct OceanBottomZpassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex OceanBottomZpassVS_out OceanBottomZpassVS(OceanBottomZpassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]])
{
    OceanBottomZpassVS_out out = {};
    float2 _49 = (((in.in_var_POSITION.xy + float2(0.004999999888241291046142578125)) * 2.0) - float2(1.0)).xy * 2.0;
    float4 _50 = float4(_49.x, _49.y, in.in_var_POSITION.z, in.in_var_POSITION.w);
    _50.w = 1.0;
    _50.z = 1.0;
    float4 _55 = _50 * CBPerViewGlobal.CV_InvViewProj;
    float4 _58 = _55 / float4(_55.w);
    float3 _65 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _72 = float(int(sign((_65 - float3(_41, _41, 0.0)).z)));
    float _73 = _72 * CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _84 = _65.xy;
    float2 _87 = _84 + ((_58.xy - _84) * precise::min(_73 / precise::max(_73 - (_72 * _58.z), 0.0500000007450580596923828125 / CBPerViewGlobal.CV_NearFarClipDist.y), CBPerViewGlobal.CV_NearFarClipDist.y * 5.0));
    float4 _88 = float4(_87.x, _87.y, _50.z, _50.w);
    _88.z = 0.0;
    _88.w = 1.0;
    float4 _93 = _88 * CBPerViewGlobal.CV_ViewProjMatr;
    _93.w = _93.w - 0.00999999977648258209228515625;
    out.out_var_POSITION = _93;
    return out;
}

