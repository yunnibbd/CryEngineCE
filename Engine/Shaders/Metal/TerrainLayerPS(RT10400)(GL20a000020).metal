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
    float4 _0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias;
    float _0SelfShadowStrength_1_2_3;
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

constant float3 _87 = {};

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

fragment TerrainLayerPS_out TerrainLayerPS(TerrainLayerPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texturecube<float> Fwd_GlobalProbe [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> terrainBaseTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], texture2d<float> heightTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialTrilinearClamp [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    TerrainLayerPS_out out = {};
    float3 _128 = sqrt((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _140 = fast::clamp(_128 + ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy).xyz - float3(diffuseTex.sample(ssMaterialAnisoHigh, float4(in.in_var_TEXCOORD3.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z)).xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), float3(PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), _128)), float3(0.0), float3(1.0));
    float4 _149 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy);
    float3 _150 = float3(_149.y, _149.x, _87.z);
    float2 _151 = _149.yx;
    _150.z = sqrt(fast::clamp(1.0 + dot(_151, -_151), 0.0, 1.0));
    float _166 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x;
    float3 _175 = fast::normalize(float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz) * mix(float3(0.0, 0.0, 1.0), _150, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z)));
    float3 _183 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _185 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _187 = fast::clamp(dot(_175, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _189 = 1.0 - precise::min(_166, 1.0);
    float _190 = _189 * _189;
    float3 _192 = fast::normalize(_185 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _196 = abs(dot(_175, _185));
    float _197 = _196 + 9.9999997473787516355514526367188e-06;
    float3 _198 = float3(_187);
    float3 _200 = float3(fast::clamp(dot(_185, _192), 0.0, 1.0));
    float3 _208 = float3(0.5 * _190) + (((_200 * 2.0) * _200) * _190);
    float _209 = _208.x;
    float3 _210 = float3(1.0) - _198;
    float _211 = _210.x;
    float3 _217 = float3(1.0) - precise::max(float3(_197), float3(0.100000001490116119384765625));
    float _218 = _217.x;
    float _228 = 1.0 - _166;
    float _230 = precise::max(_228 * _228, 0.001000000047497451305389404296875);
    float _231 = _230 * _230;
    float _233 = fast::clamp(dot(_175, _192), 0.0, 1.0);
    float _237 = (((_233 * _231) - _233) * _233) + 1.0;
    float3 _309 = (((_183 * (_198 * ((mix(1.0, _209, (((_211 * _211) * _211) * _211) * _211) * mix(1.0, _209, (((_218 * _218) * _218) * _218) * _218)) * mix(1.0, 0.662251651287078857421875, _190))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _175, level(8.0)).xyz)) * (((_140 * _140) * PER_MATERIAL.MatDifColor.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _192), 0.0, 1.0), 5.0))) * ((_231 / (_237 * _237)) * (0.5 / ((_187 * sqrt((((((-9.9999997473787516355514526367188e-06) - _196) * _231) + _197) * _197) + _231)) + (_197 * sqrt(((((-_187) * _231) + _187) * _187) + _231)))))) * _187) * _183) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_185, _175), level(6.0 - (_166 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_185, _175), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _166))))));
    float4 _310 = float4(_309.x, _309.y, _309.z, float4(0.0).w);
    float4 _314 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _315 = _314.x;
    _310.w = fast::clamp(powr((_315 * fast::clamp(fast::clamp((_315 * 2.0) - 1.0, 0.0, 1.0) + heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x, 0.0, 1.0)) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.x), PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.y), 0.0, 1.0);
    out.out_var_SV_Target0 = float4(_310.x, _310.y, _310.z, _310.w);
    return out;
}

