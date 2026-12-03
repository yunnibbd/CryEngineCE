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

constant float3 _106 = {};
constant float _107 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> specularTex [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> detailTex [[texture(4)]], texture2d<float> Bump2Tex [[texture(5)]], texturecube<float> Fwd_GlobalProbe [[texture(6)]], texture2d<float> smoothnessTex [[texture(7)]], texture2d<float> BlendTex [[texture(8)]], texture2d<float> smoothness2Tex [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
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
    float3 _157 = float3(_156.y, _156.x, _106.z);
    float2 _158 = _156.yx;
    _157.z = sqrt(fast::clamp(1.0 + dot(_158, -_158), 0.0, 1.0));
    float _209 = fast::clamp(powr((in.in_var_COLOR0.w * BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x)).x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float2 _213 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float3 _221 = float3(_209);
    float3 _222 = mix(PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(Diffuse2Tex.sample(ssMaterialAnisoHigh, _213).xyz), _221);
    float _228 = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _213).x, _209);
    float3 _232 = mix(PER_MATERIAL.MatSpecColor.xyz * specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _221);
    float4 _236 = Bump2Tex.sample(ssMaterialAnisoHigh, _213);
    float3 _237 = float3(_236.y, _236.x, _106.z);
    float2 _238 = _236.yx;
    _237.z = sqrt(fast::clamp(1.0 + dot(_238, -_238), 0.0, 1.0));
    float3 _245 = mix(_157, _237, _221);
    float4 _265 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _268 = _245.xy + _265.xy;
    float _272 = _228 + (_228 * _265.w);
    float3 _278 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_268.x, _268.y, _245.z));
    float3 _286 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _288 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _290 = fast::clamp(dot(_278, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _292 = 1.0 - precise::min(_272, 1.0);
    float _293 = _292 * _292;
    float3 _295 = fast::normalize(_288 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _299 = abs(dot(_278, _288));
    float _300 = _299 + 9.9999997473787516355514526367188e-06;
    float3 _301 = float3(_290);
    float3 _303 = float3(fast::clamp(dot(_288, _295), 0.0, 1.0));
    float3 _311 = float3(0.5 * _293) + (((_303 * 2.0) * _303) * _293);
    float _312 = _311.x;
    float3 _313 = float3(1.0) - _301;
    float _314 = _313.x;
    float3 _320 = float3(1.0) - precise::max(float3(_300), float3(0.100000001490116119384765625));
    float _321 = _320.x;
    float _331 = 1.0 - _272;
    float _333 = precise::max(_331 * _331, 0.001000000047497451305389404296875);
    float _334 = _333 * _333;
    float _336 = fast::clamp(dot(_278, _295), 0.0, 1.0);
    float _340 = (((_336 * _334) - _336) * _336) + 1.0;
    float4 _392 = Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_288, _278), level(6.0 - (_272 * 6.0)));
    float3 _413 = ((((_286 * (_301 * ((mix(1.0, _312, (((_314 * _314) * _314) * _314) * _314) * mix(1.0, _312, (((_321 * _321) * _321) * _321) * _321)) * mix(1.0, 0.662251651287078857421875, _293))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _278, level(8.0)).xyz)) * ((_222 + (_222 * _265.z)) * fast::clamp(1.0 - dot(_232, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_232, float3(fast::clamp(dot(_232, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _295), 0.0, 1.0), 5.0))) * ((_334 / (_340 * _340)) * (0.5 / ((_290 * sqrt((((((-9.9999997473787516355514526367188e-06) - _299) * _334) + _300) * _300) + _334)) + (_300 * sqrt(((((-_290) * _334) + _290) * _290) + _334)))))) * _290) * _286) + (float3(_392.xyz) * mix(_232, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_288, _278), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _272))))))) + _145;
    float4 _414 = float4(_413.x, _413.y, _413.z, float4(0.0).w);
    _414.w = 1.0;
    float _454 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _464;
    if (abs(_454) > 0.00999999977648258209228515625)
    {
        _464 = (exp(_454 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _454;
    }
    else
    {
        _464 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _465 = length(in.in_var_TEXCOORD3.xyz);
    float _475 = fast::clamp((_465 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _485 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_464 * (_465 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_475 * (2.0 - _475)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _489 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_107, _107, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _515 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_489 * (2.0 - _489)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_465 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _485).xyz, _414.xyz, float3(fast::clamp(_485, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_515.x, _515.y, _515.z, _414.w);
    return out;
}

