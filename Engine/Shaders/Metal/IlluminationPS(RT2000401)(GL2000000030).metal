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
    float3 _117 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _143;
    if (dot(_117, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _128 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _129 = _128.xyz;
        _143 = _117 * precise::max((_129 * powr(precise::max(dot(_129, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _128.w, float3(0.0)).xyz;
    }
    else
    {
        _143 = _117;
    }
    float4 _154 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _155 = float3(_154.y, _154.x, _103.z);
    float2 _156 = _154.yx;
    _155.z = sqrt(fast::clamp(1.0 + dot(_156, -_156), 0.0, 1.0));
    float _201 = fast::clamp(powr((in.in_var_COLOR0.w * BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x)).x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float2 _205 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float3 _213 = float3(_201);
    float _220 = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _205).x, _201);
    float3 _224 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _213);
    float4 _228 = Bump2Tex.sample(ssMaterialAnisoHigh, _205);
    float3 _229 = float3(_228.y, _228.x, _103.z);
    float2 _230 = _228.yx;
    _229.z = sqrt(fast::clamp(1.0 + dot(_230, -_230), 0.0, 1.0));
    float3 _242 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * mix(_155, _229, _213));
    float3 _250 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _252 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _254 = fast::clamp(dot(_242, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _256 = 1.0 - precise::min(_220, 1.0);
    float _257 = _256 * _256;
    float3 _259 = fast::normalize(_252 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _263 = abs(dot(_242, _252));
    float _264 = _263 + 9.9999997473787516355514526367188e-06;
    float3 _265 = float3(_254);
    float3 _267 = float3(fast::clamp(dot(_252, _259), 0.0, 1.0));
    float3 _275 = float3(0.5 * _257) + (((_267 * 2.0) * _267) * _257);
    float _276 = _275.x;
    float3 _277 = float3(1.0) - _265;
    float _278 = _277.x;
    float3 _284 = float3(1.0) - precise::max(float3(_264), float3(0.100000001490116119384765625));
    float _285 = _284.x;
    float _295 = 1.0 - _220;
    float _297 = precise::max(_295 * _295, 0.001000000047497451305389404296875);
    float _298 = _297 * _297;
    float _300 = fast::clamp(dot(_242, _259), 0.0, 1.0);
    float _304 = (((_300 * _298) - _300) * _300) + 1.0;
    float3 _376 = (((_250 * (_265 * ((mix(1.0, _276, (((_278 * _278) * _278) * _278) * _278) * mix(1.0, _276, (((_285 * _285) * _285) * _285) * _285)) * mix(1.0, 0.662251651287078857421875, _257))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _242, level(8.0)).xyz)) * ((mix(PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(Diffuse2Tex.sample(ssMaterialAnisoHigh, _205).xyz), _213) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(_224, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_224, float3(fast::clamp(dot(_224, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _259), 0.0, 1.0), 5.0))) * ((_298 / (_304 * _304)) * (0.5 / ((_254 * sqrt((((((-9.9999997473787516355514526367188e-06) - _263) * _298) + _264) * _264) + _298)) + (_264 * sqrt(((((-_254) * _298) + _254) * _254) + _298)))))) * _254) * _250) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_252, _242), level(6.0 - (_220 * 6.0))).xyz) * mix(_224, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_252, _242), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _220))))));
    float3 _377 = _376 + _143;
    float4 _378 = float4(_377.x, _377.y, _377.z, float4(0.0).w);
    _378.w = 1.0;
    float _418 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _428;
    if (abs(_418) > 0.00999999977648258209228515625)
    {
        _428 = (exp(_418 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _418;
    }
    else
    {
        _428 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _429 = length(in.in_var_TEXCOORD3.xyz);
    float _439 = fast::clamp((_429 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _449 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_428 * (_429 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_439 * (2.0 - _439)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _453 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_104, _104, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _479 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_453 * (2.0 - _453)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_429 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _449).xyz, _378.xyz, float3(fast::clamp(_449, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_479.x, _479.y, _479.z, _378.w);
    return out;
}

