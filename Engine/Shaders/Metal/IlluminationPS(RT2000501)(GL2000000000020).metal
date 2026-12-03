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
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texturecube<float> Fwd_GlobalProbe [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> diffuseTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _111 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _137;
    if (dot(_111, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _122 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _123 = _122.xyz;
        _137 = _111 * precise::max((_123 * powr(precise::max(dot(_123, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _122.w, float3(0.0)).xyz;
    }
    else
    {
        _137 = _111;
    }
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float4 _159 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _160 = float3(_159.y, _159.x, _98.z);
    float2 _161 = _159.yx;
    _160.z = sqrt(fast::clamp(1.0 + dot(_161, -_161), 0.0, 1.0));
    float _176 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _193 = PER_MATERIAL.MatSpecColor.xyz * specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float3 _196 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _160);
    float3 _204 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _206 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _208 = fast::clamp(dot(_196, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _210 = 1.0 - precise::min(_176, 1.0);
    float _211 = _210 * _210;
    float3 _213 = fast::normalize(_206 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _217 = abs(dot(_196, _206));
    float _218 = _217 + 9.9999997473787516355514526367188e-06;
    float3 _219 = float3(_208);
    float3 _221 = float3(fast::clamp(dot(_206, _213), 0.0, 1.0));
    float3 _229 = float3(0.5 * _211) + (((_221 * 2.0) * _221) * _211);
    float _230 = _229.x;
    float3 _231 = float3(1.0) - _219;
    float _232 = _231.x;
    float3 _238 = float3(1.0) - precise::max(float3(_218), float3(0.100000001490116119384765625));
    float _239 = _238.x;
    float _249 = 1.0 - _176;
    float _251 = precise::max(_249 * _249, 0.001000000047497451305389404296875);
    float _252 = _251 * _251;
    float _254 = fast::clamp(dot(_196, _213), 0.0, 1.0);
    float _258 = (((_254 * _252) - _254) * _254) + 1.0;
    float3 _330 = (((_204 * (_219 * ((mix(1.0, _230, (((_232 * _232) * _232) * _232) * _232) * mix(1.0, _230, (((_239 * _239) * _239) * _239) * _239)) * mix(1.0, 0.662251651287078857421875, _211))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _196, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(_193, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_193, float3(fast::clamp(dot(_193, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _213), 0.0, 1.0), 5.0))) * ((_252 / (_258 * _258)) * (0.5 / ((_208 * sqrt((((((-9.9999997473787516355514526367188e-06) - _217) * _252) + _218) * _218) + _252)) + (_218 * sqrt(((((-_208) * _252) + _208) * _208) + _252)))))) * _208) * _204) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_206, _196), level(6.0 - (_176 * 6.0))).xyz) * mix(_193, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_206, _196), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _176))))));
    float3 _331 = _330 + _137;
    float4 _332 = float4(_331.x, _331.y, _331.z, float4(0.0).w);
    _332.w = 1.0;
    float _372 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _382;
    if (abs(_372) > 0.00999999977648258209228515625)
    {
        _382 = (exp(_372 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _372;
    }
    else
    {
        _382 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _383 = length(in.in_var_TEXCOORD3.xyz);
    float _393 = fast::clamp((_383 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _403 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_382 * (_383 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_393 * (2.0 - _393)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _407 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_99, _99, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _433 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_407 * (2.0 - _407)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_383 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _403).xyz, _332.xyz, float3(fast::clamp(_403, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_433.x, _433.y, _433.z, _332.w);
    return out;
}

