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
    float2 _0_1SSSIndex_2_3;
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

struct anon_cbFog
{
    float4 vfParams;
    float4 vfRampParams;
    float4 vfSunDir;
    packed_float3 vfColGradBase;
    float padding0;
    packed_float3 vfColGradDelta;
    float padding1;
    float4 vfColGradParams;
    float4 vfColGradRadial;
    float4 vfShadowDarkening;
    float4 vfShadowDarkeningSunAmb;
};

struct anon_cbVoxelFog
{
    float4 vfSamplingParams;
    float4 vfDistributionParams;
    float4 vfScatteringParams;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 vfScatteringSecondaryColor;
    float4 vfHeightDensityParams;
    float4 vfHeightDensityRampParams;
    float4 vfDistanceParams;
    float4 vfGlobalEnvProbeParams0;
    float4 vfGlobalEnvProbeParams1;
};

struct anon_cbShadowSampling
{
    float4x4 TexGen0;
    float4x4 TexGen1;
    float4x4 TexGen2;
    float4x4 TexGen3;
    float4 vInvShadowMapSize;
    float4 fDepthTestBias;
    float4 fOneDivFarDist;
    float4 fKernelRadius;
    float4 CloudShadowParams;
    float4 CloudShadowAnimParams;
    float4 irreg_kernel_2d[8];
};

struct anon_cbClouds
{
    float4 CloudShadingColorSun;
    float4 CloudShadingColorSky;
};

struct anon_cbSVOGI
{
    float4 IntegrationMode;
};

struct type_CBPerPassForward
{
    anon_cbFog cbFog;
    anon_cbVoxelFog cbVoxelFog;
    anon_cbShadowSampling cbShadowSampling;
    anon_cbClouds cbClouds;
    anon_cbSVOGI cbSVOGI;
};

constant float3 _101 = {};
constant float _102 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> detailTex [[texture(3)]], texturecube<float> Fwd_GlobalProbe [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> diffuseTex [[texture(6)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _114 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _140;
    if (dot(_114, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _125 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _126 = _125.xyz;
        _140 = _114 * precise::max((_126 * powr(precise::max(dot(_126, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _125.w, float3(0.0)).xyz;
    }
    else
    {
        _140 = _114;
    }
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float4 _163 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _164 = float3(_163.y, _163.x, _101.z);
    float2 _165 = _163.yx;
    _164.z = sqrt(fast::clamp(1.0 + dot(_165, -_165), 0.0, 1.0));
    float _180 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _189 = PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float3 _197 = PER_MATERIAL.MatSpecColor.xyz * specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float4 _216 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _219 = _164.xy + _216.xy;
    float _223 = _180 + (_180 * _216.w);
    float3 _229 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_219.x, _219.y, _164.z));
    float3 _237 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _239 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _241 = fast::clamp(dot(_229, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _243 = 1.0 - precise::min(_223, 1.0);
    float _244 = _243 * _243;
    float3 _246 = fast::normalize(_239 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _250 = abs(dot(_229, _239));
    float _251 = _250 + 9.9999997473787516355514526367188e-06;
    float3 _252 = float3(_241);
    float3 _254 = float3(fast::clamp(dot(_239, _246), 0.0, 1.0));
    float3 _262 = float3(0.5 * _244) + (((_254 * 2.0) * _254) * _244);
    float _263 = _262.x;
    float3 _264 = float3(1.0) - _252;
    float _265 = _264.x;
    float3 _271 = float3(1.0) - precise::max(float3(_251), float3(0.100000001490116119384765625));
    float _272 = _271.x;
    float _282 = 1.0 - _223;
    float _284 = precise::max(_282 * _282, 0.001000000047497451305389404296875);
    float _285 = _284 * _284;
    float _287 = fast::clamp(dot(_229, _246), 0.0, 1.0);
    float _291 = (((_287 * _285) - _287) * _287) + 1.0;
    float3 _363 = (((_237 * (_252 * ((mix(1.0, _263, (((_265 * _265) * _265) * _265) * _265) * mix(1.0, _263, (((_272 * _272) * _272) * _272) * _272)) * mix(1.0, 0.662251651287078857421875, _244))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _229, level(8.0)).xyz)) * ((_189 + (_189 * _216.z)) * fast::clamp(1.0 - dot(_197, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_197, float3(fast::clamp(dot(_197, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _246), 0.0, 1.0), 5.0))) * ((_285 / (_291 * _291)) * (0.5 / ((_241 * sqrt((((((-9.9999997473787516355514526367188e-06) - _250) * _285) + _251) * _251) + _285)) + (_251 * sqrt(((((-_241) * _285) + _241) * _241) + _285)))))) * _241) * _237) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_239, _229), level(6.0 - (_223 * 6.0))).xyz) * mix(_197, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_239, _229), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _223))))));
    float3 _364 = _363 + _140;
    float4 _365 = float4(_364.x, _364.y, _364.z, float4(0.0).w);
    _365.w = 1.0;
    float _405 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _415;
    if (abs(_405) > 0.00999999977648258209228515625)
    {
        _415 = (exp(_405 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _405;
    }
    else
    {
        _415 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _416 = length(in.in_var_TEXCOORD3.xyz);
    float _426 = fast::clamp((_416 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _436 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_415 * (_416 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_426 * (2.0 - _426)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _440 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_102, _102, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _466 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_440 * (2.0 - _440)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_416 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _436).xyz, _365.xyz, float3(fast::clamp(_436, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_466.x, _466.y, _466.z, _365.w);
    return out;
}

