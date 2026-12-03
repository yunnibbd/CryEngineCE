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
    char _m7_pad[32];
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

constant float3 _105 = {};
constant float _106 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> detailTex [[texture(3)]], texture2d<float> Bump2Tex [[texture(4)]], texturecube<float> Fwd_GlobalProbe [[texture(5)]], texture2d<float> smoothnessTex [[texture(6)]], texture2d<float> BlendTex [[texture(7)]], texture2d<float> smoothness2Tex [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _118 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _144;
    if (dot(_118, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _129 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _130 = _129.xyz;
        _144 = _118 * precise::max((_130 * powr(precise::max(dot(_130, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _129.w, float3(0.0)).xyz;
    }
    else
    {
        _144 = _118;
    }
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float4 _167 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _168 = float3(_167.y, _167.x, _105.z);
    float2 _169 = _167.yx;
    _168.z = sqrt(fast::clamp(1.0 + dot(_169, -_169), 0.0, 1.0));
    float _214 = fast::clamp(powr((in.in_var_COLOR0.w * BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x)).x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float2 _218 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float3 _226 = float3(_214);
    float3 _227 = mix(PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(Diffuse2Tex.sample(ssMaterialAnisoHigh, _218).xyz), _226);
    float _233 = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _218).x, _214);
    float3 _237 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _226);
    float4 _241 = Bump2Tex.sample(ssMaterialAnisoHigh, _218);
    float3 _242 = float3(_241.y, _241.x, _105.z);
    float2 _243 = _241.yx;
    _242.z = sqrt(fast::clamp(1.0 + dot(_243, -_243), 0.0, 1.0));
    float3 _250 = mix(_168, _242, _226);
    float4 _269 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _272 = _250.xy + _269.xy;
    float _276 = _233 + (_233 * _269.w);
    float3 _282 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_272.x, _272.y, _250.z));
    float3 _290 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _292 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _294 = fast::clamp(dot(_282, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _296 = 1.0 - precise::min(_276, 1.0);
    float _297 = _296 * _296;
    float3 _299 = fast::normalize(_292 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _303 = abs(dot(_282, _292));
    float _304 = _303 + 9.9999997473787516355514526367188e-06;
    float3 _305 = float3(_294);
    float3 _307 = float3(fast::clamp(dot(_292, _299), 0.0, 1.0));
    float3 _315 = float3(0.5 * _297) + (((_307 * 2.0) * _307) * _297);
    float _316 = _315.x;
    float3 _317 = float3(1.0) - _305;
    float _318 = _317.x;
    float3 _324 = float3(1.0) - precise::max(float3(_304), float3(0.100000001490116119384765625));
    float _325 = _324.x;
    float _335 = 1.0 - _276;
    float _337 = precise::max(_335 * _335, 0.001000000047497451305389404296875);
    float _338 = _337 * _337;
    float _340 = fast::clamp(dot(_282, _299), 0.0, 1.0);
    float _344 = (((_340 * _338) - _340) * _340) + 1.0;
    float4 _396 = Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_292, _282), level(6.0 - (_276 * 6.0)));
    float3 _417 = ((((_290 * (_305 * ((mix(1.0, _316, (((_318 * _318) * _318) * _318) * _318) * mix(1.0, _316, (((_325 * _325) * _325) * _325) * _325)) * mix(1.0, 0.662251651287078857421875, _297))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _282, level(8.0)).xyz)) * ((_227 + (_227 * _269.z)) * fast::clamp(1.0 - dot(_237, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_237, float3(fast::clamp(dot(_237, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _299), 0.0, 1.0), 5.0))) * ((_338 / (_344 * _344)) * (0.5 / ((_294 * sqrt((((((-9.9999997473787516355514526367188e-06) - _303) * _338) + _304) * _304) + _338)) + (_304 * sqrt(((((-_294) * _338) + _294) * _294) + _338)))))) * _294) * _290) + (float3(_396.xyz) * mix(_237, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_292, _282), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _276))))))) + _144;
    float4 _418 = float4(_417.x, _417.y, _417.z, float4(0.0).w);
    _418.w = 1.0;
    float _458 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _468;
    if (abs(_458) > 0.00999999977648258209228515625)
    {
        _468 = (exp(_458 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _458;
    }
    else
    {
        _468 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _469 = length(in.in_var_TEXCOORD3.xyz);
    float _479 = fast::clamp((_469 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _489 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_468 * (_469 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_479 * (2.0 - _479)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _493 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_106, _106, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _519 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_493 * (2.0 - _493)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_469 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _489).xyz, _418.xyz, float3(fast::clamp(_489, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_519.x, _519.y, _519.z, _418.w);
    return out;
}

