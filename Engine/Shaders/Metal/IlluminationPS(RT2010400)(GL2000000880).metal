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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> detailTex [[texture(1)]], texturecube<float> Fwd_GlobalProbe [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> DecalOpacityTex [[texture(4)]], texture2d<float> diffuseTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _97 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _123;
    if (dot(_97, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _108 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _109 = _108.xyz;
        _123 = _97 * precise::max((_109 * powr(precise::max(dot(_109, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _108.w, float3(0.0)).xyz;
    }
    else
    {
        _123 = _97;
    }
    float _139 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _152 = (PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * in.in_var_COLOR0.xyz;
    float4 _172 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float _176 = _139 + (_139 * _172.w);
    float3 _182 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_172.x, _172.y, float3(0.0, 0.0, 1.0).z));
    float3 _190 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _192 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _194 = fast::clamp(dot(_182, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _196 = 1.0 - precise::min(_176, 1.0);
    float _197 = _196 * _196;
    float3 _199 = fast::normalize(_192 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _203 = abs(dot(_182, _192));
    float _204 = _203 + 9.9999997473787516355514526367188e-06;
    float3 _205 = float3(_194);
    float3 _207 = float3(fast::clamp(dot(_192, _199), 0.0, 1.0));
    float3 _215 = float3(0.5 * _197) + (((_207 * 2.0) * _207) * _197);
    float _216 = _215.x;
    float3 _217 = float3(1.0) - _205;
    float _218 = _217.x;
    float3 _224 = float3(1.0) - precise::max(float3(_204), float3(0.100000001490116119384765625));
    float _225 = _224.x;
    float _235 = 1.0 - _176;
    float _237 = precise::max(_235 * _235, 0.001000000047497451305389404296875);
    float _238 = _237 * _237;
    float _240 = fast::clamp(dot(_182, _199), 0.0, 1.0);
    float _244 = (((_240 * _238) - _240) * _240) + 1.0;
    float3 _316 = (((_190 * (_205 * ((mix(1.0, _216, (((_218 * _218) * _218) * _218) * _218) * mix(1.0, _216, (((_225 * _225) * _225) * _225) * _225)) * mix(1.0, 0.662251651287078857421875, _197))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _182, level(8.0)).xyz)) * ((_152 + (_152 * _172.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _199), 0.0, 1.0), 5.0))) * ((_238 / (_244 * _244)) * (0.5 / ((_194 * sqrt((((((-9.9999997473787516355514526367188e-06) - _203) * _238) + _204) * _204) + _238)) + (_204 * sqrt(((((-_194) * _238) + _194) * _194) + _238)))))) * _194) * _190) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_192, _182), level(6.0 - (_176 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_192, _182), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _176))))));
    float3 _317 = _316 + _123;
    float4 _318 = float4(_317.x, _317.y, _317.z, float4(0.0).w);
    _318.w = fast::clamp(powr((((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * in.in_var_COLOR0.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
    out.out_var_SV_Target0 = float4(_318.x, _318.y, _318.z, _318.w);
    return out;
}

