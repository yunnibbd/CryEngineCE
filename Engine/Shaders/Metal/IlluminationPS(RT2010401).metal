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

constant float _95 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texturecube<float> Fwd_GlobalProbe [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _107 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _133;
    if (dot(_107, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _118 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _119 = _118.xyz;
        _133 = _107 * precise::max((_119 * powr(precise::max(dot(_119, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _118.w, float3(0.0)).xyz;
    }
    else
    {
        _133 = _107;
    }
    float _149 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _162 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
    float3 _170 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _172 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _174 = fast::clamp(dot(_162, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _176 = 1.0 - precise::min(_149, 1.0);
    float _177 = _176 * _176;
    float3 _179 = fast::normalize(_172 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _183 = abs(dot(_162, _172));
    float _184 = _183 + 9.9999997473787516355514526367188e-06;
    float3 _185 = float3(_174);
    float3 _187 = float3(fast::clamp(dot(_172, _179), 0.0, 1.0));
    float3 _195 = float3(0.5 * _177) + (((_187 * 2.0) * _187) * _177);
    float _196 = _195.x;
    float3 _197 = float3(1.0) - _185;
    float _198 = _197.x;
    float3 _204 = float3(1.0) - precise::max(float3(_184), float3(0.100000001490116119384765625));
    float _205 = _204.x;
    float _215 = 1.0 - _149;
    float _217 = precise::max(_215 * _215, 0.001000000047497451305389404296875);
    float _218 = _217 * _217;
    float _220 = fast::clamp(dot(_162, _179), 0.0, 1.0);
    float _224 = (((_220 * _218) - _220) * _220) + 1.0;
    float3 _296 = (((_170 * (_185 * ((mix(1.0, _196, (((_198 * _198) * _198) * _198) * _198) * mix(1.0, _196, (((_205 * _205) * _205) * _205) * _205)) * mix(1.0, 0.662251651287078857421875, _177))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _162, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _179), 0.0, 1.0), 5.0))) * ((_218 / (_224 * _224)) * (0.5 / ((_174 * sqrt((((((-9.9999997473787516355514526367188e-06) - _183) * _218) + _184) * _184) + _218)) + (_184 * sqrt(((((-_174) * _218) + _174) * _174) + _218)))))) * _174) * _170) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_172, _162), level(6.0 - (_149 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_172, _162), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _149))))));
    float3 _297 = _296 + _133;
    float4 _298 = float4(_297.x, _297.y, _297.z, float4(0.0).w);
    _298.w = PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w;
    float _346 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _356;
    if (abs(_346) > 0.00999999977648258209228515625)
    {
        _356 = (exp(_346 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _346;
    }
    else
    {
        _356 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _357 = length(in.in_var_TEXCOORD3.xyz);
    float _367 = fast::clamp((_357 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _377 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_356 * (_357 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_367 * (2.0 - _367)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _381 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_95, _95, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _407 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_381 * (2.0 - _381)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_357 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _377).xyz, _298.xyz, float3(fast::clamp(_377, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_407.x, _407.y, _407.z, _298.w);
    return out;
}

