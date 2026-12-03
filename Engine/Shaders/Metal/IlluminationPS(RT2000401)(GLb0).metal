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
    char _m7_pad[32];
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

constant float3 _105 = {};
constant float _106 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> detailTex [[texture(3)]], texture2d<float> Bump2Tex [[texture(4)]], texturecube<float> Fwd_GlobalProbe [[texture(5)]], texture2d<float> smoothnessTex [[texture(6)]], texture2d<float> BlendTex [[texture(7)]], texture2d<float> smoothness2Tex [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _118 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _144;
    if (dot(_118, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _129 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _130 = _129.xyz;
        _144 = _118 * precise::max((_130 * powr(precise::max(dot(_130, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _129.w, float3(0.0)).xyz;
    }
    else
    {
        _144 = _118;
    }
    float4 _155 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _156 = float3(_155.y, _155.x, _105.z);
    float2 _157 = _155.yx;
    _156.z = sqrt(fast::clamp(1.0 + dot(_157, -_157), 0.0, 1.0));
    float _202 = fast::clamp(powr((in.in_var_COLOR0.w * BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x)).x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float2 _206 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float3 _214 = float3(_202);
    float3 _215 = mix(PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(Diffuse2Tex.sample(ssMaterialAnisoHigh, _206).xyz), _214);
    float _221 = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _206).x, _202);
    float3 _225 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _214);
    float4 _229 = Bump2Tex.sample(ssMaterialAnisoHigh, _206);
    float3 _230 = float3(_229.y, _229.x, _105.z);
    float2 _231 = _229.yx;
    _230.z = sqrt(fast::clamp(1.0 + dot(_231, -_231), 0.0, 1.0));
    float3 _238 = mix(_156, _230, _214);
    float4 _258 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _261 = _238.xy + _258.xy;
    float _265 = _221 + (_221 * _258.w);
    float3 _271 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_261.x, _261.y, _238.z));
    float3 _279 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _281 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _283 = fast::clamp(dot(_271, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _285 = 1.0 - precise::min(_265, 1.0);
    float _286 = _285 * _285;
    float3 _288 = fast::normalize(_281 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _292 = abs(dot(_271, _281));
    float _293 = _292 + 9.9999997473787516355514526367188e-06;
    float3 _294 = float3(_283);
    float3 _296 = float3(fast::clamp(dot(_281, _288), 0.0, 1.0));
    float3 _304 = float3(0.5 * _286) + (((_296 * 2.0) * _296) * _286);
    float _305 = _304.x;
    float3 _306 = float3(1.0) - _294;
    float _307 = _306.x;
    float3 _313 = float3(1.0) - precise::max(float3(_293), float3(0.100000001490116119384765625));
    float _314 = _313.x;
    float _324 = 1.0 - _265;
    float _326 = precise::max(_324 * _324, 0.001000000047497451305389404296875);
    float _327 = _326 * _326;
    float _329 = fast::clamp(dot(_271, _288), 0.0, 1.0);
    float _333 = (((_329 * _327) - _329) * _329) + 1.0;
    float4 _385 = Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_281, _271), level(6.0 - (_265 * 6.0)));
    float3 _406 = ((((_279 * (_294 * ((mix(1.0, _305, (((_307 * _307) * _307) * _307) * _307) * mix(1.0, _305, (((_314 * _314) * _314) * _314) * _314)) * mix(1.0, 0.662251651287078857421875, _286))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _271, level(8.0)).xyz)) * ((_215 + (_215 * _258.z)) * fast::clamp(1.0 - dot(_225, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_225, float3(fast::clamp(dot(_225, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _288), 0.0, 1.0), 5.0))) * ((_327 / (_333 * _333)) * (0.5 / ((_283 * sqrt((((((-9.9999997473787516355514526367188e-06) - _292) * _327) + _293) * _293) + _327)) + (_293 * sqrt(((((-_283) * _327) + _283) * _283) + _327)))))) * _283) * _279) + (float3(_385.xyz) * mix(_225, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_281, _271), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _265))))))) + _144;
    float4 _407 = float4(_406.x, _406.y, _406.z, float4(0.0).w);
    _407.w = 1.0;
    float _447 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _457;
    if (abs(_447) > 0.00999999977648258209228515625)
    {
        _457 = (exp(_447 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _447;
    }
    else
    {
        _457 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _458 = length(in.in_var_TEXCOORD3.xyz);
    float _468 = fast::clamp((_458 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _478 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_457 * (_458 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_468 * (2.0 - _468)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _482 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_106, _106, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _508 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_482 * (2.0 - _482)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_458 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(in.in_var_TEXCOORD3.xyz), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _478).xyz, _407.xyz, float3(fast::clamp(_478, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_508.x, _508.y, _508.z, _407.w);
    return out;
}

