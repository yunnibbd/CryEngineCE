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

struct type_CBSceneRain
{
    float4x4 sceneRainMtx;
    float4 unscaledFactor;
    float4 sceneRainParams0;
    float4 sceneRainParams1;
};

constant float4 _60 = {};

struct SceneRainVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 gl_Position [[position]];
};

struct SceneRainVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex SceneRainVS_out SceneRainVS(SceneRainVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBSceneRain& CBSceneRain [[buffer(1)]])
{
    SceneRainVS_out out = {};
    float3 _63 = in.in_var_POSITION.xyz;
    float3 _70 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _75 = CBPerViewGlobal.CV_AnimGenParams.w + CBSceneRain.sceneRainParams0.w;
    float2 _83 = _70.xy + (float2(sin(_75), cos(_75)) * (in.in_var_POSITION.z * 2.0));
    _63.z = in.in_var_POSITION.z * (4.0 * (1.0 + CBSceneRain.sceneRainParams0.z));
    float2 _92 = _63.xy * CBSceneRain.sceneRainParams0.w;
    float3 _93 = float3(_92.x, _92.y, _63.z);
    float4 _97 = float4(0.0);
    _97.z = fast::clamp(0.5 - (in.in_var_POSITION.z * 0.5), 0.0, 1.0);
    float3 _109 = (_93 * float3x3(CBSceneRain.sceneRainMtx[0].xyz, CBSceneRain.sceneRainMtx[1].xyz, CBSceneRain.sceneRainMtx[2].xyz)).xyz + float3(_83.x, _83.y, _70.z);
    float4 _113 = float4(_109.x, _109.y, _109.z, in.in_var_POSITION.w) * CBPerViewGlobal.CV_ViewProjMatr;
    float2 _118 = ((_113.xy * float2(1.0, -1.0)) + _113.ww) * 0.5;
    float4 _122 = float4(_118.x, _118.y, _113.z, _113.w) * CBSceneRain.unscaledFactor;
    float2 _132 = abs(fast::normalize(_92.xy)).xy;
    float2 _134 = (_132 * _132).xy;
    float2 _135 = _134 * _134;
    float2 _137 = _93.yz;
    float2 _138 = _137 * 1.5;
    float2 _139 = _93.xz;
    float2 _140 = _139 * 3.0;
    float2 _142 = _137 + float2(0.20000000298023223876953125);
    float2 _144 = (_139 * 2.0) + float2(0.20000000298023223876953125);
    float4 _151 = float4(0.100000001490116119384765625, 1.25, -0.20000000298023223876953125, 1.875) * (CBSceneRain.sceneRainParams0.x * CBPerViewGlobal.CV_AnimGenParams.z);
    out.gl_Position = _113;
    out.out_var_TEXCOORD0 = _122;
    out.out_var_TEXCOORD1 = _122 * float4(CBPerViewGlobal.CV_HPosScale.xy, 1.0, 1.0);
    out.out_var_TEXCOORD2 = float4(_138.x, _138.y, _140.x, _140.y) + _151.xyxy;
    out.out_var_TEXCOORD3 = float4(_142.x, _142.y, _144.x, _144.y) + _151.zwzw;
    out.out_var_TEXCOORD4 = float4(_135.x, _135.y, _97.z, _97.w);
    return out;
}

