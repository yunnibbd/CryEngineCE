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
    float3 _0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m7_pad[64];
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

constant float3 _98 = {};
constant float _99 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texturecube<float> Fwd_GlobalProbe [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _112 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _138;
    if (dot(_112, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _123 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _124 = _123.xyz;
        _138 = _112 * precise::max((_124 * powr(precise::max(dot(_124, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.x - 1.0)).xyz * _123.w, float3(0.0)).xyz;
    }
    else
    {
        _138 = _112;
    }
    float4 _149 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _150 = float3(_149.y, _149.x, _98.z);
    float2 _151 = _149.yx;
    _150.z = sqrt(fast::clamp(1.0 + dot(_151, -_151), 0.0, 1.0));
    float _166 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _182 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _150);
    float3 _190 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _192 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _194 = fast::clamp(dot(_182, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _196 = 1.0 - precise::min(_166, 1.0);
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
    float _235 = 1.0 - _166;
    float _237 = precise::max(_235 * _235, 0.001000000047497451305389404296875);
    float _238 = _237 * _237;
    float _240 = fast::clamp(dot(_182, _199), 0.0, 1.0);
    float _244 = (((_240 * _238) - _240) * _240) + 1.0;
    float3 _316 = (((_190 * (_205 * ((mix(1.0, _216, (((_218 * _218) * _218) * _218) * _218) * mix(1.0, _216, (((_225 * _225) * _225) * _225) * _225)) * mix(1.0, 0.662251651287078857421875, _197))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _182, level(8.0)).xyz)) * (((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _199), 0.0, 1.0), 5.0))) * ((_238 / (_244 * _244)) * (0.5 / ((_194 * sqrt((((((-9.9999997473787516355514526367188e-06) - _203) * _238) + _204) * _204) + _238)) + (_204 * sqrt(((((-_194) * _238) + _194) * _194) + _238)))))) * _194) * _190) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_192, _182), level(6.0 - (_166 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_192, _182), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _166))))));
    float3 _317 = _316 + _138;
    float4 _318 = float4(_317.x, _317.y, _317.z, float4(0.0).w);
    _318.w = 1.0;
    float _358 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _368;
    if (abs(_358) > 0.00999999977648258209228515625)
    {
        _368 = (exp(_358 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _358;
    }
    else
    {
        _368 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _369 = length(in.in_var_TEXCOORD3.xyz);
    float _379 = fast::clamp((_369 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _389 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_368 * (_369 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_379 * (2.0 - _379)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _393 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_99, _99, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _419 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_393 * (2.0 - _393)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_369 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _389).xyz, _318.xyz, float3(fast::clamp(_389, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_419.x, _419.y, _419.z, _318.w);
    return out;
}

