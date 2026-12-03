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
    float2 _0EmittanceMapGamma_1ObmDisplacement_2_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m7_pad[48];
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

constant float3 _102 = {};
constant float _103 = {};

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
    float3 _115 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _141;
    if (dot(_115, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _126 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _127 = _126.xyz;
        _141 = _115 * precise::max((_127 * powr(precise::max(dot(_127, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2_3.x - 1.0)).xyz * _126.w, float3(0.0)).xyz;
    }
    else
    {
        _141 = _115;
    }
    float4 _152 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _153 = float3(_152.y, _152.x, _102.z);
    float2 _154 = _152.yx;
    _153.z = sqrt(fast::clamp(1.0 + dot(_154, -_154), 0.0, 1.0));
    float _199 = fast::clamp(powr((in.in_var_COLOR0.w * BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x)).x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float2 _203 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float3 _211 = float3(_199);
    float _218 = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _203).x, _199);
    float3 _222 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _211);
    float4 _226 = Bump2Tex.sample(ssMaterialAnisoHigh, _203);
    float3 _227 = float3(_226.y, _226.x, _102.z);
    float2 _228 = _226.yx;
    _227.z = sqrt(fast::clamp(1.0 + dot(_228, -_228), 0.0, 1.0));
    float3 _238 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * mix(_153, _227, _211));
    float3 _246 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _248 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _250 = fast::clamp(dot(_238, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _252 = 1.0 - precise::min(_218, 1.0);
    float _253 = _252 * _252;
    float3 _255 = fast::normalize(_248 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _259 = abs(dot(_238, _248));
    float _260 = _259 + 9.9999997473787516355514526367188e-06;
    float3 _261 = float3(_250);
    float3 _263 = float3(fast::clamp(dot(_248, _255), 0.0, 1.0));
    float3 _271 = float3(0.5 * _253) + (((_263 * 2.0) * _263) * _253);
    float _272 = _271.x;
    float3 _273 = float3(1.0) - _261;
    float _274 = _273.x;
    float3 _280 = float3(1.0) - precise::max(float3(_260), float3(0.100000001490116119384765625));
    float _281 = _280.x;
    float _291 = 1.0 - _218;
    float _293 = precise::max(_291 * _291, 0.001000000047497451305389404296875);
    float _294 = _293 * _293;
    float _296 = fast::clamp(dot(_238, _255), 0.0, 1.0);
    float _300 = (((_296 * _294) - _296) * _296) + 1.0;
    float3 _372 = (((_246 * (_261 * ((mix(1.0, _272, (((_274 * _274) * _274) * _274) * _274) * mix(1.0, _272, (((_281 * _281) * _281) * _281) * _281)) * mix(1.0, 0.662251651287078857421875, _253))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _238, level(8.0)).xyz)) * (mix(PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(Diffuse2Tex.sample(ssMaterialAnisoHigh, _203).xyz), _211) * fast::clamp(1.0 - dot(_222, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_222, float3(fast::clamp(dot(_222, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _255), 0.0, 1.0), 5.0))) * ((_294 / (_300 * _300)) * (0.5 / ((_250 * sqrt((((((-9.9999997473787516355514526367188e-06) - _259) * _294) + _260) * _260) + _294)) + (_260 * sqrt(((((-_250) * _294) + _250) * _250) + _294)))))) * _250) * _246) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_248, _238), level(6.0 - (_218 * 6.0))).xyz) * mix(_222, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_248, _238), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _218))))));
    float3 _373 = _372 + _141;
    float4 _374 = float4(_373.x, _373.y, _373.z, float4(0.0).w);
    _374.w = 1.0;
    float _414 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _424;
    if (abs(_414) > 0.00999999977648258209228515625)
    {
        _424 = (exp(_414 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _414;
    }
    else
    {
        _424 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _425 = length(in.in_var_TEXCOORD3.xyz);
    float _435 = fast::clamp((_425 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _445 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_424 * (_425 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_435 * (2.0 - _435)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _449 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_103, _103, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _475 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_449 * (2.0 - _449)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_425 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _445).xyz, _374.xyz, float3(fast::clamp(_445, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_475.x, _475.y, _475.z, _374.w);
    return out;
}

