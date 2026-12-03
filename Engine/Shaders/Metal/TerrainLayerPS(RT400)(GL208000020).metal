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

fragment TerrainLayerPS_out TerrainLayerPS(TerrainLayerPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], texturecube<float> Fwd_GlobalProbe [[texture(0)]], texture2d<float> terrainBaseTex [[texture(1)]], texture2d<float> terrainNormTex [[texture(2)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialTrilinearClamp [[sampler(2)]])
{
    TerrainLayerPS_out out = {};
    float4 _87 = terrainNormTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float2 _90 = (_87.xz - float2(0.5)) * 2.0;
    float3 _91 = float3(_90.x, _90.y, _87.y);
    float _92 = _90.x;
    float _94 = _90.y;
    _91.z = sqrt(fast::clamp(1.019999980926513671875 - ((_92 * _92) + (_94 * _94)), 0.0, 1.0));
    float3 _104 = mix(float3(in.in_var_TEXCOORD1.xyz), _91, float3(in.in_var_TEXCOORD0.z));
    float3 _112 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _114 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _116 = fast::clamp(dot(_104, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _118 = 1.0 - precise::min(0.100000001490116119384765625, 1.0);
    float _119 = _118 * _118;
    float3 _121 = fast::normalize(_114 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _125 = abs(dot(_104, _114));
    float _126 = _125 + 9.9999997473787516355514526367188e-06;
    float3 _127 = float3(_116);
    float3 _129 = float3(fast::clamp(dot(_114, _121), 0.0, 1.0));
    float3 _137 = float3(0.5 * _119) + (((_129 * 2.0) * _129) * _119);
    float _138 = _137.x;
    float3 _139 = float3(1.0) - _127;
    float _140 = _139.x;
    float3 _146 = float3(1.0) - precise::max(float3(_126), float3(0.100000001490116119384765625));
    float _147 = _146.x;
    float _157 = precise::max(0.809999942779541015625, 0.001000000047497451305389404296875);
    float _158 = _157 * _157;
    float _160 = fast::clamp(dot(_104, _121), 0.0, 1.0);
    float _164 = (((_160 * _158) - _160) * _160) + 1.0;
    float3 _225 = (((_112 * (_127 * ((mix(1.0, _138, (((_140 * _140) * _140) * _140) * _140) * mix(1.0, _138, (((_147 * _147) * _147) * _147) * _147)) * mix(1.0, 0.662251651287078857421875, _119))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _104, level(8.0)).xyz)) * ((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz * 0.999000012874603271484375)) + ((((mix(float3(0.001000000047497451305389404296875), float3(0.0499995015561580657958984375), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _121), 0.0, 1.0), 5.0))) * ((_158 / (_164 * _164)) * (0.5 / ((_116 * sqrt((((((-9.9999997473787516355514526367188e-06) - _125) * _158) + _126) * _126) + _158)) + (_126 * sqrt(((((-_116) * _158) + _116) * _116) + _158)))))) * _116) * _112) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_114, _104), level(5.400000095367431640625)).xyz) * mix(float3(0.001000000047497451305389404296875), float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_114, _104), 0.0, 1.0), 0.0, 1.0), 5.0) * 0.02770083211362361907958984375))));
    float4 _226 = float4(_225.x, _225.y, _225.z, float4(0.0).w);
    _226.w = 1.0;
    out.out_var_SV_Target0 = float4(_226.x, _226.y, _226.z, _226.w);
    return out;
}

