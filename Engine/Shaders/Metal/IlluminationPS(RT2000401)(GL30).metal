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
    char _m6_pad[64];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

constant float3 _103 = {};
constant float _104 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> Bump2Tex [[texture(3)]], texturecube<float> Fwd_GlobalProbe [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> BlendTex [[texture(6)]], texture2d<float> smoothness2Tex [[texture(7)]], texture2d<float> diffuseTex [[texture(8)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _116 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _142;
    if (dot(_116, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _127 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _128 = _127.xyz;
        _142 = _116 * precise::max((_128 * powr(precise::max(dot(_128, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _127.w, float3(0.0)).xyz;
    }
    else
    {
        _142 = _116;
    }
    float4 _153 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _154 = float3(_153.y, _153.x, _103.z);
    float2 _155 = _153.yx;
    _154.z = sqrt(fast::clamp(1.0 + dot(_155, -_155), 0.0, 1.0));
    float _200 = fast::clamp(powr((in.in_var_COLOR0.w * BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x)).x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float2 _204 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float3 _212 = float3(_200);
    float _219 = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _204).x, _200);
    float3 _223 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _212);
    float4 _227 = Bump2Tex.sample(ssMaterialAnisoHigh, _204);
    float3 _228 = float3(_227.y, _227.x, _103.z);
    float2 _229 = _227.yx;
    _228.z = sqrt(fast::clamp(1.0 + dot(_229, -_229), 0.0, 1.0));
    float3 _239 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * mix(_154, _228, _212));
    float3 _247 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _249 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _251 = fast::clamp(dot(_239, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _253 = 1.0 - precise::min(_219, 1.0);
    float _254 = _253 * _253;
    float3 _256 = fast::normalize(_249 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _260 = abs(dot(_239, _249));
    float _261 = _260 + 9.9999997473787516355514526367188e-06;
    float3 _262 = float3(_251);
    float3 _264 = float3(fast::clamp(dot(_249, _256), 0.0, 1.0));
    float3 _272 = float3(0.5 * _254) + (((_264 * 2.0) * _264) * _254);
    float _273 = _272.x;
    float3 _274 = float3(1.0) - _262;
    float _275 = _274.x;
    float3 _281 = float3(1.0) - precise::max(float3(_261), float3(0.100000001490116119384765625));
    float _282 = _281.x;
    float _292 = 1.0 - _219;
    float _294 = precise::max(_292 * _292, 0.001000000047497451305389404296875);
    float _295 = _294 * _294;
    float _297 = fast::clamp(dot(_239, _256), 0.0, 1.0);
    float _301 = (((_297 * _295) - _297) * _297) + 1.0;
    float3 _373 = (((_247 * (_262 * ((mix(1.0, _273, (((_275 * _275) * _275) * _275) * _275) * mix(1.0, _273, (((_282 * _282) * _282) * _282) * _282)) * mix(1.0, 0.662251651287078857421875, _254))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _239, level(8.0)).xyz)) * (mix(PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(Diffuse2Tex.sample(ssMaterialAnisoHigh, _204).xyz), _212) * fast::clamp(1.0 - dot(_223, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_223, float3(fast::clamp(dot(_223, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _256), 0.0, 1.0), 5.0))) * ((_295 / (_301 * _301)) * (0.5 / ((_251 * sqrt((((((-9.9999997473787516355514526367188e-06) - _260) * _295) + _261) * _261) + _295)) + (_261 * sqrt(((((-_251) * _295) + _251) * _251) + _295)))))) * _251) * _247) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_249, _239), level(6.0 - (_219 * 6.0))).xyz) * mix(_223, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_249, _239), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _219))))));
    float3 _374 = _373 + _142;
    float4 _375 = float4(_374.x, _374.y, _374.z, float4(0.0).w);
    _375.w = 1.0;
    float _415 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _425;
    if (abs(_415) > 0.00999999977648258209228515625)
    {
        _425 = (exp(_415 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _415;
    }
    else
    {
        _425 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _426 = length(in.in_var_TEXCOORD3.xyz);
    float _436 = fast::clamp((_426 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _446 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_425 * (_426 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_436 * (2.0 - _436)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _450 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_104, _104, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _476 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_450 * (2.0 - _450)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_426 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _446).xyz, _375.xyz, float3(fast::clamp(_446, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_476.x, _476.y, _476.z, _375.w);
    return out;
}

