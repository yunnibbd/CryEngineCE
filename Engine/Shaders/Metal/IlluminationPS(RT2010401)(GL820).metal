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
    char _m6_pad[80];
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

constant float3 _102 = {};
constant float _103 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texturecube<float> Fwd_GlobalProbe [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> DecalOpacityTex [[texture(4)]], texture2d<float> diffuseTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _115 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _141;
    if (dot(_115, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _126 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _127 = _126.xyz;
        _141 = _115 * fast::max((_127 * powr(fast::max(dot(_127, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _126.w, float3(0.0)).xyz;
    }
    else
    {
        _141 = _115;
    }
    float4 _152 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _153 = float3(_152.y, _152.x, _102.z);
    float2 _154 = _152.yx;
    _153.z = sqrt(fast::clamp(1.0 + dot(_154, -_154), 0.0, 1.0));
    float _169 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _181 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _153);
    float3 _189 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _191 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _193 = fast::clamp(dot(_181, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _195 = 1.0 - fast::min(_169, 1.0);
    float _196 = _195 * _195;
    float3 _198 = fast::normalize(_191 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _202 = abs(dot(_181, _191));
    float _203 = _202 + 9.9999997473787516355514526367188e-06;
    float3 _204 = float3(_193);
    float3 _206 = float3(fast::clamp(dot(_191, _198), 0.0, 1.0));
    float3 _214 = float3(0.5 * _196) + (((_206 * 2.0) * _206) * _196);
    float _215 = _214.x;
    float3 _216 = float3(1.0) - _204;
    float _217 = _216.x;
    float3 _223 = float3(1.0) - fast::max(float3(_203), float3(0.100000001490116119384765625));
    float _224 = _223.x;
    float _234 = 1.0 - _169;
    float _236 = fast::max(_234 * _234, 0.001000000047497451305389404296875);
    float _237 = _236 * _236;
    float _239 = fast::clamp(dot(_181, _198), 0.0, 1.0);
    float _243 = (((_239 * _237) - _239) * _239) + 1.0;
    float3 _313 = (((_189 * (_204 * ((mix(1.0, _215, (((_217 * _217) * _217) * _217) * _217) * mix(1.0, _215, (((_224 * _224) * _224) * _224) * _224)) * mix(1.0, 0.662251651287078857421875, _196))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _181, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _198), 0.0, 1.0), 5.0))) * ((_237 / (_243 * _243)) * (0.5 / ((_193 * sqrt((((((-9.9999997473787516355514526367188e-06) - _202) * _237) + _203) * _203) + _237)) + (_203 * sqrt(((((-_193) * _237) + _193) * _193) + _237)))))) * _193) * _189) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_191, _181), level(6.0 - (_169 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_191, _181), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _169))))));
    float3 _314 = _313 + _141;
    float4 _315 = float4(_314.x, _314.y, _314.z, float4(0.0).w);
    _315.w = fast::clamp(powr(((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
    float _379 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _389;
    if (abs(_379) > 0.00999999977648258209228515625)
    {
        _389 = (exp(_379 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _379;
    }
    else
    {
        _389 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _390 = length(in.in_var_TEXCOORD3.xyz);
    float _400 = fast::clamp((_390 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _410 = fast::max(1.0 - ((1.0 - fast::clamp(exp2(-(_389 * (_390 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_400 * (2.0 - _400)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _414 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_103, _103, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _440 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_414 * (2.0 - _414)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_390 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _410).xyz, _315.xyz, float3(fast::clamp(_410, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_440.x, _440.y, _440.z, _315.w);
    return out;
}

