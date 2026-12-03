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

constant float3 _169 = {};
constant float3 _170 = {};
constant float _171 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> specularTex [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(6)]], texture2d<float> LTCTex_1 [[texture(7)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(8)]], texture2d_array<float> Fwd_SpotTexArray [[texture(9)]], texture2d<float> Fwd_RandomRotations [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], texture_buffer<uint> Fwd_TileLightMask [[texture(13)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1900;
    do
    {
        float3 _187 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _189 = dot(_187, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _213;
        if (_189)
        {
            float4 _198 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _199 = _198.xyz;
            _213 = _187 * precise::max((_199 * powr(precise::max(dot(_199, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _198.w, float3(0.0)).xyz;
        }
        else
        {
            _213 = _187;
        }
        if (_189 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1900 = float4(_213.x, _213.y, _213.z, float4(0.0).w);
            break;
        }
        float4 _232 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _233 = float3(_232.y, _232.x, _169.z);
        float2 _234 = _232.yx;
        _233.z = sqrt(fast::clamp(1.0 + dot(_234, -_234), 0.0, 1.0));
        float4 _247 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _249 = PER_MATERIAL.MatSpecColor.w * _247.x;
        float4 _255 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _263 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _265 = PER_MATERIAL.MatSpecColor.xyz * _263.xyz;
        float3 _270 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _233);
        float2 _275 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float3 _283 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
        float3 _285 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _287 = fast::clamp(dot(_270, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _289 = 1.0 - precise::min(_249, 1.0);
        float _290 = _289 * _289;
        float3 _292 = fast::normalize(_285 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _296 = abs(dot(_270, _285));
        float _297 = _296 + 9.9999997473787516355514526367188e-06;
        float3 _298 = float3(_287);
        float3 _300 = float3(fast::clamp(dot(_285, _292), 0.0, 1.0));
        float _303 = mix(1.0, 0.662251651287078857421875, _290);
        float3 _304 = float3(0.5 * _290);
        float3 _308 = _304 + (((_300 * 2.0) * _300) * _290);
        float _309 = _308.x;
        float3 _310 = float3(1.0) - _298;
        float _311 = _310.x;
        float3 _317 = float3(1.0) - precise::max(float3(_297), float3(0.100000001490116119384765625));
        float _318 = _317.x;
        float _322 = (((_318 * _318) * _318) * _318) * _318;
        float _328 = 1.0 - _249;
        float _329 = _328 * _328;
        float _330 = precise::max(_329, 0.001000000047497451305389404296875);
        float _331 = _330 * _330;
        float _333 = fast::clamp(dot(_270, _292), 0.0, 1.0);
        float _337 = (((_333 * _331) - _333) * _333) + 1.0;
        float _345 = sqrt((((((-9.9999997473787516355514526367188e-06) - _296) * _331) + _297) * _297) + _331);
        float3 _360 = float3(fast::clamp(dot(_265, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _377 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _379 = _377.x;
        uint _390 = ((uint(_275.y * float(_377.y)) * _379) + uint(_275.x * float(_379))) * 8u;
        float3 _391 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _392 = -_391;
        float _394 = 6.0 - (_249 * 6.0);
        float _396 = fast::clamp(dot(_392, _270), 0.0, 1.0);
        float4 _400 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_396, _249), level(0.0));
        float3 _403 = mix(_400.xxx, _400.yyy, _265);
        float2 _404 = _275 * CBPerViewGlobal.CV_ScreenSize.xy;
        float4 _407 = Fwd_RandomRotations.read(uint2(uint2(_404)), 0u);
        float _408 = _407.w;
        float _410 = fast::clamp(1.0 - _408, 0.0, 1.0);
        float _413 = fast::clamp(1.0 - (_408 * 1.5), 0.0, 1.0);
        float _414 = _410 * _410;
        float _416 = precise::max(_413 * _413, 0.300000011920928955078125);
        float _421 = fast::clamp((powr(_396 + _416, _249) - 1.0) + _416, 0.0, 1.0);
        uint4 _423 = Fwd_TileLightMask.read(uint(_390));
        uint _424 = _423.x;
        float3 _426;
        float3 _429;
        _426 = ((mix(_265, _360, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _292), 0.0, 1.0), 5.0))) * ((_331 / (_337 * _337)) * (0.5 / ((_287 * _345) + (_297 * sqrt(((((-_287) * _331) + _287) * _287) + _331)))))) * _287) * _283;
        _429 = _283 * (_298 * ((mix(1.0, _309, (((_311 * _311) * _311) * _311) * _311) * mix(1.0, _309, _322)) * _303)).x;
        float3 _427;
        float3 _430;
        float _432;
        int _434;
        uint _436;
        uint _438;
        int _441;
        float _431 = 0.0;
        int _433 = -1;
        uint _435 = _424;
        uint _437 = 0u;
        for (;;)
        {
            _441 = _433;
            _436 = _435;
            _438 = _437;
            int _442;
            uint _444;
            uint _445;
            for (;;)
            {
                if (_438 < 8u)
                {
                    _442 = int(spvFindLSB(_436 & uint((_441 < 31) ? (~((1 << ((_441 + 1) & 31)) - 1)) : 0)));
                    if (_442 >= 0)
                    {
                        _434 = _442;
                        break;
                    }
                    _445 = _438 + 1u;
                    _444 = Fwd_TileLightMask.read(uint((_445 + _390))).x;
                    _441 = _442;
                    _436 = _444;
                    _438 = _445;
                    continue;
                }
                else
                {
                    _434 = _441;
                    break;
                }
            }
            uint _467 = uint(_434) + (_438 * 32u);
            int _470 = int(Fwd_TiledLightsShadeInfo._m0[_467].lightType);
            if ((_434 < 0) || (_470 > 4))
            {
                break;
            }
            if (((_470 == 1) && (_431 < 1.0)) && true)
            {
                float3 _493 = Fwd_TiledLightsShadeInfo._m0[_467].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _497 = dot(Fwd_TiledLightsShadeInfo._m0[_467].projectorMatrix[0u].xyz, _493);
                float _501 = dot(Fwd_TiledLightsShadeInfo._m0[_467].projectorMatrix[1u].xyz, _493);
                float _505 = dot(Fwd_TiledLightsShadeInfo._m0[_467].projectorMatrix[2u].xyz, _493);
                float3 _506 = float3(_497, _501, _505);
                float3 _617;
                float3 _618;
                float _619;
                if (((abs(_497) < 1.0) && (abs(_501) < 1.0)) && (abs(_505) < 1.0))
                {
                    float3 _517 = _506 * _506;
                    float3 _518 = _517.yzx;
                    float3 _519 = _517.zxy;
                    float3 _532 = (_506 * sqrt((float3(1.0) - ((_518 + _519) * 0.5)) + ((_518 * _519) * 0.3333333432674407958984375))) * 1.0;
                    float _538 = fast::clamp(fast::clamp(1.0 + dot(_532, -_532), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_467].attenuationParams)[1], 0.0, 1.0);
                    float _554 = (1.0 - _431) * (((_538 * _538) * (3.0 - (2.0 * _538))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_467].attenuationParams)[0]);
                    float _556 = float(Fwd_TiledLightsShadeInfo._m0[_467].resIndex & 65535u);
                    float4 _560 = float4(_270, _556);
                    float3 _570 = Fwd_TiledLightsShadeInfo._m0[_467].color.xyz * _554;
                    float3 _581 = fast::normalize(reflect(_391, _270));
                    float3 _587 = select((_493 + Fwd_TiledLightsShadeInfo._m0[_467].shadowMatrix[0u].xyz) / _581, (_493 + Fwd_TiledLightsShadeInfo._m0[_467].shadowMatrix[1u].xyz) / _581, _581 > float3(0.0));
                    float4 _600 = float4((-_493) + (_581 * precise::min(precise::min(_587.x, _587.y), _587.z)), _556);
                    float4 _604 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _600.xyz, uint(rint(_600.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_467].resIndex >> 24u) & 255u), _394)));
                    _617 = _426 + ((((float3(_604.xyz) * _403).xyz * _570) * _421) * Fwd_TiledLightsShadeInfo._m0[_467].color.w);
                    _618 = _429 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _560.xyz, uint(rint(_560.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_467].resIndex >> 16u) & 255u))).xyz).xyz * _570) * _414);
                    _619 = _431 + _554;
                }
                else
                {
                    _617 = _426;
                    _618 = _429;
                    _619 = _431;
                }
                _427 = _617;
                _430 = _618;
                _432 = _619;
            }
            else
            {
                _427 = _426;
                _430 = _429;
                _432 = _431;
            }
            _426 = _427;
            _429 = _430;
            _431 = _432;
            _433 = _434;
            _435 = _436;
            _437 = _438;
            continue;
        }
        float3 _623;
        float3 _625;
        _623 = _426;
        _625 = _429;
        uint _621;
        float3 _624;
        float3 _626;
        uint _628;
        int _630;
        uint _620 = _436;
        uint _627 = _438;
        int _629 = _434;
        for (;;)
        {
            if (_629 < 0)
            {
                break;
            }
            uint _699 = uint(_629) + (_627 * 32u);
            int _702 = int(Fwd_TiledLightsShadeInfo._m0[_699].lightType);
            float3 _713 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _714 = Fwd_TiledLightsShadeInfo._m0[_699].posRad.xyz - _713;
            float _717 = length(_714);
            if ((true && (_702 > 4)) && (_717 < Fwd_TiledLightsShadeInfo._m0[_699].posRad.w))
            {
                float3 _723 = fast::normalize(_714);
                float _732 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_699].posRad.w - _717) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_699].posRad.w), 0.0, 1.0);
                float _736 = 1.0 + (precise::max(_717 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_699].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_699].attenuationParams)[0]);
                float _739 = (_732 * _732) / (_736 * _736);
                float3 _740 = Fwd_TiledLightsShadeInfo._m0[_699].color.xyz * _739;
                float3 _837;
                bool _838;
                bool _839;
                if (_702 == 6)
                {
                    float3 _834;
                    bool _835;
                    bool _836;
                    if (_739 > 0.0)
                    {
                        float4 _798 = float4(_713, 1.0) * Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix;
                        float _799 = _798.w;
                        float2 _802 = _798.xy / float2(_799);
                        float _804 = _802.x;
                        float _805 = _802.y;
                        bool _811 = ((_799 < 0.0) || (precise::min(_804, _805) < 0.0)) || (precise::max(_804, _805) > 1.0);
                        float3 _828;
                        if (_811)
                        {
                            _828 = _740;
                        }
                        else
                        {
                            float3 _822 = float3(_804, _805, float(Fwd_TiledLightsShadeInfo._m0[_699].resIndex & 65535u));
                            _828 = _740 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _822.xy, uint(rint(_822.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_699].resIndex >> 16u) & 255u))).xxx;
                        }
                        _834 = _828;
                        _835 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_699].shadowParams)[0] > 0.0) ? true : false;
                        _836 = _811 ? true : false;
                    }
                    else
                    {
                        _834 = _740;
                        _835 = false;
                        _836 = false;
                    }
                    _837 = _834;
                    _838 = _835;
                    _839 = _836;
                }
                else
                {
                    bool _745 = _702 == 7;
                    bool _787;
                    if (_745)
                    {
                        float3 _748 = abs(_714);
                        float _749 = _748.x;
                        float _750 = _748.y;
                        float _752 = _748.z;
                        _787 = Fwd_TiledLightsShadeInfo._m0[_699].resIndex != uint((((int(_749 > _750) * int(_749 > _752)) * int(_714.x == _749)) + ((int(_749 <= _750) * int(_750 > _752)) * (2 + int(_714.y == _750)))) + ((int(_749 <= _752) * int(_750 <= _752)) * (4 + int(_714.z == _752))));
                    }
                    else
                    {
                        _787 = false;
                    }
                    _837 = _740;
                    _838 = _745 ? true : false;
                    _839 = _787;
                }
                float3 _1817;
                float3 _1818;
                if (!_839)
                {
                    float _858;
                    if (_838)
                    {
                        uint3 _853 = uint3(int3(int(_404.x), int(_404.y), int(Fwd_TiledLightsShadeInfo._m0[_699].shadowMaskIndex)));
                        _858 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_853.xy), uint(_853.z), 0u)).x;
                    }
                    else
                    {
                        _858 = 1.0;
                    }
                    float3 _859 = _837 * _858;
                    float _866 = fast::clamp(dot(_270, _723), 0.0, 1.0);
                    float3 _1810;
                    float3 _1811;
                    if (_702 == 8)
                    {
                        float _922 = float(Fwd_TiledLightsShadeInfo._m0[_699].resIndex & 65535u);
                        float3 _1808;
                        float3 _1809;
                        do
                        {
                            float3 _929 = float3(Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].z);
                            float3 _933 = float3(Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[1].z);
                            float3 _937 = float3(Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[2].z);
                            float3 _941 = float3(Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[3].z);
                            uint _943 = uint(Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].w);
                            bool _945 = Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[1].w != 0.0;
                            bool _947 = Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[2].w != 0.0;
                            float3 _957 = _929 - in.in_var_TEXCOORD3.xyz;
                            bool _959 = dot(_957, cross(_933 - _929, _941 - _929)) < 0.0;
                            bool _960 = !_945;
                            if (_959 && _960)
                            {
                                _1808 = float3(0.0);
                                _1809 = float3(0.0);
                                break;
                            }
                            float _966 = fast::clamp(dot(_270, _392), 0.0, 1.0);
                            float2 _971 = (float2(precise::max(_329, 0.0199999995529651641845703125), sqrt(1.0 - _966)) * 0.984375) + float2(0.0078125);
                            float4 _975 = LTCTex_1.sample(SampStateTrilinearClamp, _971, level(0.0));
                            float4 _979 = LTCTex_2.sample(SampStateTrilinearClamp, _971, level(0.0));
                            float3x3 _986 = float3x3(float3(_975.x, 0.0, _975.z), float3(0.0, 1.0, 0.0), float3(_975.y, 0.0, _975.w));
                            float3 _989 = fast::normalize(_392 - (_270 * _966));
                            float3 _990 = cross(_270, _989);
                            float3 _1798;
                            float3 _1799;
                            if (_943 == 1u)
                            {
                                float3x3 _1488 = float3x3(_989, _990, _270);
                                float3x3 _1489 = _1488 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1490 = _957 * _1489;
                                float3 _1491 = _933 - in.in_var_TEXCOORD3.xyz;
                                float3 _1492 = _1491 * _1489;
                                float3 _1493 = _937 - in.in_var_TEXCOORD3.xyz;
                                float3 _1495 = _941 - in.in_var_TEXCOORD3.xyz;
                                float3 _1496 = _1495 * _1489;
                                float3 _1539;
                                if (_947)
                                {
                                    float3 _1499 = _1492 - _1490;
                                    float3 _1500 = _1496 - _1490;
                                    float3 _1501 = cross(_1499, _1500);
                                    float _1502 = dot(_1501, _1501);
                                    float _1503 = dot(_1501, _1490);
                                    float3 _1507 = ((_1501 * _1503) / float3(_1502)) - _1490;
                                    float _1508 = dot(_1499, _1500);
                                    float _1510 = 1.0 / dot(_1499, _1499);
                                    float3 _1513 = _1500 - ((_1499 * _1508) * _1510);
                                    float _1516 = dot(_1513, _1507) / dot(_1513, _1513);
                                    float3 _1531 = float3(float2(0.125) + (float2((dot(_1499, _1507) * _1510) - ((_1508 * _1510) * _1516), _1516) * 0.75), _922);
                                    _1539 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1531.xy, uint(rint(_1531.z)), level(log(2048.0 * (abs(_1503) / powr(_1502, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1539 = float3(1.0);
                                }
                                float3 _1540 = fast::normalize(_1490);
                                float3 _1541 = fast::normalize(_1492);
                                float3 _1542 = fast::normalize(_1493 * _1489);
                                float3 _1543 = fast::normalize(_1496);
                                float _1544 = dot(_1540, _1541);
                                float _1545 = abs(_1544);
                                float _1553 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1545)) * _1545)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1545) * _1545));
                                float _1564 = dot(_1541, _1542);
                                float _1565 = abs(_1564);
                                float _1573 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1565)) * _1565)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1565) * _1565));
                                float _1585 = dot(_1542, _1543);
                                float _1586 = abs(_1585);
                                float _1594 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1586)) * _1586)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1586) * _1586));
                                float _1606 = dot(_1543, _1540);
                                float _1607 = abs(_1606);
                                float _1615 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1607)) * _1607)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1607) * _1607));
                                float3 _1626 = (((cross(_1540, _1541) * ((_1544 > 0.0) ? _1553 : ((0.5 * rsqrt(precise::max(1.0 - (_1544 * _1544), 1.0000000116860974230803549289703e-07))) - _1553))) + (cross(_1541, _1542) * ((_1564 > 0.0) ? _1573 : ((0.5 * rsqrt(precise::max(1.0 - (_1564 * _1564), 1.0000000116860974230803549289703e-07))) - _1573)))) + (cross(_1542, _1543) * ((_1585 > 0.0) ? _1594 : ((0.5 * rsqrt(precise::max(1.0 - (_1585 * _1585), 1.0000000116860974230803549289703e-07))) - _1594)))) + (cross(_1543, _1540) * ((_1606 > 0.0) ? _1615 : ((0.5 * rsqrt(precise::max(1.0 - (_1606 * _1606), 1.0000000116860974230803549289703e-07))) - _1615)));
                                float _1627 = length(_1626);
                                float3x3 _1645 = _1488 * _986;
                                float3 _1646 = _957 * _1645;
                                float3 _1647 = _1491 * _1645;
                                float3 _1649 = _1495 * _1645;
                                float3 _1692;
                                if (_947)
                                {
                                    float3 _1652 = _1647 - _1646;
                                    float3 _1653 = _1649 - _1646;
                                    float3 _1654 = cross(_1652, _1653);
                                    float _1655 = dot(_1654, _1654);
                                    float _1656 = dot(_1654, _1646);
                                    float3 _1660 = ((_1654 * _1656) / float3(_1655)) - _1646;
                                    float _1661 = dot(_1652, _1653);
                                    float _1663 = 1.0 / dot(_1652, _1652);
                                    float3 _1666 = _1653 - ((_1652 * _1661) * _1663);
                                    float _1669 = dot(_1666, _1660) / dot(_1666, _1666);
                                    float3 _1684 = float3(float2(0.125) + (float2((dot(_1652, _1660) * _1663) - ((_1661 * _1663) * _1669), _1669) * 0.75), _922);
                                    _1692 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1684.xy, uint(rint(_1684.z)), level(log(2048.0 * (abs(_1656) / powr(_1655, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1692 = float3(1.0);
                                }
                                float3 _1693 = fast::normalize(_1646);
                                float3 _1694 = fast::normalize(_1647);
                                float3 _1695 = fast::normalize(_1493 * _1645);
                                float3 _1696 = fast::normalize(_1649);
                                float _1697 = dot(_1693, _1694);
                                float _1698 = abs(_1697);
                                float _1706 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1698)) * _1698)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1698) * _1698));
                                float _1717 = dot(_1694, _1695);
                                float _1718 = abs(_1717);
                                float _1726 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1718)) * _1718)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1718) * _1718));
                                float _1738 = dot(_1695, _1696);
                                float _1739 = abs(_1738);
                                float _1747 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1739)) * _1739)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1739) * _1739));
                                float _1759 = dot(_1696, _1693);
                                float _1760 = abs(_1759);
                                float _1768 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1760)) * _1760)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1760) * _1760));
                                float3 _1779 = (((cross(_1693, _1694) * ((_1697 > 0.0) ? _1706 : ((0.5 * rsqrt(precise::max(1.0 - (_1697 * _1697), 1.0000000116860974230803549289703e-07))) - _1706))) + (cross(_1694, _1695) * ((_1717 > 0.0) ? _1726 : ((0.5 * rsqrt(precise::max(1.0 - (_1717 * _1717), 1.0000000116860974230803549289703e-07))) - _1726)))) + (cross(_1695, _1696) * ((_1738 > 0.0) ? _1747 : ((0.5 * rsqrt(precise::max(1.0 - (_1738 * _1738), 1.0000000116860974230803549289703e-07))) - _1747)))) + (cross(_1696, _1693) * ((_1759 > 0.0) ? _1768 : ((0.5 * rsqrt(precise::max(1.0 - (_1759 * _1759), 1.0000000116860974230803549289703e-07))) - _1768)));
                                float _1780 = length(_1779);
                                float _1781 = _1779.z;
                                _1798 = float3(_1627 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_959 ? (-_1626.z) : _1626.z) / _1627) * 0.5) + 0.5, _1627) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1539;
                                _1799 = float3(_1780 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_959 ? (-_1781) : _1781) / _1780) * 0.5) + 0.5, _1780) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1692;
                            }
                            else
                            {
                                float3 _1486;
                                float3 _1487;
                                if (_943 == 2u)
                                {
                                    float3 _1009;
                                    float3 _1011;
                                    float3 _1013;
                                    float3 _1248;
                                    do
                                    {
                                        float3x3 _1002 = float3x3(_989, _990, _270);
                                        float3 _1003 = _957 * _1002;
                                        float3 _1005 = (_933 - in.in_var_TEXCOORD3.xyz) * _1002;
                                        float3 _1007 = (_937 - in.in_var_TEXCOORD3.xyz) * _1002;
                                        _1009 = (_1003 + _1007) * 0.5;
                                        _1011 = (_1005 - _1007) * 0.5;
                                        _1013 = (_1005 - _1003) * 0.5;
                                        float3 _1014 = _1009 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1015 = _1011 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1016 = _1013 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1018 = dot(cross(_1015, _1016), _1014);
                                        bool _1019 = _1018 < 9.9999999747524270787835121154785e-07;
                                        if (_960 && _1019)
                                        {
                                            _1248 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_945 && _1019) && (_1018 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1248 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1029 = dot(_1015, _1015);
                                        float _1030 = dot(_1016, _1016);
                                        float _1031 = dot(_1015, _1016);
                                        float _1033 = _1029 * _1030;
                                        float _1086;
                                        float _1087;
                                        float3 _1088;
                                        float3 _1089;
                                        if ((abs(_1031) / sqrt(_1033)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1046 = _1029 + _1030;
                                            float _1051 = 2.0 * sqrt(((-_1031) * _1031) + _1033);
                                            float _1054 = 0.5 * sqrt(_1046 - _1051);
                                            float _1057 = 0.5 * sqrt(_1046 + _1051);
                                            float _1058 = _1054 + _1057;
                                            float _1059 = _1054 - _1057;
                                            float _1060 = _1058 * _1058;
                                            float _1061 = _1059 * _1059;
                                            float3 _1080;
                                            float3 _1081;
                                            if (_1029 > _1030)
                                            {
                                                float3 _1073 = _1015 * _1031;
                                                _1080 = _1073 + (_1016 * (_1061 - _1029));
                                                _1081 = _1073 + (_1016 * (_1060 - _1029));
                                            }
                                            else
                                            {
                                                float3 _1066 = _1016 * _1031;
                                                _1080 = _1066 + (_1015 * (_1061 - _1030));
                                                _1081 = _1066 + (_1015 * (_1060 - _1030));
                                            }
                                            _1086 = 1.0 / _1061;
                                            _1087 = 1.0 / _1060;
                                            _1088 = fast::normalize(_1080);
                                            _1089 = fast::normalize(_1081);
                                        }
                                        else
                                        {
                                            float _1040 = 1.0 / _1029;
                                            float _1041 = 1.0 / _1030;
                                            _1086 = _1041;
                                            _1087 = _1040;
                                            _1088 = _1016 * sqrt(_1041);
                                            _1089 = _1015 * sqrt(_1040);
                                        }
                                        float3 _1090 = cross(_1089, _1088);
                                        float3 _1096;
                                        if (dot(_1014, _1090) < 0.0)
                                        {
                                            _1096 = _1090 * (-1.0);
                                        }
                                        else
                                        {
                                            _1096 = _1090;
                                        }
                                        float _1097 = dot(_1096, _1014);
                                        float _1099 = dot(_1089, _1014) / _1097;
                                        float _1101 = dot(_1088, _1014) / _1097;
                                        float _1102 = _1097 * _1097;
                                        float _1103 = _1087 * _1102;
                                        float _1104 = _1086 * _1102;
                                        float _1105 = _1103 * _1104;
                                        float _1107 = 1.0 + (_1099 * _1099);
                                        float _1108 = _1101 * _1101;
                                        float4 _1118 = float4(_1105, ((_1105 * (_1107 + _1108)) - _1103) - _1104, (1.0 - (_1103 * _1107)) - (_1104 * (1.0 + _1108)), 1.0);
                                        float2 _1120 = _1118.yz * float2(0.3333333432674407958984375);
                                        float _1122 = _1120.y;
                                        float _1123 = _1120.x;
                                        float _1124 = -_1122;
                                        float _1126 = (_1124 * _1122) + _1123;
                                        float _1127 = -_1123;
                                        float _1129 = (_1127 * _1122) + _1105;
                                        float _1132 = dot(float2(_1122, _1127), float4(_1118.x, _1120.x, _1120.y, _1118.w).xy);
                                        float _1142 = sqrt(dot(float2(4.0 * _1126, -_1129), float3(_1126, _1129, _1132).zy));
                                        float _1145 = precise::atan2(_1142, -((((-2.0) * _1122) * _1126) + _1129)) * 0.3333333432674407958984375;
                                        float _1148 = 2.0 * sqrt(-_1126);
                                        float _1150 = _1148 * cos(_1145);
                                        float _1153 = _1148 * cos(_1145 + 2.0943334102630615234375);
                                        float _1158 = (((_1150 + _1153) > (2.0 * _1122)) ? _1150 : _1153) - _1122;
                                        float _1159 = -_1105;
                                        float _1161 = 2.0 * _1123;
                                        float _1167 = precise::atan2(_1105 * _1142, -((_1159 * _1129) + (_1161 * _1132))) * 0.3333333432674407958984375;
                                        float _1170 = 2.0 * sqrt(-_1132);
                                        float _1172 = _1170 * cos(_1167);
                                        float _1175 = _1170 * cos(_1167 + 2.0943334102630615234375);
                                        float _1179 = (((_1172 + _1175) < _1161) ? _1172 : _1175) + _1123;
                                        float _1182 = ((-_1158) * _1179) - _1159;
                                        float _1190 = _1159 / _1179;
                                        float _1191 = ((_1123 * _1182) - (_1122 * (_1158 * _1159))) / ((_1124 * _1182) + (_1123 * _1179));
                                        float3 _1192 = float3(_1190, _1191, _1158);
                                        float3 _1207;
                                        if ((_1190 < _1191) && (_1190 < _1158))
                                        {
                                            _1207 = _1192.yxz;
                                        }
                                        else
                                        {
                                            float3 _1205;
                                            if ((_1158 < _1190) && (_1158 < _1191))
                                            {
                                                _1205 = _1192.xzy;
                                            }
                                            else
                                            {
                                                _1205 = _1192;
                                            }
                                            _1207 = _1205;
                                        }
                                        float _1222 = -_1207.y;
                                        float _1224 = sqrt(_1222 / _1207.z);
                                        float _1226 = sqrt(_1222 / _1207.x);
                                        float _1234 = (_1224 * _1226) * rsqrt((1.0 + (_1224 * _1224)) * (1.0 + (_1226 * _1226)));
                                        _1248 = float3(_1234 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1103 * _1099) / (_1103 - _1207.y), (_1104 * _1101) / (_1104 - _1207.y), 1.0) * transpose(float3x3(_1089, _1088, _1096))).z * 0.5) + 0.5, _1234) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1485;
                                    do
                                    {
                                        float3 _1251 = _1009 * _986;
                                        float3 _1252 = _1011 * _986;
                                        float3 _1253 = _1013 * _986;
                                        float _1255 = dot(cross(_1252, _1253), _1251);
                                        bool _1256 = _1255 < 9.9999999747524270787835121154785e-07;
                                        if (_960 && _1256)
                                        {
                                            _1485 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_945 && _1256) && (_1255 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1485 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1266 = dot(_1252, _1252);
                                        float _1267 = dot(_1253, _1253);
                                        float _1268 = dot(_1252, _1253);
                                        float _1270 = _1266 * _1267;
                                        float _1323;
                                        float _1324;
                                        float3 _1325;
                                        float3 _1326;
                                        if ((abs(_1268) / sqrt(_1270)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1283 = _1266 + _1267;
                                            float _1288 = 2.0 * sqrt(((-_1268) * _1268) + _1270);
                                            float _1291 = 0.5 * sqrt(_1283 - _1288);
                                            float _1294 = 0.5 * sqrt(_1283 + _1288);
                                            float _1295 = _1291 + _1294;
                                            float _1296 = _1291 - _1294;
                                            float _1297 = _1295 * _1295;
                                            float _1298 = _1296 * _1296;
                                            float3 _1317;
                                            float3 _1318;
                                            if (_1266 > _1267)
                                            {
                                                float3 _1310 = _1252 * _1268;
                                                _1317 = _1310 + (_1253 * (_1298 - _1266));
                                                _1318 = _1310 + (_1253 * (_1297 - _1266));
                                            }
                                            else
                                            {
                                                float3 _1303 = _1253 * _1268;
                                                _1317 = _1303 + (_1252 * (_1298 - _1267));
                                                _1318 = _1303 + (_1252 * (_1297 - _1267));
                                            }
                                            _1323 = 1.0 / _1298;
                                            _1324 = 1.0 / _1297;
                                            _1325 = fast::normalize(_1317);
                                            _1326 = fast::normalize(_1318);
                                        }
                                        else
                                        {
                                            float _1277 = 1.0 / _1266;
                                            float _1278 = 1.0 / _1267;
                                            _1323 = _1278;
                                            _1324 = _1277;
                                            _1325 = _1253 * sqrt(_1278);
                                            _1326 = _1252 * sqrt(_1277);
                                        }
                                        float3 _1327 = cross(_1326, _1325);
                                        float3 _1333;
                                        if (dot(_1251, _1327) < 0.0)
                                        {
                                            _1333 = _1327 * (-1.0);
                                        }
                                        else
                                        {
                                            _1333 = _1327;
                                        }
                                        float _1334 = dot(_1333, _1251);
                                        float _1336 = dot(_1326, _1251) / _1334;
                                        float _1338 = dot(_1325, _1251) / _1334;
                                        float _1339 = _1334 * _1334;
                                        float _1340 = _1324 * _1339;
                                        float _1341 = _1323 * _1339;
                                        float _1342 = _1340 * _1341;
                                        float _1344 = 1.0 + (_1336 * _1336);
                                        float _1345 = _1338 * _1338;
                                        float4 _1355 = float4(_1342, ((_1342 * (_1344 + _1345)) - _1340) - _1341, (1.0 - (_1340 * _1344)) - (_1341 * (1.0 + _1345)), 1.0);
                                        float2 _1357 = _1355.yz * float2(0.3333333432674407958984375);
                                        float _1359 = _1357.y;
                                        float _1360 = _1357.x;
                                        float _1361 = -_1359;
                                        float _1363 = (_1361 * _1359) + _1360;
                                        float _1364 = -_1360;
                                        float _1366 = (_1364 * _1359) + _1342;
                                        float _1369 = dot(float2(_1359, _1364), float4(_1355.x, _1357.x, _1357.y, _1355.w).xy);
                                        float _1379 = sqrt(dot(float2(4.0 * _1363, -_1366), float3(_1363, _1366, _1369).zy));
                                        float _1382 = precise::atan2(_1379, -((((-2.0) * _1359) * _1363) + _1366)) * 0.3333333432674407958984375;
                                        float _1385 = 2.0 * sqrt(-_1363);
                                        float _1387 = _1385 * cos(_1382);
                                        float _1390 = _1385 * cos(_1382 + 2.0943334102630615234375);
                                        float _1395 = (((_1387 + _1390) > (2.0 * _1359)) ? _1387 : _1390) - _1359;
                                        float _1396 = -_1342;
                                        float _1398 = 2.0 * _1360;
                                        float _1404 = precise::atan2(_1342 * _1379, -((_1396 * _1366) + (_1398 * _1369))) * 0.3333333432674407958984375;
                                        float _1407 = 2.0 * sqrt(-_1369);
                                        float _1409 = _1407 * cos(_1404);
                                        float _1412 = _1407 * cos(_1404 + 2.0943334102630615234375);
                                        float _1416 = (((_1409 + _1412) < _1398) ? _1409 : _1412) + _1360;
                                        float _1419 = ((-_1395) * _1416) - _1396;
                                        float _1427 = _1396 / _1416;
                                        float _1428 = ((_1360 * _1419) - (_1359 * (_1395 * _1396))) / ((_1361 * _1419) + (_1360 * _1416));
                                        float3 _1429 = float3(_1427, _1428, _1395);
                                        float3 _1444;
                                        if ((_1427 < _1428) && (_1427 < _1395))
                                        {
                                            _1444 = _1429.yxz;
                                        }
                                        else
                                        {
                                            float3 _1442;
                                            if ((_1395 < _1427) && (_1395 < _1428))
                                            {
                                                _1442 = _1429.xzy;
                                            }
                                            else
                                            {
                                                _1442 = _1429;
                                            }
                                            _1444 = _1442;
                                        }
                                        float _1459 = -_1444.y;
                                        float _1461 = sqrt(_1459 / _1444.z);
                                        float _1463 = sqrt(_1459 / _1444.x);
                                        float _1471 = (_1461 * _1463) * rsqrt((1.0 + (_1461 * _1461)) * (1.0 + (_1463 * _1463)));
                                        _1485 = float3(_1471 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1340 * _1336) / (_1340 - _1444.y), (_1341 * _1338) / (_1341 - _1444.y), 1.0) * transpose(float3x3(_1326, _1325, _1333))).z * 0.5) + 0.5, _1471) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1486 = _1248;
                                    _1487 = _1485;
                                }
                                else
                                {
                                    _1486 = float3(0.0);
                                    _1487 = float3(0.0);
                                }
                                _1798 = _1486;
                                _1799 = _1487;
                            }
                            _1808 = _1798;
                            _1809 = _1799 * (((_265 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _270), 0.0, 1.0)) * _979.x) + ((float3(1.0) - _265) * _979.y));
                            break;
                        } while(false);
                        _1810 = _1808;
                        _1811 = _1809;
                    }
                    else
                    {
                        float3 _872 = fast::normalize(_285 + _723);
                        float3 _875 = float3(_866);
                        float3 _876 = float3(fast::clamp(dot(_285, _872), 0.0, 1.0));
                        float3 _880 = _304 + (((_876 * 2.0) * _876) * _290);
                        float _881 = _880.x;
                        float3 _882 = float3(1.0) - _875;
                        float _883 = _882.x;
                        float3 _894;
                        _894.x = (_875 * ((mix(1.0, _881, (((_883 * _883) * _883) * _883) * _883) * mix(1.0, _881, _322)) * _303)).x;
                        float _896 = fast::clamp(dot(_270, _872), 0.0, 1.0);
                        float _900 = (((_896 * _331) - _896) * _896) + 1.0;
                        _1810 = _894;
                        _1811 = (mix(_265, _360, float3(powr(1.0 - fast::clamp(dot(_723, _872), 0.0, 1.0), 5.0))) * ((_331 / (_900 * _900)) * (0.5 / ((_866 * _345) + (_297 * sqrt(((((-_866) * _331) + _866) * _866) + _331)))))) * _866;
                    }
                    _1817 = _623 + (_1811 * _859);
                    _1818 = _625 + (_859 * _1810.x);
                }
                else
                {
                    _1817 = _623;
                    _1818 = _625;
                }
                _624 = _1817;
                _626 = _1818;
            }
            else
            {
                _624 = _623;
                _626 = _625;
            }
            _621 = _620;
            _628 = _627;
            int _1821;
            uint _1823;
            uint _1824;
            int _1820 = _629;
            for (;;)
            {
                if (_628 < 8u)
                {
                    _1821 = int(spvFindLSB(_621 & uint((_1820 < 31) ? (~((1 << ((_1820 + 1) & 31)) - 1)) : 0)));
                    if (_1821 >= 0)
                    {
                        _630 = _1821;
                        break;
                    }
                    _1824 = _628 + 1u;
                    _1823 = Fwd_TileLightMask.read(uint((_1824 + _390))).x;
                    _1820 = _1821;
                    _621 = _1823;
                    _628 = _1824;
                    continue;
                }
                else
                {
                    _630 = _1820;
                    break;
                }
            }
            _620 = _621;
            _623 = _624;
            _625 = _626;
            _627 = _628;
            _629 = _630;
            continue;
        }
        float3 _641 = ((_625 * (((PER_MATERIAL.MatDifColor.xyz * _255.xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(_265, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _623) + _213;
        float4 _642 = float4(_641.x, _641.y, _641.z, float4(0.0).w);
        _642.w = (PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * in.in_var_COLOR0.w;
        float _691 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1848;
        if (abs(_691) > 0.00999999977648258209228515625)
        {
            _1848 = (exp(_691 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _691;
        }
        else
        {
            _1848 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1849 = length(in.in_var_TEXCOORD3.xyz);
        float _1859 = fast::clamp((_1849 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1869 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1848 * (_1849 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1859 * (2.0 - _1859)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1873 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_171, _171, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1898 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1873 * (2.0 - _1873)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1849 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_391, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1869).xyz, _642.xyz, float3(fast::clamp(_1869, 0.0, 1.0)));
        _1900 = float4(_1898.x, _1898.y, _1898.z, _642.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1900;
    return out;
}

