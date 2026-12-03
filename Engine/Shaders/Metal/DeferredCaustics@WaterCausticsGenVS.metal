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

constant float4 _49 = {};

struct WaterCausticsGenVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float3 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct WaterCausticsGenVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex WaterCausticsGenVS_out WaterCausticsGenVS(WaterCausticsGenVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], texture2d<float> waterCausticsGenTex [[texture(0)]], sampler waterCausticsGenSState [[sampler(0)]])
{
    WaterCausticsGenVS_out out = {};
    float2 _54 = (in.in_var_POSITION.xy * 2.0) - float2(1.0);
    float2 _69 = ((((_54.xy * float2(1.0, -1.0)) + in.in_var_POSITION.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy)).xy;
    float4 _71 = waterCausticsGenTex.sample(waterCausticsGenSState, _69, level(0.0));
    float _72 = _71.z;
    float4 _77 = waterCausticsGenTex.sample(waterCausticsGenSState, (_69 + float2(0.015625, 0.0)), level(0.0));
    float _78 = _77.z;
    float4 _83 = waterCausticsGenTex.sample(waterCausticsGenSState, (_69 + float2(0.0, 0.015625)), level(0.0));
    float _84 = _83.z;
    float _85 = _72 * _72;
    float2 _90 = (_69 * 2.0) - float2(1.0);
    float _94 = fast::clamp((1.0 - dot(_90, _90)) * 4.0, 0.0, 1.0);
    float4 _95;
    _95.w = _94;
    float3 _102 = refract(float3(-0.0, -0.0, -1.0), float3(0.0, 0.0, 1.0), 0.75);
    float3 _103 = refract(float3(-0.0, -0.0, -1.0), fast::normalize(float3(mix(_85, _78 * _78, _94) - _85, mix(_85, _84 * _84, _94) - _85, 1.0)), 0.75);
    float3 _107 = float3(_54, in.in_var_POSITION.z);
    float _108 = _102.z;
    float3 _111 = _107 + (_102 * ((-0.25) / _108));
    float3 _116 = _111 + (_102 * (((-1.0) - _111.z) / _108));
    float3 _122 = _107 + (_103 * (((_85 * 2.0) - 1.25) / _103.z));
    float3 _127 = _122 + (_102 * (((-1.0) - _122.z) / _108));
    float4 _135 = float4(_127.xy + (_102.xy / float2(_108)), 0.0, 1.0);
    float2 _138 = mix(_54, _135.xy, float2(_94));
    out.gl_Position = float4(_138.x, _138.y, _135.z, _135.w);
    out.out_var_TEXCOORD0 = float4(_116.x, _116.y, _116.z, _95.w);
    out.out_var_TEXCOORD1 = _127;
    return out;
}

