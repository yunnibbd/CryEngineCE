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
    float3 _119 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _145;
    if (dot(_119, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _130 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _131 = _130.xyz;
        _145 = _119 * precise::max((_131 * powr(precise::max(dot(_131, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _130.w, float3(0.0)).xyz;
    }
    else
    {
        _145 = _119;
    }
    float4 _156 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _157 = float3(_156.y, _156.x, _105.z);
    float2 _158 = _156.yx;
    _157.z = sqrt(fast::clamp(1.0 + dot(_158, -_158), 0.0, 1.0));
    float _203 = fast::clamp(powr((in.in_var_COLOR0.w * BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x)).x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float2 _207 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float3 _215 = float3(_203);
    float _222 = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _207).x, _203);
    float3 _226 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _215);
    float4 _230 = Bump2Tex.sample(ssMaterialAnisoHigh, _207);
    float3 _231 = float3(_230.y, _230.x, _105.z);
    float2 _232 = _230.yx;
    _231.z = sqrt(fast::clamp(1.0 + dot(_232, -_232), 0.0, 1.0));
    float3 _239 = mix(_157, _231, _215);
    float3 _241 = mix(PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(Diffuse2Tex.sample(ssMaterialAnisoHigh, _207).xyz), _215) * in.in_var_COLOR0.xyz;
    float4 _261 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _264 = _239.xy + _261.xy;
    float _268 = _222 + (_222 * _261.w);
    float3 _274 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_264.x, _264.y, _239.z));
    float3 _282 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _284 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _286 = fast::clamp(dot(_274, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _288 = 1.0 - precise::min(_268, 1.0);
    float _289 = _288 * _288;
    float3 _291 = fast::normalize(_284 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _295 = abs(dot(_274, _284));
    float _296 = _295 + 9.9999997473787516355514526367188e-06;
    float3 _297 = float3(_286);
    float3 _299 = float3(fast::clamp(dot(_284, _291), 0.0, 1.0));
    float3 _307 = float3(0.5 * _289) + (((_299 * 2.0) * _299) * _289);
    float _308 = _307.x;
    float3 _309 = float3(1.0) - _297;
    float _310 = _309.x;
    float3 _316 = float3(1.0) - precise::max(float3(_296), float3(0.100000001490116119384765625));
    float _317 = _316.x;
    float _327 = 1.0 - _268;
    float _329 = precise::max(_327 * _327, 0.001000000047497451305389404296875);
    float _330 = _329 * _329;
    float _332 = fast::clamp(dot(_274, _291), 0.0, 1.0);
    float _336 = (((_332 * _330) - _332) * _332) + 1.0;
    float4 _388 = Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_284, _274), level(6.0 - (_268 * 6.0)));
    float3 _409 = ((((_282 * (_297 * ((mix(1.0, _308, (((_310 * _310) * _310) * _310) * _310) * mix(1.0, _308, (((_317 * _317) * _317) * _317) * _317)) * mix(1.0, 0.662251651287078857421875, _289))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _274, level(8.0)).xyz)) * ((_241 + (_241 * _261.z)) * fast::clamp(1.0 - dot(_226, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_226, float3(fast::clamp(dot(_226, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _291), 0.0, 1.0), 5.0))) * ((_330 / (_336 * _336)) * (0.5 / ((_286 * sqrt((((((-9.9999997473787516355514526367188e-06) - _295) * _330) + _296) * _296) + _330)) + (_296 * sqrt(((((-_286) * _330) + _286) * _286) + _330)))))) * _286) * _282) + (float3(_388.xyz) * mix(_226, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_284, _274), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _268))))))) + _145;
    float4 _410 = float4(_409.x, _409.y, _409.z, float4(0.0).w);
    _410.w = 1.0;
    float _450 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _460;
    if (abs(_450) > 0.00999999977648258209228515625)
    {
        _460 = (exp(_450 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _450;
    }
    else
    {
        _460 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _461 = length(in.in_var_TEXCOORD3.xyz);
    float _471 = fast::clamp((_461 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _481 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_460 * (_461 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_471 * (2.0 - _471)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _485 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_106, _106, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _511 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_485 * (2.0 - _485)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_461 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _481).xyz, _410.xyz, float3(fast::clamp(_481, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_511.x, _511.y, _511.z, _410.w);
    return out;
}

