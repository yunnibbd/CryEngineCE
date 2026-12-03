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
        _138 = _112 * precise::max((_124 * powr(precise::max(dot(_124, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _123.w, float3(0.0)).xyz;
    }
    else
    {
        _138 = _112;
    }
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float4 _160 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _161 = float3(_160.y, _160.x, _98.z);
    float2 _162 = _160.yx;
    _161.z = sqrt(fast::clamp(1.0 + dot(_162, -_162), 0.0, 1.0));
    float _177 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _193 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _161);
    float3 _201 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _203 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _205 = fast::clamp(dot(_193, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _207 = 1.0 - precise::min(_177, 1.0);
    float _208 = _207 * _207;
    float3 _210 = fast::normalize(_203 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _214 = abs(dot(_193, _203));
    float _215 = _214 + 9.9999997473787516355514526367188e-06;
    float3 _216 = float3(_205);
    float3 _218 = float3(fast::clamp(dot(_203, _210), 0.0, 1.0));
    float3 _226 = float3(0.5 * _208) + (((_218 * 2.0) * _218) * _208);
    float _227 = _226.x;
    float3 _228 = float3(1.0) - _216;
    float _229 = _228.x;
    float3 _235 = float3(1.0) - precise::max(float3(_215), float3(0.100000001490116119384765625));
    float _236 = _235.x;
    float _246 = 1.0 - _177;
    float _248 = precise::max(_246 * _246, 0.001000000047497451305389404296875);
    float _249 = _248 * _248;
    float _251 = fast::clamp(dot(_193, _210), 0.0, 1.0);
    float _255 = (((_251 * _249) - _251) * _251) + 1.0;
    float3 _327 = (((_201 * (_216 * ((mix(1.0, _227, (((_229 * _229) * _229) * _229) * _229) * mix(1.0, _227, (((_236 * _236) * _236) * _236) * _236)) * mix(1.0, 0.662251651287078857421875, _208))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _193, level(8.0)).xyz)) * (((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _210), 0.0, 1.0), 5.0))) * ((_249 / (_255 * _255)) * (0.5 / ((_205 * sqrt((((((-9.9999997473787516355514526367188e-06) - _214) * _249) + _215) * _215) + _249)) + (_215 * sqrt(((((-_205) * _249) + _205) * _205) + _249)))))) * _205) * _201) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_203, _193), level(6.0 - (_177 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_203, _193), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _177))))));
    float3 _328 = _327 + _138;
    float4 _329 = float4(_328.x, _328.y, _328.z, float4(0.0).w);
    _329.w = 1.0;
    float _369 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _379;
    if (abs(_369) > 0.00999999977648258209228515625)
    {
        _379 = (exp(_369 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _369;
    }
    else
    {
        _379 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _380 = length(in.in_var_TEXCOORD3.xyz);
    float _390 = fast::clamp((_380 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _400 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_379 * (_380 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_390 * (2.0 - _390)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _404 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_99, _99, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _430 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_404 * (2.0 - _404)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_380 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _400).xyz, _329.xyz, float3(fast::clamp(_400, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_430.x, _430.y, _430.z, _329.w);
    return out;
}

