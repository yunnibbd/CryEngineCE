#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    float4 MatEmissiveColor;
    char _m3_pad[80];
    float4 CM_DetailTilingAndAlphaRef;
    char _m4_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m5_pad[48];
    float3 _0EmittanceMapGamma_1_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m7_pad[64];
    float4 _0_1_2DecalFalloff_3DecalAlphaMult;
    float4 _0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity;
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

constant float3 _82 = {};

struct IlluminationPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct IlluminationPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texturecube<float> Fwd_GlobalProbe [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> DecalOpacityTex [[texture(4)]], texture2d<float> diffuseTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _94 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _120;
    if (dot(_94, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _105 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _106 = _105.xyz;
        _120 = _94 * precise::max((_106 * powr(precise::max(dot(_106, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.x - 1.0)).xyz * _105.w, float3(0.0)).xyz;
    }
    else
    {
        _120 = _94;
    }
    float4 _131 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _132 = float3(_131.y, _131.x, _82.z);
    float2 _133 = _131.yx;
    _132.z = sqrt(fast::clamp(1.0 + dot(_133, -_133), 0.0, 1.0));
    float _148 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _162 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _132);
    float3 _170 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _172 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _174 = fast::clamp(dot(_162, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _176 = 1.0 - precise::min(_148, 1.0);
    float _177 = _176 * _176;
    float3 _179 = fast::normalize(_172 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _183 = abs(dot(_162, _172));
    float _184 = _183 + 9.9999997473787516355514526367188e-06;
    float3 _185 = float3(_174);
    float3 _187 = float3(fast::clamp(dot(_172, _179), 0.0, 1.0));
    float3 _195 = float3(0.5 * _177) + (((_187 * 2.0) * _187) * _177);
    float _196 = _195.x;
    float3 _197 = float3(1.0) - _185;
    float _198 = _197.x;
    float3 _204 = float3(1.0) - precise::max(float3(_184), float3(0.100000001490116119384765625));
    float _205 = _204.x;
    float _215 = 1.0 - _148;
    float _217 = precise::max(_215 * _215, 0.001000000047497451305389404296875);
    float _218 = _217 * _217;
    float _220 = fast::clamp(dot(_162, _179), 0.0, 1.0);
    float _224 = (((_220 * _218) - _220) * _220) + 1.0;
    float3 _296 = (((_170 * (_185 * ((mix(1.0, _196, (((_198 * _198) * _198) * _198) * _198) * mix(1.0, _196, (((_205 * _205) * _205) * _205) * _205)) * mix(1.0, 0.662251651287078857421875, _177))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _162, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _179), 0.0, 1.0), 5.0))) * ((_218 / (_224 * _224)) * (0.5 / ((_174 * sqrt((((((-9.9999997473787516355514526367188e-06) - _183) * _218) + _184) * _184) + _218)) + (_184 * sqrt(((((-_174) * _218) + _174) * _174) + _218)))))) * _174) * _170) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_172, _162), level(6.0 - (_148 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_172, _162), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _148))))));
    float3 _297 = _296 + _120;
    float4 _298 = float4(_297.x, _297.y, _297.z, float4(0.0).w);
    _298.w = fast::clamp(powr(((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
    out.out_var_SV_Target0 = float4(_298.x, _298.y, _298.z, _298.w);
    return out;
}

