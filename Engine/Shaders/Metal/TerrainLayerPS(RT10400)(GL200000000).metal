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
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment TerrainLayerPS_out TerrainLayerPS(TerrainLayerPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texturecube<float> Fwd_GlobalProbe [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> terrainBaseTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialTrilinearClamp [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    TerrainLayerPS_out out = {};
    float3 _118 = sqrt((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _130 = fast::clamp(_118 + ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy).xyz - float3(diffuseTex.sample(ssMaterialAnisoHigh, float4(in.in_var_TEXCOORD3.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z)).xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1_2_3), float3(PER_MATERIAL._0DetailTextureStrength_1_2_3), _118)), float3(0.0), float3(1.0));
    float _144 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x;
    float3 _148 = fast::normalize(in.in_var_TEXCOORD1.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _156 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _158 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _160 = fast::clamp(dot(_148, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _162 = 1.0 - precise::min(_144, 1.0);
    float _163 = _162 * _162;
    float3 _165 = fast::normalize(_158 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _169 = abs(dot(_148, _158));
    float _170 = _169 + 9.9999997473787516355514526367188e-06;
    float3 _171 = float3(_160);
    float3 _173 = float3(fast::clamp(dot(_158, _165), 0.0, 1.0));
    float3 _181 = float3(0.5 * _163) + (((_173 * 2.0) * _173) * _163);
    float _182 = _181.x;
    float3 _183 = float3(1.0) - _171;
    float _184 = _183.x;
    float3 _190 = float3(1.0) - precise::max(float3(_170), float3(0.100000001490116119384765625));
    float _191 = _190.x;
    float _201 = 1.0 - _144;
    float _203 = precise::max(_201 * _201, 0.001000000047497451305389404296875);
    float _204 = _203 * _203;
    float _206 = fast::clamp(dot(_148, _165), 0.0, 1.0);
    float _210 = (((_206 * _204) - _206) * _206) + 1.0;
    float3 _282 = (((_156 * (_171 * ((mix(1.0, _182, (((_184 * _184) * _184) * _184) * _184) * mix(1.0, _182, (((_191 * _191) * _191) * _191) * _191)) * mix(1.0, 0.662251651287078857421875, _163))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _148, level(8.0)).xyz)) * (((_130 * _130) * PER_MATERIAL.MatDifColor.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _165), 0.0, 1.0), 5.0))) * ((_204 / (_210 * _210)) * (0.5 / ((_160 * sqrt((((((-9.9999997473787516355514526367188e-06) - _169) * _204) + _170) * _170) + _204)) + (_170 * sqrt(((((-_160) * _204) + _160) * _160) + _204)))))) * _160) * _156) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_158, _148), level(6.0 - (_144 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_158, _148), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _144))))));
    float4 _283 = float4(_282.x, _282.y, _282.z, float4(0.0).w);
    _283.w = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0)).x;
    out.out_var_SV_Target0 = float4(_283.x, _283.y, _283.z, _283.w);
    return out;
}

