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

struct TerrainLayerPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TerrainLayerPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment TerrainLayerPS_out TerrainLayerPS(TerrainLayerPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], texture2d<float> terrainBaseTex [[texture(0)]], texture2d<float> terrainNormTex [[texture(1)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    TerrainLayerPS_out out = {};
    float4 _78 = terrainNormTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float2 _81 = (_78.xz - float2(0.5)) * 2.0;
    float3 _82 = float3(_81.x, _81.y, _78.y);
    float _83 = _81.x;
    float _85 = _81.y;
    _82.z = sqrt(fast::clamp(1.019999980926513671875 - ((_83 * _83) + (_85 * _85)), 0.0, 1.0));
    float3 _95 = mix(float3(in.in_var_TEXCOORD1.xyz), _82, float3(in.in_var_TEXCOORD0.z));
    float3 _103 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _105 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _107 = fast::clamp(dot(_95, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _109 = 1.0 - precise::min(0.100000001490116119384765625, 1.0);
    float _110 = _109 * _109;
    float3 _112 = fast::normalize(_105 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _116 = abs(dot(_95, _105));
    float _117 = _116 + 9.9999997473787516355514526367188e-06;
    float3 _118 = float3(_107);
    float3 _120 = float3(fast::clamp(dot(_105, _112), 0.0, 1.0));
    float3 _128 = float3(0.5 * _110) + (((_120 * 2.0) * _120) * _110);
    float _129 = _128.x;
    float3 _130 = float3(1.0) - _118;
    float _131 = _130.x;
    float3 _137 = float3(1.0) - precise::max(float3(_117), float3(0.100000001490116119384765625));
    float _138 = _137.x;
    float _148 = precise::max(0.809999942779541015625, 0.001000000047497451305389404296875);
    float _149 = _148 * _148;
    float _151 = fast::clamp(dot(_95, _112), 0.0, 1.0);
    float _155 = (((_151 * _149) - _151) * _151) + 1.0;
    float3 _187 = ((_103 * (_118 * ((mix(1.0, _129, (((_131 * _131) * _131) * _131) * _131) * mix(1.0, _129, (((_138 * _138) * _138) * _138) * _138)) * mix(1.0, 0.662251651287078857421875, _110))).x) * ((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz * 0.999000012874603271484375)) + (((mix(float3(0.001000000047497451305389404296875), float3(0.0499995015561580657958984375), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _112), 0.0, 1.0), 5.0))) * ((_149 / (_155 * _155)) * (0.5 / ((_107 * sqrt((((((-9.9999997473787516355514526367188e-06) - _116) * _149) + _117) * _117) + _149)) + (_117 * sqrt(((((-_107) * _149) + _107) * _107) + _149)))))) * _107) * _103);
    float4 _188 = float4(_187.x, _187.y, _187.z, float4(0.0).w);
    _188.w = 1.0;
    out.out_var_SV_Target0 = float4(_188.x, _188.y, _188.z, _188.w);
    return out;
}

