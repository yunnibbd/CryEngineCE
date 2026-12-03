#pragma clang diagnostic ignored "-Wmissing-prototypes"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

// Implementation of the GLSL findLSB() function
template<typename T>
inline T spvFindLSB(T x)
{
    return select(ctz(x), T(-1), x == T(0));
}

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

struct type_StructuredBuffer_uint
{
    uint _m0[1];
};

struct STiledLightShadeInfo
{
    uint lightType;
    uint resIndex;
    uint shadowMaskIndex;
    uint stencilID;
    float4 posRad;
    float2 attenuationParams;
    float2 shadowParams;
    float4 color;
    float4x4 projectorMatrix;
    float4x4 shadowMatrix;
};

struct type_StructuredBuffer_STiledLightShadeInfo
{
    STiledLightShadeInfo _m0[1];
};

constant float3 _174 = {};
constant float3 _175 = {};
constant float _176 = {};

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
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_COLOR0 [[user(locn5)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> LTCTex_2 [[texture(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> detailTex [[texture(5)]], texture2d<float> Bump2Tex [[texture(6)]], texture2d<float> smoothnessTex [[texture(7)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(8)]], texture2d<float> BlendTex [[texture(9)]], texture2d<float> LTCTex_1 [[texture(10)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(11)]], texture2d_array<float> Fwd_SpotTexArray [[texture(12)]], texture2d<float> smoothness2Tex [[texture(13)]], texture2d<float> Fwd_RandomRotations [[texture(14)]], texture2d<float> diffuseTex [[texture(15)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(16)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1975;
    do
    {
        float3 _191 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _193 = dot(_191, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _217;
        if (_193)
        {
            float4 _202 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _203 = _202.xyz;
            _217 = _191 * precise::max((_203 * powr(precise::max(dot(_203, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _202.w, float3(0.0)).xyz;
        }
        else
        {
            _217 = _191;
        }
        if (_193 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1975 = float4(_217.x, _217.y, _217.z, float4(0.0).w);
            break;
        }
        float4 _236 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _237 = float3(_236.y, _236.x, _174.z);
        float2 _238 = _236.yx;
        _237.z = sqrt(fast::clamp(1.0 + dot(_238, -_238), 0.0, 1.0));
        float4 _251 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float4 _259 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _276 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
        float _282 = fast::clamp(powr((in.in_var_COLOR0.w * _276.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
        float2 _286 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float4 _289 = Diffuse2Tex.sample(ssMaterialAnisoHigh, _286);
        float3 _294 = float3(_282);
        float3 _295 = mix(PER_MATERIAL.MatDifColor.xyz * _259.xyz, float3(_289.xyz), _294);
        float4 _299 = smoothness2Tex.sample(ssMaterialTrilinear, _286);
        float _301 = mix(PER_MATERIAL.MatSpecColor.w * _251.x, _299.x, _282);
        float3 _305 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _294);
        float4 _309 = Bump2Tex.sample(ssMaterialAnisoHigh, _286);
        float3 _310 = float3(_309.y, _309.x, _174.z);
        float2 _311 = _309.yx;
        _310.z = sqrt(fast::clamp(1.0 + dot(_311, -_311), 0.0, 1.0));
        float3 _318 = mix(_237, _310, _294);
        float4 _333 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _338 = ((_333.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _341 = _318.xy + _338.xy;
        float _345 = _301 + (_301 * _338.w);
        float3 _351 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_341.x, _341.y, _318.z));
        float2 _356 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _361 = _356 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _364 = int(_361.x);
        int _365 = int(_361.y);
        int3 _367 = int4(_364, _365, 0, 0).xyz;
        float3 _378 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_367.xy), uint(_367.z), 0).x);
        float3 _380 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _382 = fast::clamp(dot(_351, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _384 = 1.0 - precise::min(_345, 1.0);
        float _385 = _384 * _384;
        float3 _387 = fast::normalize(_380 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _391 = abs(dot(_351, _380));
        float _392 = _391 + 9.9999997473787516355514526367188e-06;
        float3 _393 = float3(_382);
        float3 _395 = float3(fast::clamp(dot(_380, _387), 0.0, 1.0));
        float _398 = mix(1.0, 0.662251651287078857421875, _385);
        float3 _399 = float3(0.5 * _385);
        float3 _403 = _399 + (((_395 * 2.0) * _395) * _385);
        float _404 = _403.x;
        float3 _405 = float3(1.0) - _393;
        float _406 = _405.x;
        float3 _412 = float3(1.0) - precise::max(float3(_392), float3(0.100000001490116119384765625));
        float _413 = _412.x;
        float _417 = (((_413 * _413) * _413) * _413) * _413;
        float _423 = 1.0 - _345;
        float _424 = _423 * _423;
        float _425 = precise::max(_424, 0.001000000047497451305389404296875);
        float _426 = _425 * _425;
        float _428 = fast::clamp(dot(_351, _387), 0.0, 1.0);
        float _432 = (((_428 * _426) - _428) * _428) + 1.0;
        float _440 = sqrt((((((-9.9999997473787516355514526367188e-06) - _391) * _426) + _392) * _392) + _426);
        float3 _455 = float3(fast::clamp(dot(_305, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _469 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _471 = _469.x;
        uint _482 = ((uint(_356.y * float(_469.y)) * _471) + uint(_356.x * float(_471))) * 8u;
        float3 _483 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _484 = -_483;
        float _486 = 6.0 - (_345 * 6.0);
        float _488 = fast::clamp(dot(_484, _351), 0.0, 1.0);
        float4 _492 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_488, _345), level(0.0));
        float3 _495 = mix(_492.xxx, _492.yyy, _305);
        float4 _498 = Fwd_RandomRotations.read(uint2(uint2(_361)), 0u);
        float _499 = _498.w;
        float _501 = fast::clamp(1.0 - _499, 0.0, 1.0);
        float _504 = fast::clamp(1.0 - (_499 * 1.5), 0.0, 1.0);
        float _505 = _501 * _501;
        float _507 = precise::max(_504 * _504, 0.300000011920928955078125);
        float _512 = fast::clamp((powr(_488 + _507, _345) - 1.0) + _507, 0.0, 1.0);
        float3 _516;
        float3 _519;
        _516 = ((mix(_305, _455, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _387), 0.0, 1.0), 5.0))) * ((_426 / (_432 * _432)) * (0.5 / ((_382 * _440) + (_392 * sqrt(((((-_382) * _426) + _382) * _382) + _426)))))) * _382) * _378;
        _519 = _378 * (_393 * ((mix(1.0, _404, (((_406 * _406) * _406) * _406) * _406) * mix(1.0, _404, _417)) * _398)).x;
        float3 _517;
        float3 _520;
        float _522;
        int _524;
        uint _526;
        uint _528;
        int _531;
        float _521 = 0.0;
        int _523 = -1;
        uint _525 = Fwd_TileLightMask._m0[_482];
        uint _527 = 0u;
        for (;;)
        {
            _531 = _523;
            _526 = _525;
            _528 = _527;
            int _532;
            uint _534;
            uint _535;
            for (;;)
            {
                if (_528 < 8u)
                {
                    _532 = int(spvFindLSB(_526 & uint((_531 < 31) ? (~((1 << ((_531 + 1) & 31)) - 1)) : 0)));
                    if (_532 >= 0)
                    {
                        _524 = _532;
                        break;
                    }
                    _535 = _528 + 1u;
                    _534 = Fwd_TileLightMask._m0[_535 + _482];
                    _531 = _532;
                    _526 = _534;
                    _528 = _535;
                    continue;
                }
                else
                {
                    _524 = _531;
                    break;
                }
            }
            uint _556 = uint(_524) + (_528 * 32u);
            int _559 = int(Fwd_TiledLightsShadeInfo._m0[_556].lightType);
            if ((_524 < 0) || (_559 > 4))
            {
                break;
            }
            if (((_559 == 1) && (_521 < 1.0)) && true)
            {
                float3 _582 = Fwd_TiledLightsShadeInfo._m0[_556].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _586 = dot(Fwd_TiledLightsShadeInfo._m0[_556].projectorMatrix[0u].xyz, _582);
                float _590 = dot(Fwd_TiledLightsShadeInfo._m0[_556].projectorMatrix[1u].xyz, _582);
                float _594 = dot(Fwd_TiledLightsShadeInfo._m0[_556].projectorMatrix[2u].xyz, _582);
                float3 _595 = float3(_586, _590, _594);
                float3 _706;
                float3 _707;
                float _708;
                if (((abs(_586) < 1.0) && (abs(_590) < 1.0)) && (abs(_594) < 1.0))
                {
                    float3 _606 = _595 * _595;
                    float3 _607 = _606.yzx;
                    float3 _608 = _606.zxy;
                    float3 _621 = (_595 * sqrt((float3(1.0) - ((_607 + _608) * 0.5)) + ((_607 * _608) * 0.3333333432674407958984375))) * 1.0;
                    float _627 = fast::clamp(fast::clamp(1.0 + dot(_621, -_621), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_556].attenuationParams)[1], 0.0, 1.0);
                    float _643 = (1.0 - _521) * (((_627 * _627) * (3.0 - (2.0 * _627))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_556].attenuationParams)[0]);
                    float _645 = float(Fwd_TiledLightsShadeInfo._m0[_556].resIndex & 65535u);
                    float4 _649 = float4(_351, _645);
                    float3 _659 = Fwd_TiledLightsShadeInfo._m0[_556].color.xyz * _643;
                    float3 _670 = fast::normalize(reflect(_483, _351));
                    float3 _676 = select((_582 + Fwd_TiledLightsShadeInfo._m0[_556].shadowMatrix[0u].xyz) / _670, (_582 + Fwd_TiledLightsShadeInfo._m0[_556].shadowMatrix[1u].xyz) / _670, _670 > float3(0.0));
                    float4 _689 = float4((-_582) + (_670 * precise::min(precise::min(_676.x, _676.y), _676.z)), _645);
                    float4 _693 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _689.xyz, uint(rint(_689.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_556].resIndex >> 24u) & 255u), _486)));
                    _706 = _516 + ((((float3(_693.xyz) * _495).xyz * _659) * _512) * Fwd_TiledLightsShadeInfo._m0[_556].color.w);
                    _707 = _519 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _649.xyz, uint(rint(_649.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_556].resIndex >> 16u) & 255u))).xyz).xyz * _659) * _505);
                    _708 = _521 + _643;
                }
                else
                {
                    _706 = _516;
                    _707 = _519;
                    _708 = _521;
                }
                _517 = _706;
                _520 = _707;
                _522 = _708;
            }
            else
            {
                _517 = _516;
                _520 = _519;
                _522 = _521;
            }
            _516 = _517;
            _519 = _520;
            _521 = _522;
            _523 = _524;
            _525 = _526;
            _527 = _528;
            continue;
        }
        float3 _712;
        float3 _714;
        _712 = _516;
        _714 = _519;
        uint _710;
        float3 _713;
        float3 _715;
        uint _717;
        int _719;
        uint _709 = _526;
        uint _716 = _528;
        int _718 = _524;
        for (;;)
        {
            if (_718 < 0)
            {
                break;
            }
            uint _779 = uint(_718) + (_716 * 32u);
            int _782 = int(Fwd_TiledLightsShadeInfo._m0[_779].lightType);
            float3 _793 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _794 = Fwd_TiledLightsShadeInfo._m0[_779].posRad.xyz - _793;
            float _797 = length(_794);
            if ((true && (_782 > 4)) && (_797 < Fwd_TiledLightsShadeInfo._m0[_779].posRad.w))
            {
                float3 _803 = fast::normalize(_794);
                float _812 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_779].posRad.w - _797) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_779].posRad.w), 0.0, 1.0);
                float _816 = 1.0 + (precise::max(_797 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_779].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_779].attenuationParams)[0]);
                float _819 = (_812 * _812) / (_816 * _816);
                float3 _820 = Fwd_TiledLightsShadeInfo._m0[_779].color.xyz * _819;
                float3 _917;
                bool _918;
                bool _919;
                if (_782 == 6)
                {
                    float3 _914;
                    bool _915;
                    bool _916;
                    if (_819 > 0.0)
                    {
                        float4 _878 = float4(_793, 1.0) * Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix;
                        float _879 = _878.w;
                        float2 _882 = _878.xy / float2(_879);
                        float _884 = _882.x;
                        float _885 = _882.y;
                        bool _891 = ((_879 < 0.0) || (precise::min(_884, _885) < 0.0)) || (precise::max(_884, _885) > 1.0);
                        float3 _908;
                        if (_891)
                        {
                            _908 = _820;
                        }
                        else
                        {
                            float3 _902 = float3(_884, _885, float(Fwd_TiledLightsShadeInfo._m0[_779].resIndex & 65535u));
                            _908 = _820 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _902.xy, uint(rint(_902.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_779].resIndex >> 16u) & 255u))).xxx;
                        }
                        _914 = _908;
                        _915 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_779].shadowParams)[0] > 0.0) ? true : false;
                        _916 = _891 ? true : false;
                    }
                    else
                    {
                        _914 = _820;
                        _915 = false;
                        _916 = false;
                    }
                    _917 = _914;
                    _918 = _915;
                    _919 = _916;
                }
                else
                {
                    bool _825 = _782 == 7;
                    bool _867;
                    if (_825)
                    {
                        float3 _828 = abs(_794);
                        float _829 = _828.x;
                        float _830 = _828.y;
                        float _832 = _828.z;
                        _867 = Fwd_TiledLightsShadeInfo._m0[_779].resIndex != uint((((int(_829 > _830) * int(_829 > _832)) * int(_794.x == _829)) + ((int(_829 <= _830) * int(_830 > _832)) * (2 + int(_794.y == _830)))) + ((int(_829 <= _832) * int(_830 <= _832)) * (4 + int(_794.z == _832))));
                    }
                    else
                    {
                        _867 = false;
                    }
                    _917 = _820;
                    _918 = _825 ? true : false;
                    _919 = _867;
                }
                float3 _1893;
                float3 _1894;
                if (!_919)
                {
                    float _934;
                    if (_918)
                    {
                        uint3 _929 = uint3(int3(_364, _365, int(Fwd_TiledLightsShadeInfo._m0[_779].shadowMaskIndex)));
                        _934 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_929.xy), uint(_929.z), 0u)).x;
                    }
                    else
                    {
                        _934 = 1.0;
                    }
                    float3 _935 = _917 * _934;
                    float _942 = fast::clamp(dot(_351, _803), 0.0, 1.0);
                    float3 _1886;
                    float3 _1887;
                    if (_782 == 8)
                    {
                        float _998 = float(Fwd_TiledLightsShadeInfo._m0[_779].resIndex & 65535u);
                        float3 _1884;
                        float3 _1885;
                        do
                        {
                            float3 _1005 = float3(Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[0].z);
                            float3 _1009 = float3(Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[1].z);
                            float3 _1013 = float3(Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[2].z);
                            float3 _1017 = float3(Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[3].z);
                            uint _1019 = uint(Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[0].w);
                            bool _1021 = Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[1].w != 0.0;
                            bool _1023 = Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[2].w != 0.0;
                            float3 _1033 = _1005 - in.in_var_TEXCOORD3.xyz;
                            bool _1035 = dot(_1033, cross(_1009 - _1005, _1017 - _1005)) < 0.0;
                            bool _1036 = !_1021;
                            if (_1035 && _1036)
                            {
                                _1884 = float3(0.0);
                                _1885 = float3(0.0);
                                break;
                            }
                            float _1042 = fast::clamp(dot(_351, _484), 0.0, 1.0);
                            float2 _1047 = (float2(precise::max(_424, 0.0199999995529651641845703125), sqrt(1.0 - _1042)) * 0.984375) + float2(0.0078125);
                            float4 _1051 = LTCTex_1.sample(SampStateTrilinearClamp, _1047, level(0.0));
                            float4 _1055 = LTCTex_2.sample(SampStateTrilinearClamp, _1047, level(0.0));
                            float3x3 _1062 = float3x3(float3(_1051.x, 0.0, _1051.z), float3(0.0, 1.0, 0.0), float3(_1051.y, 0.0, _1051.w));
                            float3 _1065 = fast::normalize(_484 - (_351 * _1042));
                            float3 _1066 = cross(_351, _1065);
                            float3 _1874;
                            float3 _1875;
                            if (_1019 == 1u)
                            {
                                float3x3 _1564 = float3x3(_1065, _1066, _351);
                                float3x3 _1565 = _1564 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1566 = _1033 * _1565;
                                float3 _1567 = _1009 - in.in_var_TEXCOORD3.xyz;
                                float3 _1568 = _1567 * _1565;
                                float3 _1569 = _1013 - in.in_var_TEXCOORD3.xyz;
                                float3 _1571 = _1017 - in.in_var_TEXCOORD3.xyz;
                                float3 _1572 = _1571 * _1565;
                                float3 _1615;
                                if (_1023)
                                {
                                    float3 _1575 = _1568 - _1566;
                                    float3 _1576 = _1572 - _1566;
                                    float3 _1577 = cross(_1575, _1576);
                                    float _1578 = dot(_1577, _1577);
                                    float _1579 = dot(_1577, _1566);
                                    float3 _1583 = ((_1577 * _1579) / float3(_1578)) - _1566;
                                    float _1584 = dot(_1575, _1576);
                                    float _1586 = 1.0 / dot(_1575, _1575);
                                    float3 _1589 = _1576 - ((_1575 * _1584) * _1586);
                                    float _1592 = dot(_1589, _1583) / dot(_1589, _1589);
                                    float3 _1607 = float3(float2(0.125) + (float2((dot(_1575, _1583) * _1586) - ((_1584 * _1586) * _1592), _1592) * 0.75), _998);
                                    _1615 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1607.xy, uint(rint(_1607.z)), level(log(2048.0 * (abs(_1579) / powr(_1578, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1615 = float3(1.0);
                                }
                                float3 _1616 = fast::normalize(_1566);
                                float3 _1617 = fast::normalize(_1568);
                                float3 _1618 = fast::normalize(_1569 * _1565);
                                float3 _1619 = fast::normalize(_1572);
                                float _1620 = dot(_1616, _1617);
                                float _1621 = abs(_1620);
                                float _1629 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1621)) * _1621)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1621) * _1621));
                                float _1640 = dot(_1617, _1618);
                                float _1641 = abs(_1640);
                                float _1649 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1641)) * _1641)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1641) * _1641));
                                float _1661 = dot(_1618, _1619);
                                float _1662 = abs(_1661);
                                float _1670 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1662)) * _1662)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1662) * _1662));
                                float _1682 = dot(_1619, _1616);
                                float _1683 = abs(_1682);
                                float _1691 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1683)) * _1683)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1683) * _1683));
                                float3 _1702 = (((cross(_1616, _1617) * ((_1620 > 0.0) ? _1629 : ((0.5 * rsqrt(precise::max(1.0 - (_1620 * _1620), 1.0000000116860974230803549289703e-07))) - _1629))) + (cross(_1617, _1618) * ((_1640 > 0.0) ? _1649 : ((0.5 * rsqrt(precise::max(1.0 - (_1640 * _1640), 1.0000000116860974230803549289703e-07))) - _1649)))) + (cross(_1618, _1619) * ((_1661 > 0.0) ? _1670 : ((0.5 * rsqrt(precise::max(1.0 - (_1661 * _1661), 1.0000000116860974230803549289703e-07))) - _1670)))) + (cross(_1619, _1616) * ((_1682 > 0.0) ? _1691 : ((0.5 * rsqrt(precise::max(1.0 - (_1682 * _1682), 1.0000000116860974230803549289703e-07))) - _1691)));
                                float _1703 = length(_1702);
                                float _1704 = _1702.z;
                                float3x3 _1721 = _1564 * _1062;
                                float3 _1722 = _1033 * _1721;
                                float3 _1723 = _1567 * _1721;
                                float3 _1725 = _1571 * _1721;
                                float3 _1768;
                                if (_1023)
                                {
                                    float3 _1728 = _1723 - _1722;
                                    float3 _1729 = _1725 - _1722;
                                    float3 _1730 = cross(_1728, _1729);
                                    float _1731 = dot(_1730, _1730);
                                    float _1732 = dot(_1730, _1722);
                                    float3 _1736 = ((_1730 * _1732) / float3(_1731)) - _1722;
                                    float _1737 = dot(_1728, _1729);
                                    float _1739 = 1.0 / dot(_1728, _1728);
                                    float3 _1742 = _1729 - ((_1728 * _1737) * _1739);
                                    float _1745 = dot(_1742, _1736) / dot(_1742, _1742);
                                    float3 _1760 = float3(float2(0.125) + (float2((dot(_1728, _1736) * _1739) - ((_1737 * _1739) * _1745), _1745) * 0.75), _998);
                                    _1768 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1760.xy, uint(rint(_1760.z)), level(log(2048.0 * (abs(_1732) / powr(_1731, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1768 = float3(1.0);
                                }
                                float3 _1769 = fast::normalize(_1722);
                                float3 _1770 = fast::normalize(_1723);
                                float3 _1771 = fast::normalize(_1569 * _1721);
                                float3 _1772 = fast::normalize(_1725);
                                float _1773 = dot(_1769, _1770);
                                float _1774 = abs(_1773);
                                float _1782 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1774)) * _1774)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1774) * _1774));
                                float _1793 = dot(_1770, _1771);
                                float _1794 = abs(_1793);
                                float _1802 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1794)) * _1794)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1794) * _1794));
                                float _1814 = dot(_1771, _1772);
                                float _1815 = abs(_1814);
                                float _1823 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1815)) * _1815)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1815) * _1815));
                                float _1835 = dot(_1772, _1769);
                                float _1836 = abs(_1835);
                                float _1844 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1836)) * _1836)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1836) * _1836));
                                float3 _1855 = (((cross(_1769, _1770) * ((_1773 > 0.0) ? _1782 : ((0.5 * rsqrt(precise::max(1.0 - (_1773 * _1773), 1.0000000116860974230803549289703e-07))) - _1782))) + (cross(_1770, _1771) * ((_1793 > 0.0) ? _1802 : ((0.5 * rsqrt(precise::max(1.0 - (_1793 * _1793), 1.0000000116860974230803549289703e-07))) - _1802)))) + (cross(_1771, _1772) * ((_1814 > 0.0) ? _1823 : ((0.5 * rsqrt(precise::max(1.0 - (_1814 * _1814), 1.0000000116860974230803549289703e-07))) - _1823)))) + (cross(_1772, _1769) * ((_1835 > 0.0) ? _1844 : ((0.5 * rsqrt(precise::max(1.0 - (_1835 * _1835), 1.0000000116860974230803549289703e-07))) - _1844)));
                                float _1856 = length(_1855);
                                float _1857 = _1855.z;
                                _1874 = float3(_1703 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1035 ? (-_1704) : _1704) / _1703) * 0.5) + 0.5, _1703) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1615;
                                _1875 = float3(_1856 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1035 ? (-_1857) : _1857) / _1856) * 0.5) + 0.5, _1856) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1768;
                            }
                            else
                            {
                                float3 _1562;
                                float3 _1563;
                                if (_1019 == 2u)
                                {
                                    float3 _1085;
                                    float3 _1087;
                                    float3 _1089;
                                    float3 _1324;
                                    do
                                    {
                                        float3x3 _1078 = float3x3(_1065, _1066, _351);
                                        float3 _1079 = _1033 * _1078;
                                        float3 _1081 = (_1009 - in.in_var_TEXCOORD3.xyz) * _1078;
                                        float3 _1083 = (_1013 - in.in_var_TEXCOORD3.xyz) * _1078;
                                        _1085 = (_1079 + _1083) * 0.5;
                                        _1087 = (_1081 - _1083) * 0.5;
                                        _1089 = (_1081 - _1079) * 0.5;
                                        float3 _1090 = _1085 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1091 = _1087 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1092 = _1089 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1094 = dot(cross(_1091, _1092), _1090);
                                        bool _1095 = _1094 < 9.9999999747524270787835121154785e-07;
                                        if (_1036 && _1095)
                                        {
                                            _1324 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_1021 && _1095) && (_1094 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1324 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1105 = dot(_1091, _1091);
                                        float _1106 = dot(_1092, _1092);
                                        float _1107 = dot(_1091, _1092);
                                        float _1109 = _1105 * _1106;
                                        float _1162;
                                        float _1163;
                                        float3 _1164;
                                        float3 _1165;
                                        if ((abs(_1107) / sqrt(_1109)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1122 = _1105 + _1106;
                                            float _1127 = 2.0 * sqrt(((-_1107) * _1107) + _1109);
                                            float _1130 = 0.5 * sqrt(_1122 - _1127);
                                            float _1133 = 0.5 * sqrt(_1122 + _1127);
                                            float _1134 = _1130 + _1133;
                                            float _1135 = _1130 - _1133;
                                            float _1136 = _1134 * _1134;
                                            float _1137 = _1135 * _1135;
                                            float3 _1156;
                                            float3 _1157;
                                            if (_1105 > _1106)
                                            {
                                                float3 _1149 = _1091 * _1107;
                                                _1156 = _1149 + (_1092 * (_1137 - _1105));
                                                _1157 = _1149 + (_1092 * (_1136 - _1105));
                                            }
                                            else
                                            {
                                                float3 _1142 = _1092 * _1107;
                                                _1156 = _1142 + (_1091 * (_1137 - _1106));
                                                _1157 = _1142 + (_1091 * (_1136 - _1106));
                                            }
                                            _1162 = 1.0 / _1137;
                                            _1163 = 1.0 / _1136;
                                            _1164 = fast::normalize(_1156);
                                            _1165 = fast::normalize(_1157);
                                        }
                                        else
                                        {
                                            float _1116 = 1.0 / _1105;
                                            float _1117 = 1.0 / _1106;
                                            _1162 = _1117;
                                            _1163 = _1116;
                                            _1164 = _1092 * sqrt(_1117);
                                            _1165 = _1091 * sqrt(_1116);
                                        }
                                        float3 _1166 = cross(_1165, _1164);
                                        float3 _1172;
                                        if (dot(_1090, _1166) < 0.0)
                                        {
                                            _1172 = _1166 * (-1.0);
                                        }
                                        else
                                        {
                                            _1172 = _1166;
                                        }
                                        float _1173 = dot(_1172, _1090);
                                        float _1175 = dot(_1165, _1090) / _1173;
                                        float _1177 = dot(_1164, _1090) / _1173;
                                        float _1178 = _1173 * _1173;
                                        float _1179 = _1163 * _1178;
                                        float _1180 = _1162 * _1178;
                                        float _1181 = _1179 * _1180;
                                        float _1183 = 1.0 + (_1175 * _1175);
                                        float _1184 = _1177 * _1177;
                                        float4 _1194 = float4(_1181, ((_1181 * (_1183 + _1184)) - _1179) - _1180, (1.0 - (_1179 * _1183)) - (_1180 * (1.0 + _1184)), 1.0);
                                        float2 _1196 = _1194.yz * float2(0.3333333432674407958984375);
                                        float _1198 = _1196.y;
                                        float _1199 = _1196.x;
                                        float _1200 = -_1198;
                                        float _1202 = (_1200 * _1198) + _1199;
                                        float _1203 = -_1199;
                                        float _1205 = (_1203 * _1198) + _1181;
                                        float _1208 = dot(float2(_1198, _1203), float4(_1194.x, _1196.x, _1196.y, _1194.w).xy);
                                        float _1218 = sqrt(dot(float2(4.0 * _1202, -_1205), float3(_1202, _1205, _1208).zy));
                                        float _1221 = precise::atan2(_1218, -((((-2.0) * _1198) * _1202) + _1205)) * 0.3333333432674407958984375;
                                        float _1224 = 2.0 * sqrt(-_1202);
                                        float _1226 = _1224 * cos(_1221);
                                        float _1229 = _1224 * cos(_1221 + 2.0943334102630615234375);
                                        float _1234 = (((_1226 + _1229) > (2.0 * _1198)) ? _1226 : _1229) - _1198;
                                        float _1235 = -_1181;
                                        float _1237 = 2.0 * _1199;
                                        float _1243 = precise::atan2(_1181 * _1218, -((_1235 * _1205) + (_1237 * _1208))) * 0.3333333432674407958984375;
                                        float _1246 = 2.0 * sqrt(-_1208);
                                        float _1248 = _1246 * cos(_1243);
                                        float _1251 = _1246 * cos(_1243 + 2.0943334102630615234375);
                                        float _1255 = (((_1248 + _1251) < _1237) ? _1248 : _1251) + _1199;
                                        float _1258 = ((-_1234) * _1255) - _1235;
                                        float _1266 = _1235 / _1255;
                                        float _1267 = ((_1199 * _1258) - (_1198 * (_1234 * _1235))) / ((_1200 * _1258) + (_1199 * _1255));
                                        float3 _1268 = float3(_1266, _1267, _1234);
                                        float3 _1283;
                                        if ((_1266 < _1267) && (_1266 < _1234))
                                        {
                                            _1283 = _1268.yxz;
                                        }
                                        else
                                        {
                                            float3 _1281;
                                            if ((_1234 < _1266) && (_1234 < _1267))
                                            {
                                                _1281 = _1268.xzy;
                                            }
                                            else
                                            {
                                                _1281 = _1268;
                                            }
                                            _1283 = _1281;
                                        }
                                        float _1298 = -_1283.y;
                                        float _1300 = sqrt(_1298 / _1283.z);
                                        float _1302 = sqrt(_1298 / _1283.x);
                                        float _1310 = (_1300 * _1302) * rsqrt((1.0 + (_1300 * _1300)) * (1.0 + (_1302 * _1302)));
                                        _1324 = float3(_1310 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1179 * _1175) / (_1179 - _1283.y), (_1180 * _1177) / (_1180 - _1283.y), 1.0) * transpose(float3x3(_1165, _1164, _1172))).z * 0.5) + 0.5, _1310) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1561;
                                    do
                                    {
                                        float3 _1327 = _1085 * _1062;
                                        float3 _1328 = _1087 * _1062;
                                        float3 _1329 = _1089 * _1062;
                                        float _1331 = dot(cross(_1328, _1329), _1327);
                                        bool _1332 = _1331 < 9.9999999747524270787835121154785e-07;
                                        if (_1036 && _1332)
                                        {
                                            _1561 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_1021 && _1332) && (_1331 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1561 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1342 = dot(_1328, _1328);
                                        float _1343 = dot(_1329, _1329);
                                        float _1344 = dot(_1328, _1329);
                                        float _1346 = _1342 * _1343;
                                        float _1399;
                                        float _1400;
                                        float3 _1401;
                                        float3 _1402;
                                        if ((abs(_1344) / sqrt(_1346)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1359 = _1342 + _1343;
                                            float _1364 = 2.0 * sqrt(((-_1344) * _1344) + _1346);
                                            float _1367 = 0.5 * sqrt(_1359 - _1364);
                                            float _1370 = 0.5 * sqrt(_1359 + _1364);
                                            float _1371 = _1367 + _1370;
                                            float _1372 = _1367 - _1370;
                                            float _1373 = _1371 * _1371;
                                            float _1374 = _1372 * _1372;
                                            float3 _1393;
                                            float3 _1394;
                                            if (_1342 > _1343)
                                            {
                                                float3 _1386 = _1328 * _1344;
                                                _1393 = _1386 + (_1329 * (_1374 - _1342));
                                                _1394 = _1386 + (_1329 * (_1373 - _1342));
                                            }
                                            else
                                            {
                                                float3 _1379 = _1329 * _1344;
                                                _1393 = _1379 + (_1328 * (_1374 - _1343));
                                                _1394 = _1379 + (_1328 * (_1373 - _1343));
                                            }
                                            _1399 = 1.0 / _1374;
                                            _1400 = 1.0 / _1373;
                                            _1401 = fast::normalize(_1393);
                                            _1402 = fast::normalize(_1394);
                                        }
                                        else
                                        {
                                            float _1353 = 1.0 / _1342;
                                            float _1354 = 1.0 / _1343;
                                            _1399 = _1354;
                                            _1400 = _1353;
                                            _1401 = _1329 * sqrt(_1354);
                                            _1402 = _1328 * sqrt(_1353);
                                        }
                                        float3 _1403 = cross(_1402, _1401);
                                        float3 _1409;
                                        if (dot(_1327, _1403) < 0.0)
                                        {
                                            _1409 = _1403 * (-1.0);
                                        }
                                        else
                                        {
                                            _1409 = _1403;
                                        }
                                        float _1410 = dot(_1409, _1327);
                                        float _1412 = dot(_1402, _1327) / _1410;
                                        float _1414 = dot(_1401, _1327) / _1410;
                                        float _1415 = _1410 * _1410;
                                        float _1416 = _1400 * _1415;
                                        float _1417 = _1399 * _1415;
                                        float _1418 = _1416 * _1417;
                                        float _1420 = 1.0 + (_1412 * _1412);
                                        float _1421 = _1414 * _1414;
                                        float4 _1431 = float4(_1418, ((_1418 * (_1420 + _1421)) - _1416) - _1417, (1.0 - (_1416 * _1420)) - (_1417 * (1.0 + _1421)), 1.0);
                                        float2 _1433 = _1431.yz * float2(0.3333333432674407958984375);
                                        float _1435 = _1433.y;
                                        float _1436 = _1433.x;
                                        float _1437 = -_1435;
                                        float _1439 = (_1437 * _1435) + _1436;
                                        float _1440 = -_1436;
                                        float _1442 = (_1440 * _1435) + _1418;
                                        float _1445 = dot(float2(_1435, _1440), float4(_1431.x, _1433.x, _1433.y, _1431.w).xy);
                                        float _1455 = sqrt(dot(float2(4.0 * _1439, -_1442), float3(_1439, _1442, _1445).zy));
                                        float _1458 = precise::atan2(_1455, -((((-2.0) * _1435) * _1439) + _1442)) * 0.3333333432674407958984375;
                                        float _1461 = 2.0 * sqrt(-_1439);
                                        float _1463 = _1461 * cos(_1458);
                                        float _1466 = _1461 * cos(_1458 + 2.0943334102630615234375);
                                        float _1471 = (((_1463 + _1466) > (2.0 * _1435)) ? _1463 : _1466) - _1435;
                                        float _1472 = -_1418;
                                        float _1474 = 2.0 * _1436;
                                        float _1480 = precise::atan2(_1418 * _1455, -((_1472 * _1442) + (_1474 * _1445))) * 0.3333333432674407958984375;
                                        float _1483 = 2.0 * sqrt(-_1445);
                                        float _1485 = _1483 * cos(_1480);
                                        float _1488 = _1483 * cos(_1480 + 2.0943334102630615234375);
                                        float _1492 = (((_1485 + _1488) < _1474) ? _1485 : _1488) + _1436;
                                        float _1495 = ((-_1471) * _1492) - _1472;
                                        float _1503 = _1472 / _1492;
                                        float _1504 = ((_1436 * _1495) - (_1435 * (_1471 * _1472))) / ((_1437 * _1495) + (_1436 * _1492));
                                        float3 _1505 = float3(_1503, _1504, _1471);
                                        float3 _1520;
                                        if ((_1503 < _1504) && (_1503 < _1471))
                                        {
                                            _1520 = _1505.yxz;
                                        }
                                        else
                                        {
                                            float3 _1518;
                                            if ((_1471 < _1503) && (_1471 < _1504))
                                            {
                                                _1518 = _1505.xzy;
                                            }
                                            else
                                            {
                                                _1518 = _1505;
                                            }
                                            _1520 = _1518;
                                        }
                                        float _1535 = -_1520.y;
                                        float _1537 = sqrt(_1535 / _1520.z);
                                        float _1539 = sqrt(_1535 / _1520.x);
                                        float _1547 = (_1537 * _1539) * rsqrt((1.0 + (_1537 * _1537)) * (1.0 + (_1539 * _1539)));
                                        _1561 = float3(_1547 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1416 * _1412) / (_1416 - _1520.y), (_1417 * _1414) / (_1417 - _1520.y), 1.0) * transpose(float3x3(_1402, _1401, _1409))).z * 0.5) + 0.5, _1547) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1562 = _1324;
                                    _1563 = _1561;
                                }
                                else
                                {
                                    _1562 = float3(0.0);
                                    _1563 = float3(0.0);
                                }
                                _1874 = _1562;
                                _1875 = _1563;
                            }
                            _1884 = _1874;
                            _1885 = _1875 * (((_305 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_779].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _351), 0.0, 1.0)) * _1055.x) + ((float3(1.0) - _305) * _1055.y));
                            break;
                        } while(false);
                        _1886 = _1884;
                        _1887 = _1885;
                    }
                    else
                    {
                        float3 _948 = fast::normalize(_380 + _803);
                        float3 _951 = float3(_942);
                        float3 _952 = float3(fast::clamp(dot(_380, _948), 0.0, 1.0));
                        float3 _956 = _399 + (((_952 * 2.0) * _952) * _385);
                        float _957 = _956.x;
                        float3 _958 = float3(1.0) - _951;
                        float _959 = _958.x;
                        float3 _970;
                        _970.x = (_951 * ((mix(1.0, _957, (((_959 * _959) * _959) * _959) * _959) * mix(1.0, _957, _417)) * _398)).x;
                        float _972 = fast::clamp(dot(_351, _948), 0.0, 1.0);
                        float _976 = (((_972 * _426) - _972) * _972) + 1.0;
                        _1886 = _970;
                        _1887 = (mix(_305, _455, float3(powr(1.0 - fast::clamp(dot(_803, _948), 0.0, 1.0), 5.0))) * ((_426 / (_976 * _976)) * (0.5 / ((_942 * _440) + (_392 * sqrt(((((-_942) * _426) + _942) * _942) + _426)))))) * _942;
                    }
                    _1893 = _712 + (_1887 * _935);
                    _1894 = _714 + (_935 * _1886.x);
                }
                else
                {
                    _1893 = _712;
                    _1894 = _714;
                }
                _713 = _1893;
                _715 = _1894;
            }
            else
            {
                _713 = _712;
                _715 = _714;
            }
            _710 = _709;
            _717 = _716;
            int _1897;
            uint _1899;
            uint _1900;
            int _1896 = _718;
            for (;;)
            {
                if (_717 < 8u)
                {
                    _1897 = int(spvFindLSB(_710 & uint((_1896 < 31) ? (~((1 << ((_1896 + 1) & 31)) - 1)) : 0)));
                    if (_1897 >= 0)
                    {
                        _719 = _1897;
                        break;
                    }
                    _1900 = _717 + 1u;
                    _1899 = Fwd_TileLightMask._m0[_1900 + _482];
                    _1896 = _1897;
                    _710 = _1899;
                    _717 = _1900;
                    continue;
                }
                else
                {
                    _719 = _1896;
                    break;
                }
            }
            _709 = _710;
            _712 = _713;
            _714 = _715;
            _716 = _717;
            _718 = _719;
            continue;
        }
        float3 _730 = ((_714 * ((_295 + (_295 * _338.z)) * fast::clamp(1.0 - dot(_305, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _712) + _217;
        float4 _731 = float4(_730.x, _730.y, _730.z, float4(0.0).w);
        _731.w = 1.0;
        float _771 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1923;
        if (abs(_771) > 0.00999999977648258209228515625)
        {
            _1923 = (exp(_771 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _771;
        }
        else
        {
            _1923 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1924 = length(in.in_var_TEXCOORD3.xyz);
        float _1934 = fast::clamp((_1924 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1944 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1923 * (_1924 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1934 * (2.0 - _1934)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1948 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_176, _176, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1973 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1948 * (2.0 - _1948)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1924 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_483, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1944).xyz, _731.xyz, float3(fast::clamp(_1944, 0.0, 1.0)));
        _1975 = float4(_1973.x, _1973.y, _1973.z, _731.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1975;
    return out;
}

