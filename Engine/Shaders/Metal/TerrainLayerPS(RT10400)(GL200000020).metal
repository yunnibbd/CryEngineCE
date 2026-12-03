#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float _0DetailTextureStrength_1_2_3;
    char _m4_pad[16];
    float4 _0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade;
    float3 _0_1_2NormalMapBumpiness_3;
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

constant float3 _86 = {};

struct TerrainLayerPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TerrainLayerPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment TerrainLayerPS_out TerrainLayerPS(TerrainLayerPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texturecube<float> Fwd_GlobalProbe [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> terrainBaseTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialTrilinearClamp [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    TerrainLayerPS_out out = {};
    float3 _127 = sqrt((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _139 = fast::clamp(_127 + ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy).xyz - float3(diffuseTex.sample(ssMaterialAnisoHigh, float4(in.in_var_TEXCOORD3.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z)).xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1_2_3), float3(PER_MATERIAL._0DetailTextureStrength_1_2_3), _127)), float3(0.0), float3(1.0));
    float4 _148 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy);
    float3 _149 = float3(_148.y, _148.x, _86.z);
    float2 _150 = _148.yx;
    _149.z = sqrt(fast::clamp(1.0 + dot(_150, -_150), 0.0, 1.0));
    float _165 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x;
    float3 _174 = fast::normalize(float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz) * mix(float3(0.0, 0.0, 1.0), _149, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z)));
    float3 _182 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _184 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _186 = fast::clamp(dot(_174, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _188 = 1.0 - precise::min(_165, 1.0);
    float _189 = _188 * _188;
    float3 _191 = fast::normalize(_184 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _195 = abs(dot(_174, _184));
    float _196 = _195 + 9.9999997473787516355514526367188e-06;
    float3 _197 = float3(_186);
    float3 _199 = float3(fast::clamp(dot(_184, _191), 0.0, 1.0));
    float3 _207 = float3(0.5 * _189) + (((_199 * 2.0) * _199) * _189);
    float _208 = _207.x;
    float3 _209 = float3(1.0) - _197;
    float _210 = _209.x;
    float3 _216 = float3(1.0) - precise::max(float3(_196), float3(0.100000001490116119384765625));
    float _217 = _216.x;
    float _227 = 1.0 - _165;
    float _229 = precise::max(_227 * _227, 0.001000000047497451305389404296875);
    float _230 = _229 * _229;
    float _232 = fast::clamp(dot(_174, _191), 0.0, 1.0);
    float _236 = (((_232 * _230) - _232) * _232) + 1.0;
    float3 _308 = (((_182 * (_197 * ((mix(1.0, _208, (((_210 * _210) * _210) * _210) * _210) * mix(1.0, _208, (((_217 * _217) * _217) * _217) * _217)) * mix(1.0, 0.662251651287078857421875, _189))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _174, level(8.0)).xyz)) * (((_139 * _139) * PER_MATERIAL.MatDifColor.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _191), 0.0, 1.0), 5.0))) * ((_230 / (_236 * _236)) * (0.5 / ((_186 * sqrt((((((-9.9999997473787516355514526367188e-06) - _195) * _230) + _196) * _196) + _230)) + (_196 * sqrt(((((-_186) * _230) + _186) * _186) + _230)))))) * _186) * _182) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_184, _174), level(6.0 - (_165 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_184, _174), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _165))))));
    float4 _309 = float4(_308.x, _308.y, _308.z, float4(0.0).w);
    _309.w = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0)).x;
    out.out_var_SV_Target0 = float4(_309.x, _309.y, _309.z, _309.w);
    return out;
}

