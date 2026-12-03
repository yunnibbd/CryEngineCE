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

constant float3 _99 = {};
constant float _100 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texturecube<float> Fwd_GlobalProbe [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> diffuseTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _113 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _139;
    if (dot(_113, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _124 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _125 = _124.xyz;
        _139 = _113 * precise::max((_125 * powr(precise::max(dot(_125, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _124.w, float3(0.0)).xyz;
    }
    else
    {
        _139 = _113;
    }
    float4 _150 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _151 = float3(_150.y, _150.x, _99.z);
    float2 _152 = _150.yx;
    _151.z = sqrt(fast::clamp(1.0 + dot(_152, -_152), 0.0, 1.0));
    float _167 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _184 = PER_MATERIAL.MatSpecColor.xyz * specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float3 _189 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _151);
    float3 _197 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _199 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _201 = fast::clamp(dot(_189, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _203 = 1.0 - precise::min(_167, 1.0);
    float _204 = _203 * _203;
    float3 _206 = fast::normalize(_199 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _210 = abs(dot(_189, _199));
    float _211 = _210 + 9.9999997473787516355514526367188e-06;
    float3 _212 = float3(_201);
    float3 _214 = float3(fast::clamp(dot(_199, _206), 0.0, 1.0));
    float3 _222 = float3(0.5 * _204) + (((_214 * 2.0) * _214) * _204);
    float _223 = _222.x;
    float3 _224 = float3(1.0) - _212;
    float _225 = _224.x;
    float3 _231 = float3(1.0) - precise::max(float3(_211), float3(0.100000001490116119384765625));
    float _232 = _231.x;
    float _242 = 1.0 - _167;
    float _244 = precise::max(_242 * _242, 0.001000000047497451305389404296875);
    float _245 = _244 * _244;
    float _247 = fast::clamp(dot(_189, _206), 0.0, 1.0);
    float _251 = (((_247 * _245) - _247) * _247) + 1.0;
    float3 _323 = (((_197 * (_212 * ((mix(1.0, _223, (((_225 * _225) * _225) * _225) * _225) * mix(1.0, _223, (((_232 * _232) * _232) * _232) * _232)) * mix(1.0, 0.662251651287078857421875, _204))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _189, level(8.0)).xyz)) * (((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(_184, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_184, float3(fast::clamp(dot(_184, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _206), 0.0, 1.0), 5.0))) * ((_245 / (_251 * _251)) * (0.5 / ((_201 * sqrt((((((-9.9999997473787516355514526367188e-06) - _210) * _245) + _211) * _211) + _245)) + (_211 * sqrt(((((-_201) * _245) + _201) * _201) + _245)))))) * _201) * _197) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_199, _189), level(6.0 - (_167 * 6.0))).xyz) * mix(_184, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_199, _189), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _167))))));
    float3 _324 = _323 + _139;
    float4 _325 = float4(_324.x, _324.y, _324.z, float4(0.0).w);
    _325.w = (PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * in.in_var_COLOR0.w;
    float _376 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _386;
    if (abs(_376) > 0.00999999977648258209228515625)
    {
        _386 = (exp(_376 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _376;
    }
    else
    {
        _386 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _387 = length(in.in_var_TEXCOORD3.xyz);
    float _397 = fast::clamp((_387 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _407 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_386 * (_387 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_397 * (2.0 - _397)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _411 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_100, _100, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _437 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_411 * (2.0 - _411)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_387 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _407).xyz, _325.xyz, float3(fast::clamp(_407, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_437.x, _437.y, _437.z, _325.w);
    return out;
}

