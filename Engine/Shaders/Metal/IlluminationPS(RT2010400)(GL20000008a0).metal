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
    float _0EmittanceMapGamma_1_2_3;
    char _m6_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m7_pad[48];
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

constant float3 _86 = {};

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
    float4 in_var_COLOR0 [[user(locn5)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> detailTex [[texture(2)]], texturecube<float> Fwd_GlobalProbe [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> DecalOpacityTex [[texture(5)]], texture2d<float> diffuseTex [[texture(6)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _99 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _125;
    if (dot(_99, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _110 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _111 = _110.xyz;
        _125 = _99 * precise::max((_111 * powr(precise::max(dot(_111, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _110.w, float3(0.0)).xyz;
    }
    else
    {
        _125 = _99;
    }
    float4 _136 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _137 = float3(_136.y, _136.x, _86.z);
    float2 _138 = _136.yx;
    _137.z = sqrt(fast::clamp(1.0 + dot(_138, -_138), 0.0, 1.0));
    float _153 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _166 = (PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * in.in_var_COLOR0.xyz;
    float4 _186 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _189 = _137.xy + _186.xy;
    float _193 = _153 + (_153 * _186.w);
    float3 _199 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_189.x, _189.y, _137.z));
    float3 _207 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _209 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _211 = fast::clamp(dot(_199, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _213 = 1.0 - precise::min(_193, 1.0);
    float _214 = _213 * _213;
    float3 _216 = fast::normalize(_209 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _220 = abs(dot(_199, _209));
    float _221 = _220 + 9.9999997473787516355514526367188e-06;
    float3 _222 = float3(_211);
    float3 _224 = float3(fast::clamp(dot(_209, _216), 0.0, 1.0));
    float3 _232 = float3(0.5 * _214) + (((_224 * 2.0) * _224) * _214);
    float _233 = _232.x;
    float3 _234 = float3(1.0) - _222;
    float _235 = _234.x;
    float3 _241 = float3(1.0) - precise::max(float3(_221), float3(0.100000001490116119384765625));
    float _242 = _241.x;
    float _252 = 1.0 - _193;
    float _254 = precise::max(_252 * _252, 0.001000000047497451305389404296875);
    float _255 = _254 * _254;
    float _257 = fast::clamp(dot(_199, _216), 0.0, 1.0);
    float _261 = (((_257 * _255) - _257) * _257) + 1.0;
    float3 _333 = (((_207 * (_222 * ((mix(1.0, _233, (((_235 * _235) * _235) * _235) * _235) * mix(1.0, _233, (((_242 * _242) * _242) * _242) * _242)) * mix(1.0, 0.662251651287078857421875, _214))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _199, level(8.0)).xyz)) * ((_166 + (_166 * _186.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _216), 0.0, 1.0), 5.0))) * ((_255 / (_261 * _261)) * (0.5 / ((_211 * sqrt((((((-9.9999997473787516355514526367188e-06) - _220) * _255) + _221) * _221) + _255)) + (_221 * sqrt(((((-_211) * _255) + _211) * _211) + _255)))))) * _211) * _207) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_209, _199), level(6.0 - (_193 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_209, _199), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _193))))));
    float3 _334 = _333 + _125;
    float4 _335 = float4(_334.x, _334.y, _334.z, float4(0.0).w);
    _335.w = fast::clamp(powr((((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * in.in_var_COLOR0.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
    out.out_var_SV_Target0 = float4(_335.x, _335.y, _335.z, _335.w);
    return out;
}

