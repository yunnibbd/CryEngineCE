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
    char _m6_pad[88];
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

constant float _96 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texturecube<float> Fwd_GlobalProbe [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _109 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _135;
    if (dot(_109, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _120 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _121 = _120.xyz;
        _135 = _109 * precise::max((_121 * powr(precise::max(dot(_121, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _120.w, float3(0.0)).xyz;
    }
    else
    {
        _135 = _109;
    }
    float _151 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _166 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
    float3 _174 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _176 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _178 = fast::clamp(dot(_166, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _180 = 1.0 - precise::min(_151, 1.0);
    float _181 = _180 * _180;
    float3 _183 = fast::normalize(_176 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _187 = abs(dot(_166, _176));
    float _188 = _187 + 9.9999997473787516355514526367188e-06;
    float3 _189 = float3(_178);
    float3 _191 = float3(fast::clamp(dot(_176, _183), 0.0, 1.0));
    float3 _199 = float3(0.5 * _181) + (((_191 * 2.0) * _191) * _181);
    float _200 = _199.x;
    float3 _201 = float3(1.0) - _189;
    float _202 = _201.x;
    float3 _208 = float3(1.0) - precise::max(float3(_188), float3(0.100000001490116119384765625));
    float _209 = _208.x;
    float _219 = 1.0 - _151;
    float _221 = precise::max(_219 * _219, 0.001000000047497451305389404296875);
    float _222 = _221 * _221;
    float _224 = fast::clamp(dot(_166, _183), 0.0, 1.0);
    float _228 = (((_224 * _222) - _224) * _224) + 1.0;
    float3 _300 = (((_174 * (_189 * ((mix(1.0, _200, (((_202 * _202) * _202) * _202) * _202) * mix(1.0, _200, (((_209 * _209) * _209) * _209) * _209)) * mix(1.0, 0.662251651287078857421875, _181))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _166, level(8.0)).xyz)) * (((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _183), 0.0, 1.0), 5.0))) * ((_222 / (_228 * _228)) * (0.5 / ((_178 * sqrt((((((-9.9999997473787516355514526367188e-06) - _187) * _222) + _188) * _188) + _222)) + (_188 * sqrt(((((-_178) * _222) + _178) * _178) + _222)))))) * _178) * _174) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_176, _166), level(6.0 - (_151 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_176, _166), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _151))))));
    float3 _301 = _300 + _135;
    float4 _302 = float4(_301.x, _301.y, _301.z, float4(0.0).w);
    _302.w = (PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * in.in_var_COLOR0.w;
    float _353 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _363;
    if (abs(_353) > 0.00999999977648258209228515625)
    {
        _363 = (exp(_353 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _353;
    }
    else
    {
        _363 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _364 = length(in.in_var_TEXCOORD3.xyz);
    float _374 = fast::clamp((_364 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _384 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_363 * (_364 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_374 * (2.0 - _374)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _388 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_96, _96, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _414 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_388 * (2.0 - _388)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_364 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _384).xyz, _302.xyz, float3(fast::clamp(_384, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_414.x, _414.y, _414.z, _302.w);
    return out;
}

