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
    char _m7_pad[48];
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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> detailTex [[texture(1)]], texturecube<float> Fwd_GlobalProbe [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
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
    float _153 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _162 = PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float4 _184 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float _188 = _153 + (_153 * _184.w);
    float3 _194 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_184.x, _184.y, float3(0.0, 0.0, 1.0).z));
    float3 _202 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _204 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _206 = fast::clamp(dot(_194, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _208 = 1.0 - precise::min(_188, 1.0);
    float _209 = _208 * _208;
    float3 _211 = fast::normalize(_204 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _215 = abs(dot(_194, _204));
    float _216 = _215 + 9.9999997473787516355514526367188e-06;
    float3 _217 = float3(_206);
    float3 _219 = float3(fast::clamp(dot(_204, _211), 0.0, 1.0));
    float3 _227 = float3(0.5 * _209) + (((_219 * 2.0) * _219) * _209);
    float _228 = _227.x;
    float3 _229 = float3(1.0) - _217;
    float _230 = _229.x;
    float3 _236 = float3(1.0) - precise::max(float3(_216), float3(0.100000001490116119384765625));
    float _237 = _236.x;
    float _247 = 1.0 - _188;
    float _249 = precise::max(_247 * _247, 0.001000000047497451305389404296875);
    float _250 = _249 * _249;
    float _252 = fast::clamp(dot(_194, _211), 0.0, 1.0);
    float _256 = (((_252 * _250) - _252) * _252) + 1.0;
    float3 _328 = (((_202 * (_217 * ((mix(1.0, _228, (((_230 * _230) * _230) * _230) * _230) * mix(1.0, _228, (((_237 * _237) * _237) * _237) * _237)) * mix(1.0, 0.662251651287078857421875, _209))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _194, level(8.0)).xyz)) * ((_162 + (_162 * _184.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _211), 0.0, 1.0), 5.0))) * ((_250 / (_256 * _256)) * (0.5 / ((_206 * sqrt((((((-9.9999997473787516355514526367188e-06) - _215) * _250) + _216) * _216) + _250)) + (_216 * sqrt(((((-_206) * _250) + _206) * _206) + _250)))))) * _206) * _202) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_204, _194), level(6.0 - (_188 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_204, _194), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _188))))));
    float3 _329 = _328 + _137;
    float4 _330 = float4(_329.x, _329.y, _329.z, float4(0.0).w);
    _330.w = 1.0;
    float _370 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _380;
    if (abs(_370) > 0.00999999977648258209228515625)
    {
        _380 = (exp(_370 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _370;
    }
    else
    {
        _380 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _381 = length(in.in_var_TEXCOORD3.xyz);
    float _391 = fast::clamp((_381 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _401 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_380 * (_381 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_391 * (2.0 - _391)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _405 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_99, _99, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _431 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_405 * (2.0 - _405)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_381 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _401).xyz, _330.xyz, float3(fast::clamp(_401, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_431.x, _431.y, _431.z, _330.w);
    return out;
}

