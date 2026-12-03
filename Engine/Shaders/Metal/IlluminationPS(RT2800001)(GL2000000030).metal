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
    char _m6_pad[64];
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

constant float3 _173 = {};
constant float3 _174 = {};
constant float _175 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> LTCTex_2 [[texture(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> Bump2Tex [[texture(5)]], texture2d<float> smoothnessTex [[texture(6)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(7)]], texture2d<float> BlendTex [[texture(8)]], texture2d<float> LTCTex_1 [[texture(9)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(10)]], texture2d_array<float> Fwd_SpotTexArray [[texture(11)]], texture2d<float> smoothness2Tex [[texture(12)]], texture2d<float> Fwd_RandomRotations [[texture(13)]], texture2d<float> diffuseTex [[texture(14)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(15)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1947;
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
            _1947 = float4(_217.x, _217.y, _217.z, float4(0.0).w);
            break;
        }
        float4 _236 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _237 = float3(_236.y, _236.x, _173.z);
        float2 _238 = _236.yx;
        _237.z = sqrt(fast::clamp(1.0 + dot(_238, -_238), 0.0, 1.0));
        float4 _251 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float4 _259 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _276 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
        float _282 = fast::clamp(powr((in.in_var_COLOR0.w * _276.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
        float2 _286 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float4 _289 = Diffuse2Tex.sample(ssMaterialAnisoHigh, _286);
        float3 _294 = float3(_282);
        float4 _299 = smoothness2Tex.sample(ssMaterialTrilinear, _286);
        float _301 = mix(PER_MATERIAL.MatSpecColor.w * _251.x, _299.x, _282);
        float3 _305 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _294);
        float4 _309 = Bump2Tex.sample(ssMaterialAnisoHigh, _286);
        float3 _310 = float3(_309.y, _309.x, _173.z);
        float2 _311 = _309.yx;
        _310.z = sqrt(fast::clamp(1.0 + dot(_311, -_311), 0.0, 1.0));
        float3 _323 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * mix(_237, _310, _294));
        float2 _328 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _333 = _328 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _336 = int(_333.x);
        int _337 = int(_333.y);
        int3 _339 = int4(_336, _337, 0, 0).xyz;
        float3 _350 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_339.xy), uint(_339.z), 0).x);
        float3 _352 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _354 = fast::clamp(dot(_323, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _356 = 1.0 - precise::min(_301, 1.0);
        float _357 = _356 * _356;
        float3 _359 = fast::normalize(_352 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _363 = abs(dot(_323, _352));
        float _364 = _363 + 9.9999997473787516355514526367188e-06;
        float3 _365 = float3(_354);
        float3 _367 = float3(fast::clamp(dot(_352, _359), 0.0, 1.0));
        float _370 = mix(1.0, 0.662251651287078857421875, _357);
        float3 _371 = float3(0.5 * _357);
        float3 _375 = _371 + (((_367 * 2.0) * _367) * _357);
        float _376 = _375.x;
        float3 _377 = float3(1.0) - _365;
        float _378 = _377.x;
        float3 _384 = float3(1.0) - precise::max(float3(_364), float3(0.100000001490116119384765625));
        float _385 = _384.x;
        float _389 = (((_385 * _385) * _385) * _385) * _385;
        float _395 = 1.0 - _301;
        float _396 = _395 * _395;
        float _397 = precise::max(_396, 0.001000000047497451305389404296875);
        float _398 = _397 * _397;
        float _400 = fast::clamp(dot(_323, _359), 0.0, 1.0);
        float _404 = (((_400 * _398) - _400) * _400) + 1.0;
        float _412 = sqrt((((((-9.9999997473787516355514526367188e-06) - _363) * _398) + _364) * _364) + _398);
        float3 _427 = float3(fast::clamp(dot(_305, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _441 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _443 = _441.x;
        uint _454 = ((uint(_328.y * float(_441.y)) * _443) + uint(_328.x * float(_443))) * 8u;
        float3 _455 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _456 = -_455;
        float _458 = 6.0 - (_301 * 6.0);
        float _460 = fast::clamp(dot(_456, _323), 0.0, 1.0);
        float4 _464 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_460, _301), level(0.0));
        float3 _467 = mix(_464.xxx, _464.yyy, _305);
        float4 _470 = Fwd_RandomRotations.read(uint2(uint2(_333)), 0u);
        float _471 = _470.w;
        float _473 = fast::clamp(1.0 - _471, 0.0, 1.0);
        float _476 = fast::clamp(1.0 - (_471 * 1.5), 0.0, 1.0);
        float _477 = _473 * _473;
        float _479 = precise::max(_476 * _476, 0.300000011920928955078125);
        float _484 = fast::clamp((powr(_460 + _479, _301) - 1.0) + _479, 0.0, 1.0);
        float3 _488;
        float3 _491;
        _488 = ((mix(_305, _427, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _359), 0.0, 1.0), 5.0))) * ((_398 / (_404 * _404)) * (0.5 / ((_354 * _412) + (_364 * sqrt(((((-_354) * _398) + _354) * _354) + _398)))))) * _354) * _350;
        _491 = _350 * (_365 * ((mix(1.0, _376, (((_378 * _378) * _378) * _378) * _378) * mix(1.0, _376, _389)) * _370)).x;
        float3 _489;
        float3 _492;
        float _494;
        int _496;
        uint _498;
        uint _500;
        int _503;
        float _493 = 0.0;
        int _495 = -1;
        uint _497 = Fwd_TileLightMask._m0[_454];
        uint _499 = 0u;
        for (;;)
        {
            _503 = _495;
            _498 = _497;
            _500 = _499;
            int _504;
            uint _506;
            uint _507;
            for (;;)
            {
                if (_500 < 8u)
                {
                    _504 = int(spvFindLSB(_498 & uint((_503 < 31) ? (~((1 << ((_503 + 1) & 31)) - 1)) : 0)));
                    if (_504 >= 0)
                    {
                        _496 = _504;
                        break;
                    }
                    _507 = _500 + 1u;
                    _506 = Fwd_TileLightMask._m0[_507 + _454];
                    _503 = _504;
                    _498 = _506;
                    _500 = _507;
                    continue;
                }
                else
                {
                    _496 = _503;
                    break;
                }
            }
            uint _528 = uint(_496) + (_500 * 32u);
            int _531 = int(Fwd_TiledLightsShadeInfo._m0[_528].lightType);
            if ((_496 < 0) || (_531 > 4))
            {
                break;
            }
            if (((_531 == 1) && (_493 < 1.0)) && true)
            {
                float3 _554 = Fwd_TiledLightsShadeInfo._m0[_528].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _558 = dot(Fwd_TiledLightsShadeInfo._m0[_528].projectorMatrix[0u].xyz, _554);
                float _562 = dot(Fwd_TiledLightsShadeInfo._m0[_528].projectorMatrix[1u].xyz, _554);
                float _566 = dot(Fwd_TiledLightsShadeInfo._m0[_528].projectorMatrix[2u].xyz, _554);
                float3 _567 = float3(_558, _562, _566);
                float3 _678;
                float3 _679;
                float _680;
                if (((abs(_558) < 1.0) && (abs(_562) < 1.0)) && (abs(_566) < 1.0))
                {
                    float3 _578 = _567 * _567;
                    float3 _579 = _578.yzx;
                    float3 _580 = _578.zxy;
                    float3 _593 = (_567 * sqrt((float3(1.0) - ((_579 + _580) * 0.5)) + ((_579 * _580) * 0.3333333432674407958984375))) * 1.0;
                    float _599 = fast::clamp(fast::clamp(1.0 + dot(_593, -_593), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_528].attenuationParams)[1], 0.0, 1.0);
                    float _615 = (1.0 - _493) * (((_599 * _599) * (3.0 - (2.0 * _599))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_528].attenuationParams)[0]);
                    float _617 = float(Fwd_TiledLightsShadeInfo._m0[_528].resIndex & 65535u);
                    float4 _621 = float4(_323, _617);
                    float3 _631 = Fwd_TiledLightsShadeInfo._m0[_528].color.xyz * _615;
                    float3 _642 = fast::normalize(reflect(_455, _323));
                    float3 _648 = select((_554 + Fwd_TiledLightsShadeInfo._m0[_528].shadowMatrix[0u].xyz) / _642, (_554 + Fwd_TiledLightsShadeInfo._m0[_528].shadowMatrix[1u].xyz) / _642, _642 > float3(0.0));
                    float4 _661 = float4((-_554) + (_642 * precise::min(precise::min(_648.x, _648.y), _648.z)), _617);
                    _678 = _488 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _661.xyz, uint(rint(_661.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_528].resIndex >> 24u) & 255u), _458))).xyz) * _467).xyz * _631) * _484) * Fwd_TiledLightsShadeInfo._m0[_528].color.w);
                    _679 = _491 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _621.xyz, uint(rint(_621.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_528].resIndex >> 16u) & 255u))).xyz).xyz * _631) * _477);
                    _680 = _493 + _615;
                }
                else
                {
                    _678 = _488;
                    _679 = _491;
                    _680 = _493;
                }
                _489 = _678;
                _492 = _679;
                _494 = _680;
            }
            else
            {
                _489 = _488;
                _492 = _491;
                _494 = _493;
            }
            _488 = _489;
            _491 = _492;
            _493 = _494;
            _495 = _496;
            _497 = _498;
            _499 = _500;
            continue;
        }
        float3 _684;
        float3 _686;
        _684 = _488;
        _686 = _491;
        uint _682;
        float3 _685;
        float3 _687;
        uint _689;
        int _691;
        uint _681 = _498;
        uint _688 = _500;
        int _690 = _496;
        for (;;)
        {
            if (_690 < 0)
            {
                break;
            }
            uint _751 = uint(_690) + (_688 * 32u);
            int _754 = int(Fwd_TiledLightsShadeInfo._m0[_751].lightType);
            float3 _765 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _766 = Fwd_TiledLightsShadeInfo._m0[_751].posRad.xyz - _765;
            float _769 = length(_766);
            if ((true && (_754 > 4)) && (_769 < Fwd_TiledLightsShadeInfo._m0[_751].posRad.w))
            {
                float3 _775 = fast::normalize(_766);
                float _784 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_751].posRad.w - _769) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_751].posRad.w), 0.0, 1.0);
                float _788 = 1.0 + (precise::max(_769 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_751].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_751].attenuationParams)[0]);
                float _791 = (_784 * _784) / (_788 * _788);
                float3 _792 = Fwd_TiledLightsShadeInfo._m0[_751].color.xyz * _791;
                float3 _889;
                bool _890;
                bool _891;
                if (_754 == 6)
                {
                    float3 _886;
                    bool _887;
                    bool _888;
                    if (_791 > 0.0)
                    {
                        float4 _850 = float4(_765, 1.0) * Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix;
                        float _851 = _850.w;
                        float2 _854 = _850.xy / float2(_851);
                        float _856 = _854.x;
                        float _857 = _854.y;
                        bool _863 = ((_851 < 0.0) || (precise::min(_856, _857) < 0.0)) || (precise::max(_856, _857) > 1.0);
                        float3 _880;
                        if (_863)
                        {
                            _880 = _792;
                        }
                        else
                        {
                            float3 _874 = float3(_856, _857, float(Fwd_TiledLightsShadeInfo._m0[_751].resIndex & 65535u));
                            _880 = _792 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _874.xy, uint(rint(_874.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_751].resIndex >> 16u) & 255u))).xxx;
                        }
                        _886 = _880;
                        _887 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_751].shadowParams)[0] > 0.0) ? true : false;
                        _888 = _863 ? true : false;
                    }
                    else
                    {
                        _886 = _792;
                        _887 = false;
                        _888 = false;
                    }
                    _889 = _886;
                    _890 = _887;
                    _891 = _888;
                }
                else
                {
                    bool _797 = _754 == 7;
                    bool _839;
                    if (_797)
                    {
                        float3 _800 = abs(_766);
                        float _801 = _800.x;
                        float _802 = _800.y;
                        float _804 = _800.z;
                        _839 = Fwd_TiledLightsShadeInfo._m0[_751].resIndex != uint((((int(_801 > _802) * int(_801 > _804)) * int(_766.x == _801)) + ((int(_801 <= _802) * int(_802 > _804)) * (2 + int(_766.y == _802)))) + ((int(_801 <= _804) * int(_802 <= _804)) * (4 + int(_766.z == _804))));
                    }
                    else
                    {
                        _839 = false;
                    }
                    _889 = _792;
                    _890 = _797 ? true : false;
                    _891 = _839;
                }
                float3 _1865;
                float3 _1866;
                if (!_891)
                {
                    float _906;
                    if (_890)
                    {
                        uint3 _901 = uint3(int3(_336, _337, int(Fwd_TiledLightsShadeInfo._m0[_751].shadowMaskIndex)));
                        _906 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_901.xy), uint(_901.z), 0u)).x;
                    }
                    else
                    {
                        _906 = 1.0;
                    }
                    float3 _907 = _889 * _906;
                    float _914 = fast::clamp(dot(_323, _775), 0.0, 1.0);
                    float3 _1858;
                    float3 _1859;
                    if (_754 == 8)
                    {
                        float _970 = float(Fwd_TiledLightsShadeInfo._m0[_751].resIndex & 65535u);
                        float3 _1856;
                        float3 _1857;
                        do
                        {
                            float3 _977 = float3(Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[0].z);
                            float3 _981 = float3(Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[1].z);
                            float3 _985 = float3(Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[2].z);
                            float3 _989 = float3(Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[3].z);
                            uint _991 = uint(Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[0].w);
                            bool _993 = Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[1].w != 0.0;
                            bool _995 = Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[2].w != 0.0;
                            float3 _1005 = _977 - in.in_var_TEXCOORD3.xyz;
                            bool _1007 = dot(_1005, cross(_981 - _977, _989 - _977)) < 0.0;
                            bool _1008 = !_993;
                            if (_1007 && _1008)
                            {
                                _1856 = float3(0.0);
                                _1857 = float3(0.0);
                                break;
                            }
                            float _1014 = fast::clamp(dot(_323, _456), 0.0, 1.0);
                            float2 _1019 = (float2(precise::max(_396, 0.0199999995529651641845703125), sqrt(1.0 - _1014)) * 0.984375) + float2(0.0078125);
                            float4 _1023 = LTCTex_1.sample(SampStateTrilinearClamp, _1019, level(0.0));
                            float4 _1027 = LTCTex_2.sample(SampStateTrilinearClamp, _1019, level(0.0));
                            float3x3 _1034 = float3x3(float3(_1023.x, 0.0, _1023.z), float3(0.0, 1.0, 0.0), float3(_1023.y, 0.0, _1023.w));
                            float3 _1037 = fast::normalize(_456 - (_323 * _1014));
                            float3 _1038 = cross(_323, _1037);
                            float3 _1846;
                            float3 _1847;
                            if (_991 == 1u)
                            {
                                float3x3 _1536 = float3x3(_1037, _1038, _323);
                                float3x3 _1537 = _1536 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1538 = _1005 * _1537;
                                float3 _1539 = _981 - in.in_var_TEXCOORD3.xyz;
                                float3 _1540 = _1539 * _1537;
                                float3 _1541 = _985 - in.in_var_TEXCOORD3.xyz;
                                float3 _1543 = _989 - in.in_var_TEXCOORD3.xyz;
                                float3 _1544 = _1543 * _1537;
                                float3 _1587;
                                if (_995)
                                {
                                    float3 _1547 = _1540 - _1538;
                                    float3 _1548 = _1544 - _1538;
                                    float3 _1549 = cross(_1547, _1548);
                                    float _1550 = dot(_1549, _1549);
                                    float _1551 = dot(_1549, _1538);
                                    float3 _1555 = ((_1549 * _1551) / float3(_1550)) - _1538;
                                    float _1556 = dot(_1547, _1548);
                                    float _1558 = 1.0 / dot(_1547, _1547);
                                    float3 _1561 = _1548 - ((_1547 * _1556) * _1558);
                                    float _1564 = dot(_1561, _1555) / dot(_1561, _1561);
                                    float3 _1579 = float3(float2(0.125) + (float2((dot(_1547, _1555) * _1558) - ((_1556 * _1558) * _1564), _1564) * 0.75), _970);
                                    _1587 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1579.xy, uint(rint(_1579.z)), level(log(2048.0 * (abs(_1551) / powr(_1550, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1587 = float3(1.0);
                                }
                                float3 _1588 = fast::normalize(_1538);
                                float3 _1589 = fast::normalize(_1540);
                                float3 _1590 = fast::normalize(_1541 * _1537);
                                float3 _1591 = fast::normalize(_1544);
                                float _1592 = dot(_1588, _1589);
                                float _1593 = abs(_1592);
                                float _1601 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1593)) * _1593)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1593) * _1593));
                                float _1612 = dot(_1589, _1590);
                                float _1613 = abs(_1612);
                                float _1621 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1613)) * _1613)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1613) * _1613));
                                float _1633 = dot(_1590, _1591);
                                float _1634 = abs(_1633);
                                float _1642 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1634)) * _1634)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1634) * _1634));
                                float _1654 = dot(_1591, _1588);
                                float _1655 = abs(_1654);
                                float _1663 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1655)) * _1655)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1655) * _1655));
                                float3 _1674 = (((cross(_1588, _1589) * ((_1592 > 0.0) ? _1601 : ((0.5 * rsqrt(precise::max(1.0 - (_1592 * _1592), 1.0000000116860974230803549289703e-07))) - _1601))) + (cross(_1589, _1590) * ((_1612 > 0.0) ? _1621 : ((0.5 * rsqrt(precise::max(1.0 - (_1612 * _1612), 1.0000000116860974230803549289703e-07))) - _1621)))) + (cross(_1590, _1591) * ((_1633 > 0.0) ? _1642 : ((0.5 * rsqrt(precise::max(1.0 - (_1633 * _1633), 1.0000000116860974230803549289703e-07))) - _1642)))) + (cross(_1591, _1588) * ((_1654 > 0.0) ? _1663 : ((0.5 * rsqrt(precise::max(1.0 - (_1654 * _1654), 1.0000000116860974230803549289703e-07))) - _1663)));
                                float _1675 = length(_1674);
                                float _1676 = _1674.z;
                                float3x3 _1693 = _1536 * _1034;
                                float3 _1694 = _1005 * _1693;
                                float3 _1695 = _1539 * _1693;
                                float3 _1697 = _1543 * _1693;
                                float3 _1740;
                                if (_995)
                                {
                                    float3 _1700 = _1695 - _1694;
                                    float3 _1701 = _1697 - _1694;
                                    float3 _1702 = cross(_1700, _1701);
                                    float _1703 = dot(_1702, _1702);
                                    float _1704 = dot(_1702, _1694);
                                    float3 _1708 = ((_1702 * _1704) / float3(_1703)) - _1694;
                                    float _1709 = dot(_1700, _1701);
                                    float _1711 = 1.0 / dot(_1700, _1700);
                                    float3 _1714 = _1701 - ((_1700 * _1709) * _1711);
                                    float _1717 = dot(_1714, _1708) / dot(_1714, _1714);
                                    float3 _1732 = float3(float2(0.125) + (float2((dot(_1700, _1708) * _1711) - ((_1709 * _1711) * _1717), _1717) * 0.75), _970);
                                    _1740 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1732.xy, uint(rint(_1732.z)), level(log(2048.0 * (abs(_1704) / powr(_1703, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1740 = float3(1.0);
                                }
                                float3 _1741 = fast::normalize(_1694);
                                float3 _1742 = fast::normalize(_1695);
                                float3 _1743 = fast::normalize(_1541 * _1693);
                                float3 _1744 = fast::normalize(_1697);
                                float _1745 = dot(_1741, _1742);
                                float _1746 = abs(_1745);
                                float _1754 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1746)) * _1746)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1746) * _1746));
                                float _1765 = dot(_1742, _1743);
                                float _1766 = abs(_1765);
                                float _1774 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1766)) * _1766)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1766) * _1766));
                                float _1786 = dot(_1743, _1744);
                                float _1787 = abs(_1786);
                                float _1795 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1787)) * _1787)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1787) * _1787));
                                float _1807 = dot(_1744, _1741);
                                float _1808 = abs(_1807);
                                float _1816 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1808)) * _1808)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1808) * _1808));
                                float3 _1827 = (((cross(_1741, _1742) * ((_1745 > 0.0) ? _1754 : ((0.5 * rsqrt(precise::max(1.0 - (_1745 * _1745), 1.0000000116860974230803549289703e-07))) - _1754))) + (cross(_1742, _1743) * ((_1765 > 0.0) ? _1774 : ((0.5 * rsqrt(precise::max(1.0 - (_1765 * _1765), 1.0000000116860974230803549289703e-07))) - _1774)))) + (cross(_1743, _1744) * ((_1786 > 0.0) ? _1795 : ((0.5 * rsqrt(precise::max(1.0 - (_1786 * _1786), 1.0000000116860974230803549289703e-07))) - _1795)))) + (cross(_1744, _1741) * ((_1807 > 0.0) ? _1816 : ((0.5 * rsqrt(precise::max(1.0 - (_1807 * _1807), 1.0000000116860974230803549289703e-07))) - _1816)));
                                float _1828 = length(_1827);
                                float _1829 = _1827.z;
                                _1846 = float3(_1675 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1007 ? (-_1676) : _1676) / _1675) * 0.5) + 0.5, _1675) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1587;
                                _1847 = float3(_1828 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1007 ? (-_1829) : _1829) / _1828) * 0.5) + 0.5, _1828) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1740;
                            }
                            else
                            {
                                float3 _1534;
                                float3 _1535;
                                if (_991 == 2u)
                                {
                                    float3 _1057;
                                    float3 _1059;
                                    float3 _1061;
                                    float3 _1296;
                                    do
                                    {
                                        float3x3 _1050 = float3x3(_1037, _1038, _323);
                                        float3 _1051 = _1005 * _1050;
                                        float3 _1053 = (_981 - in.in_var_TEXCOORD3.xyz) * _1050;
                                        float3 _1055 = (_985 - in.in_var_TEXCOORD3.xyz) * _1050;
                                        _1057 = (_1051 + _1055) * 0.5;
                                        _1059 = (_1053 - _1055) * 0.5;
                                        _1061 = (_1053 - _1051) * 0.5;
                                        float3 _1062 = _1057 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1063 = _1059 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1064 = _1061 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1066 = dot(cross(_1063, _1064), _1062);
                                        bool _1067 = _1066 < 9.9999999747524270787835121154785e-07;
                                        if (_1008 && _1067)
                                        {
                                            _1296 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_993 && _1067) && (_1066 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1296 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1077 = dot(_1063, _1063);
                                        float _1078 = dot(_1064, _1064);
                                        float _1079 = dot(_1063, _1064);
                                        float _1081 = _1077 * _1078;
                                        float _1134;
                                        float _1135;
                                        float3 _1136;
                                        float3 _1137;
                                        if ((abs(_1079) / sqrt(_1081)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1094 = _1077 + _1078;
                                            float _1099 = 2.0 * sqrt(((-_1079) * _1079) + _1081);
                                            float _1102 = 0.5 * sqrt(_1094 - _1099);
                                            float _1105 = 0.5 * sqrt(_1094 + _1099);
                                            float _1106 = _1102 + _1105;
                                            float _1107 = _1102 - _1105;
                                            float _1108 = _1106 * _1106;
                                            float _1109 = _1107 * _1107;
                                            float3 _1128;
                                            float3 _1129;
                                            if (_1077 > _1078)
                                            {
                                                float3 _1121 = _1063 * _1079;
                                                _1128 = _1121 + (_1064 * (_1109 - _1077));
                                                _1129 = _1121 + (_1064 * (_1108 - _1077));
                                            }
                                            else
                                            {
                                                float3 _1114 = _1064 * _1079;
                                                _1128 = _1114 + (_1063 * (_1109 - _1078));
                                                _1129 = _1114 + (_1063 * (_1108 - _1078));
                                            }
                                            _1134 = 1.0 / _1109;
                                            _1135 = 1.0 / _1108;
                                            _1136 = fast::normalize(_1128);
                                            _1137 = fast::normalize(_1129);
                                        }
                                        else
                                        {
                                            float _1088 = 1.0 / _1077;
                                            float _1089 = 1.0 / _1078;
                                            _1134 = _1089;
                                            _1135 = _1088;
                                            _1136 = _1064 * sqrt(_1089);
                                            _1137 = _1063 * sqrt(_1088);
                                        }
                                        float3 _1138 = cross(_1137, _1136);
                                        float3 _1144;
                                        if (dot(_1062, _1138) < 0.0)
                                        {
                                            _1144 = _1138 * (-1.0);
                                        }
                                        else
                                        {
                                            _1144 = _1138;
                                        }
                                        float _1145 = dot(_1144, _1062);
                                        float _1147 = dot(_1137, _1062) / _1145;
                                        float _1149 = dot(_1136, _1062) / _1145;
                                        float _1150 = _1145 * _1145;
                                        float _1151 = _1135 * _1150;
                                        float _1152 = _1134 * _1150;
                                        float _1153 = _1151 * _1152;
                                        float _1155 = 1.0 + (_1147 * _1147);
                                        float _1156 = _1149 * _1149;
                                        float4 _1166 = float4(_1153, ((_1153 * (_1155 + _1156)) - _1151) - _1152, (1.0 - (_1151 * _1155)) - (_1152 * (1.0 + _1156)), 1.0);
                                        float2 _1168 = _1166.yz * float2(0.3333333432674407958984375);
                                        float _1170 = _1168.y;
                                        float _1171 = _1168.x;
                                        float _1172 = -_1170;
                                        float _1174 = (_1172 * _1170) + _1171;
                                        float _1175 = -_1171;
                                        float _1177 = (_1175 * _1170) + _1153;
                                        float _1180 = dot(float2(_1170, _1175), float4(_1166.x, _1168.x, _1168.y, _1166.w).xy);
                                        float _1190 = sqrt(dot(float2(4.0 * _1174, -_1177), float3(_1174, _1177, _1180).zy));
                                        float _1193 = precise::atan2(_1190, -((((-2.0) * _1170) * _1174) + _1177)) * 0.3333333432674407958984375;
                                        float _1196 = 2.0 * sqrt(-_1174);
                                        float _1198 = _1196 * cos(_1193);
                                        float _1201 = _1196 * cos(_1193 + 2.0943334102630615234375);
                                        float _1206 = (((_1198 + _1201) > (2.0 * _1170)) ? _1198 : _1201) - _1170;
                                        float _1207 = -_1153;
                                        float _1209 = 2.0 * _1171;
                                        float _1215 = precise::atan2(_1153 * _1190, -((_1207 * _1177) + (_1209 * _1180))) * 0.3333333432674407958984375;
                                        float _1218 = 2.0 * sqrt(-_1180);
                                        float _1220 = _1218 * cos(_1215);
                                        float _1223 = _1218 * cos(_1215 + 2.0943334102630615234375);
                                        float _1227 = (((_1220 + _1223) < _1209) ? _1220 : _1223) + _1171;
                                        float _1230 = ((-_1206) * _1227) - _1207;
                                        float _1238 = _1207 / _1227;
                                        float _1239 = ((_1171 * _1230) - (_1170 * (_1206 * _1207))) / ((_1172 * _1230) + (_1171 * _1227));
                                        float3 _1240 = float3(_1238, _1239, _1206);
                                        float3 _1255;
                                        if ((_1238 < _1239) && (_1238 < _1206))
                                        {
                                            _1255 = _1240.yxz;
                                        }
                                        else
                                        {
                                            float3 _1253;
                                            if ((_1206 < _1238) && (_1206 < _1239))
                                            {
                                                _1253 = _1240.xzy;
                                            }
                                            else
                                            {
                                                _1253 = _1240;
                                            }
                                            _1255 = _1253;
                                        }
                                        float _1270 = -_1255.y;
                                        float _1272 = sqrt(_1270 / _1255.z);
                                        float _1274 = sqrt(_1270 / _1255.x);
                                        float _1282 = (_1272 * _1274) * rsqrt((1.0 + (_1272 * _1272)) * (1.0 + (_1274 * _1274)));
                                        _1296 = float3(_1282 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1151 * _1147) / (_1151 - _1255.y), (_1152 * _1149) / (_1152 - _1255.y), 1.0) * transpose(float3x3(_1137, _1136, _1144))).z * 0.5) + 0.5, _1282) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1533;
                                    do
                                    {
                                        float3 _1299 = _1057 * _1034;
                                        float3 _1300 = _1059 * _1034;
                                        float3 _1301 = _1061 * _1034;
                                        float _1303 = dot(cross(_1300, _1301), _1299);
                                        bool _1304 = _1303 < 9.9999999747524270787835121154785e-07;
                                        if (_1008 && _1304)
                                        {
                                            _1533 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_993 && _1304) && (_1303 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1533 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1314 = dot(_1300, _1300);
                                        float _1315 = dot(_1301, _1301);
                                        float _1316 = dot(_1300, _1301);
                                        float _1318 = _1314 * _1315;
                                        float _1371;
                                        float _1372;
                                        float3 _1373;
                                        float3 _1374;
                                        if ((abs(_1316) / sqrt(_1318)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1331 = _1314 + _1315;
                                            float _1336 = 2.0 * sqrt(((-_1316) * _1316) + _1318);
                                            float _1339 = 0.5 * sqrt(_1331 - _1336);
                                            float _1342 = 0.5 * sqrt(_1331 + _1336);
                                            float _1343 = _1339 + _1342;
                                            float _1344 = _1339 - _1342;
                                            float _1345 = _1343 * _1343;
                                            float _1346 = _1344 * _1344;
                                            float3 _1365;
                                            float3 _1366;
                                            if (_1314 > _1315)
                                            {
                                                float3 _1358 = _1300 * _1316;
                                                _1365 = _1358 + (_1301 * (_1346 - _1314));
                                                _1366 = _1358 + (_1301 * (_1345 - _1314));
                                            }
                                            else
                                            {
                                                float3 _1351 = _1301 * _1316;
                                                _1365 = _1351 + (_1300 * (_1346 - _1315));
                                                _1366 = _1351 + (_1300 * (_1345 - _1315));
                                            }
                                            _1371 = 1.0 / _1346;
                                            _1372 = 1.0 / _1345;
                                            _1373 = fast::normalize(_1365);
                                            _1374 = fast::normalize(_1366);
                                        }
                                        else
                                        {
                                            float _1325 = 1.0 / _1314;
                                            float _1326 = 1.0 / _1315;
                                            _1371 = _1326;
                                            _1372 = _1325;
                                            _1373 = _1301 * sqrt(_1326);
                                            _1374 = _1300 * sqrt(_1325);
                                        }
                                        float3 _1375 = cross(_1374, _1373);
                                        float3 _1381;
                                        if (dot(_1299, _1375) < 0.0)
                                        {
                                            _1381 = _1375 * (-1.0);
                                        }
                                        else
                                        {
                                            _1381 = _1375;
                                        }
                                        float _1382 = dot(_1381, _1299);
                                        float _1384 = dot(_1374, _1299) / _1382;
                                        float _1386 = dot(_1373, _1299) / _1382;
                                        float _1387 = _1382 * _1382;
                                        float _1388 = _1372 * _1387;
                                        float _1389 = _1371 * _1387;
                                        float _1390 = _1388 * _1389;
                                        float _1392 = 1.0 + (_1384 * _1384);
                                        float _1393 = _1386 * _1386;
                                        float4 _1403 = float4(_1390, ((_1390 * (_1392 + _1393)) - _1388) - _1389, (1.0 - (_1388 * _1392)) - (_1389 * (1.0 + _1393)), 1.0);
                                        float2 _1405 = _1403.yz * float2(0.3333333432674407958984375);
                                        float _1407 = _1405.y;
                                        float _1408 = _1405.x;
                                        float _1409 = -_1407;
                                        float _1411 = (_1409 * _1407) + _1408;
                                        float _1412 = -_1408;
                                        float _1414 = (_1412 * _1407) + _1390;
                                        float _1417 = dot(float2(_1407, _1412), float4(_1403.x, _1405.x, _1405.y, _1403.w).xy);
                                        float _1427 = sqrt(dot(float2(4.0 * _1411, -_1414), float3(_1411, _1414, _1417).zy));
                                        float _1430 = precise::atan2(_1427, -((((-2.0) * _1407) * _1411) + _1414)) * 0.3333333432674407958984375;
                                        float _1433 = 2.0 * sqrt(-_1411);
                                        float _1435 = _1433 * cos(_1430);
                                        float _1438 = _1433 * cos(_1430 + 2.0943334102630615234375);
                                        float _1443 = (((_1435 + _1438) > (2.0 * _1407)) ? _1435 : _1438) - _1407;
                                        float _1444 = -_1390;
                                        float _1446 = 2.0 * _1408;
                                        float _1452 = precise::atan2(_1390 * _1427, -((_1444 * _1414) + (_1446 * _1417))) * 0.3333333432674407958984375;
                                        float _1455 = 2.0 * sqrt(-_1417);
                                        float _1457 = _1455 * cos(_1452);
                                        float _1460 = _1455 * cos(_1452 + 2.0943334102630615234375);
                                        float _1464 = (((_1457 + _1460) < _1446) ? _1457 : _1460) + _1408;
                                        float _1467 = ((-_1443) * _1464) - _1444;
                                        float _1475 = _1444 / _1464;
                                        float _1476 = ((_1408 * _1467) - (_1407 * (_1443 * _1444))) / ((_1409 * _1467) + (_1408 * _1464));
                                        float3 _1477 = float3(_1475, _1476, _1443);
                                        float3 _1492;
                                        if ((_1475 < _1476) && (_1475 < _1443))
                                        {
                                            _1492 = _1477.yxz;
                                        }
                                        else
                                        {
                                            float3 _1490;
                                            if ((_1443 < _1475) && (_1443 < _1476))
                                            {
                                                _1490 = _1477.xzy;
                                            }
                                            else
                                            {
                                                _1490 = _1477;
                                            }
                                            _1492 = _1490;
                                        }
                                        float _1507 = -_1492.y;
                                        float _1509 = sqrt(_1507 / _1492.z);
                                        float _1511 = sqrt(_1507 / _1492.x);
                                        float _1519 = (_1509 * _1511) * rsqrt((1.0 + (_1509 * _1509)) * (1.0 + (_1511 * _1511)));
                                        _1533 = float3(_1519 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1388 * _1384) / (_1388 - _1492.y), (_1389 * _1386) / (_1389 - _1492.y), 1.0) * transpose(float3x3(_1374, _1373, _1381))).z * 0.5) + 0.5, _1519) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1534 = _1296;
                                    _1535 = _1533;
                                }
                                else
                                {
                                    _1534 = float3(0.0);
                                    _1535 = float3(0.0);
                                }
                                _1846 = _1534;
                                _1847 = _1535;
                            }
                            _1856 = _1846;
                            _1857 = _1847 * (((_305 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_751].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _323), 0.0, 1.0)) * _1027.x) + ((float3(1.0) - _305) * _1027.y));
                            break;
                        } while(false);
                        _1858 = _1856;
                        _1859 = _1857;
                    }
                    else
                    {
                        float3 _920 = fast::normalize(_352 + _775);
                        float3 _923 = float3(_914);
                        float3 _924 = float3(fast::clamp(dot(_352, _920), 0.0, 1.0));
                        float3 _928 = _371 + (((_924 * 2.0) * _924) * _357);
                        float _929 = _928.x;
                        float3 _930 = float3(1.0) - _923;
                        float _931 = _930.x;
                        float3 _942;
                        _942.x = (_923 * ((mix(1.0, _929, (((_931 * _931) * _931) * _931) * _931) * mix(1.0, _929, _389)) * _370)).x;
                        float _944 = fast::clamp(dot(_323, _920), 0.0, 1.0);
                        float _948 = (((_944 * _398) - _944) * _944) + 1.0;
                        _1858 = _942;
                        _1859 = (mix(_305, _427, float3(powr(1.0 - fast::clamp(dot(_775, _920), 0.0, 1.0), 5.0))) * ((_398 / (_948 * _948)) * (0.5 / ((_914 * _412) + (_364 * sqrt(((((-_914) * _398) + _914) * _914) + _398)))))) * _914;
                    }
                    _1865 = _684 + (_1859 * _907);
                    _1866 = _686 + (_907 * _1858.x);
                }
                else
                {
                    _1865 = _684;
                    _1866 = _686;
                }
                _685 = _1865;
                _687 = _1866;
            }
            else
            {
                _685 = _684;
                _687 = _686;
            }
            _682 = _681;
            _689 = _688;
            int _1869;
            uint _1871;
            uint _1872;
            int _1868 = _690;
            for (;;)
            {
                if (_689 < 8u)
                {
                    _1869 = int(spvFindLSB(_682 & uint((_1868 < 31) ? (~((1 << ((_1868 + 1) & 31)) - 1)) : 0)));
                    if (_1869 >= 0)
                    {
                        _691 = _1869;
                        break;
                    }
                    _1872 = _689 + 1u;
                    _1871 = Fwd_TileLightMask._m0[_1872 + _454];
                    _1868 = _1869;
                    _682 = _1871;
                    _689 = _1872;
                    continue;
                }
                else
                {
                    _691 = _1868;
                    break;
                }
            }
            _681 = _682;
            _684 = _685;
            _686 = _687;
            _688 = _689;
            _690 = _691;
            continue;
        }
        float3 _702 = ((_686 * ((mix(PER_MATERIAL.MatDifColor.xyz * _259.xyz, float3(_289.xyz), _294) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(_305, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _684) + _217;
        float4 _703 = float4(_702.x, _702.y, _702.z, float4(0.0).w);
        _703.w = 1.0;
        float _743 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1895;
        if (abs(_743) > 0.00999999977648258209228515625)
        {
            _1895 = (exp(_743 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _743;
        }
        else
        {
            _1895 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1896 = length(in.in_var_TEXCOORD3.xyz);
        float _1906 = fast::clamp((_1896 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1916 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1895 * (_1896 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1906 * (2.0 - _1906)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1920 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_175, _175, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1945 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1920 * (2.0 - _1920)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1896 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_455, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1916).xyz, _703.xyz, float3(fast::clamp(_1916, 0.0, 1.0)));
        _1947 = float4(_1945.x, _1945.y, _1945.z, _703.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1947;
    return out;
}

