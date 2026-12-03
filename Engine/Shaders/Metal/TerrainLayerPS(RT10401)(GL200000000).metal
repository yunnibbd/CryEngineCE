#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float _0DetailTextureStrength_1_2_3;
    char _m4_pad[16];
    float4 _0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade;
    float3 _0_1_2NormalMapBumpiness_3;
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

constant float _101 = {};

struct TerrainLayerPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TerrainLayerPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment TerrainLayerPS_out TerrainLayerPS(TerrainLayerPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texturecube<float> Fwd_GlobalProbe [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> terrainBaseTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialTrilinearClamp [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    TerrainLayerPS_out out = {};
    float3 _138 = sqrt((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _150 = fast::clamp(_138 + ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy).xyz - float3(diffuseTex.sample(ssMaterialAnisoHigh, float4(in.in_var_TEXCOORD3.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z)).xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1_2_3), float3(PER_MATERIAL._0DetailTextureStrength_1_2_3), _138)), float3(0.0), float3(1.0));
    float _164 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x;
    float3 _168 = fast::normalize(in.in_var_TEXCOORD1.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _176 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _178 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _180 = fast::clamp(dot(_168, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _182 = 1.0 - precise::min(_164, 1.0);
    float _183 = _182 * _182;
    float3 _185 = fast::normalize(_178 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _189 = abs(dot(_168, _178));
    float _190 = _189 + 9.9999997473787516355514526367188e-06;
    float3 _191 = float3(_180);
    float3 _193 = float3(fast::clamp(dot(_178, _185), 0.0, 1.0));
    float3 _201 = float3(0.5 * _183) + (((_193 * 2.0) * _193) * _183);
    float _202 = _201.x;
    float3 _203 = float3(1.0) - _191;
    float _204 = _203.x;
    float3 _210 = float3(1.0) - precise::max(float3(_190), float3(0.100000001490116119384765625));
    float _211 = _210.x;
    float _221 = 1.0 - _164;
    float _223 = precise::max(_221 * _221, 0.001000000047497451305389404296875);
    float _224 = _223 * _223;
    float _226 = fast::clamp(dot(_168, _185), 0.0, 1.0);
    float _230 = (((_226 * _224) - _226) * _226) + 1.0;
    float3 _302 = (((_176 * (_191 * ((mix(1.0, _202, (((_204 * _204) * _204) * _204) * _204) * mix(1.0, _202, (((_211 * _211) * _211) * _211) * _211)) * mix(1.0, 0.662251651287078857421875, _183))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _168, level(8.0)).xyz)) * (((_150 * _150) * PER_MATERIAL.MatDifColor.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _185), 0.0, 1.0), 5.0))) * ((_224 / (_230 * _230)) * (0.5 / ((_180 * sqrt((((((-9.9999997473787516355514526367188e-06) - _189) * _224) + _190) * _190) + _224)) + (_190 * sqrt(((((-_180) * _224) + _180) * _180) + _224)))))) * _180) * _176) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_178, _168), level(6.0 - (_164 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_178, _168), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _164))))));
    float4 _303 = float4(_302.x, _302.y, _302.z, float4(0.0).w);
    _303.w = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0)).x;
    float _348 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD2.z;
    float _358;
    if (abs(_348) > 0.00999999977648258209228515625)
    {
        _358 = (exp(_348 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _348;
    }
    else
    {
        _358 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _359 = length(in.in_var_TEXCOORD2.xyz);
    float _369 = fast::clamp((_359 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _379 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_358 * (_359 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_369 * (2.0 - _369)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _383 = fast::clamp(((in.in_var_TEXCOORD2.xyz + float3(_101, _101, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _409 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_383 * (2.0 - _383)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_359 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD2.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _379).xyz, _303.xyz, float3(fast::clamp(_379, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_409.x, _409.y, _409.z, _303.w);
    return out;
}

