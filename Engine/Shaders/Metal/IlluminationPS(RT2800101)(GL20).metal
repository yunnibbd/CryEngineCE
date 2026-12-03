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

constant float3 _168 = {};
constant float3 _169 = {};
constant float _170 = {};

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
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1895;
    do
    {
        float3 _185 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _187 = dot(_185, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _211;
        if (_187)
        {
            float4 _196 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _197 = _196.xyz;
            _211 = _185 * precise::max((_197 * powr(precise::max(dot(_197, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _196.w, float3(0.0)).xyz;
        }
        else
        {
            _211 = _185;
        }
        if (_187 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1895 = float4(_211.x, _211.y, _211.z, float4(0.0).w);
            break;
        }
        if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
        {
            discard_fragment();
        }
        float4 _241 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _242 = float3(_241.y, _241.x, _168.z);
        float2 _243 = _241.yx;
        _242.z = sqrt(fast::clamp(1.0 + dot(_243, -_243), 0.0, 1.0));
        float4 _256 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _258 = PER_MATERIAL.MatSpecColor.w * _256.x;
        float4 _264 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _271 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _242);
        float2 _276 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _281 = _276 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _284 = int(_281.x);
        int _285 = int(_281.y);
        int3 _287 = int4(_284, _285, 0, 0).xyz;
        float3 _298 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_287.xy), uint(_287.z), 0).x);
        float3 _300 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _302 = fast::clamp(dot(_271, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _304 = 1.0 - precise::min(_258, 1.0);
        float _305 = _304 * _304;
        float3 _307 = fast::normalize(_300 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _311 = abs(dot(_271, _300));
        float _312 = _311 + 9.9999997473787516355514526367188e-06;
        float3 _313 = float3(_302);
        float3 _315 = float3(fast::clamp(dot(_300, _307), 0.0, 1.0));
        float _318 = mix(1.0, 0.662251651287078857421875, _305);
        float3 _319 = float3(0.5 * _305);
        float3 _323 = _319 + (((_315 * 2.0) * _315) * _305);
        float _324 = _323.x;
        float3 _325 = float3(1.0) - _313;
        float _326 = _325.x;
        float3 _332 = float3(1.0) - precise::max(float3(_312), float3(0.100000001490116119384765625));
        float _333 = _332.x;
        float _337 = (((_333 * _333) * _333) * _333) * _333;
        float _343 = 1.0 - _258;
        float _344 = _343 * _343;
        float _345 = precise::max(_344, 0.001000000047497451305389404296875);
        float _346 = _345 * _345;
        float _348 = fast::clamp(dot(_271, _307), 0.0, 1.0);
        float _352 = (((_348 * _346) - _348) * _348) + 1.0;
        float _360 = sqrt((((((-9.9999997473787516355514526367188e-06) - _311) * _346) + _312) * _312) + _346);
        float3 _375 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _389 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _391 = _389.x;
        uint _402 = ((uint(_276.y * float(_389.y)) * _391) + uint(_276.x * float(_391))) * 8u;
        float3 _403 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _404 = -_403;
        float _406 = 6.0 - (_258 * 6.0);
        float _408 = fast::clamp(dot(_404, _271), 0.0, 1.0);
        float4 _412 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_408, _258), level(0.0));
        float3 _415 = mix(_412.xxx, _412.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _418 = Fwd_RandomRotations.read(uint2(uint2(_281)), 0u);
        float _419 = _418.w;
        float _421 = fast::clamp(1.0 - _419, 0.0, 1.0);
        float _424 = fast::clamp(1.0 - (_419 * 1.5), 0.0, 1.0);
        float _425 = _421 * _421;
        float _427 = precise::max(_424 * _424, 0.300000011920928955078125);
        float _432 = fast::clamp((powr(_408 + _427, _258) - 1.0) + _427, 0.0, 1.0);
        float3 _436;
        float3 _439;
        _436 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _375, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _307), 0.0, 1.0), 5.0))) * ((_346 / (_352 * _352)) * (0.5 / ((_302 * _360) + (_312 * sqrt(((((-_302) * _346) + _302) * _302) + _346)))))) * _302) * _298;
        _439 = _298 * (_313 * ((mix(1.0, _324, (((_326 * _326) * _326) * _326) * _326) * mix(1.0, _324, _337)) * _318)).x;
        float3 _437;
        float3 _440;
        float _442;
        int _444;
        uint _446;
        uint _448;
        int _451;
        float _441 = 0.0;
        int _443 = -1;
        uint _445 = Fwd_TileLightMask._m0[_402];
        uint _447 = 0u;
        for (;;)
        {
            _451 = _443;
            _446 = _445;
            _448 = _447;
            int _452;
            uint _454;
            uint _455;
            for (;;)
            {
                if (_448 < 8u)
                {
                    _452 = int(spvFindLSB(_446 & uint((_451 < 31) ? (~((1 << ((_451 + 1) & 31)) - 1)) : 0)));
                    if (_452 >= 0)
                    {
                        _444 = _452;
                        break;
                    }
                    _455 = _448 + 1u;
                    _454 = Fwd_TileLightMask._m0[_455 + _402];
                    _451 = _452;
                    _446 = _454;
                    _448 = _455;
                    continue;
                }
                else
                {
                    _444 = _451;
                    break;
                }
            }
            uint _476 = uint(_444) + (_448 * 32u);
            int _479 = int(Fwd_TiledLightsShadeInfo._m0[_476].lightType);
            if ((_444 < 0) || (_479 > 4))
            {
                break;
            }
            if (((_479 == 1) && (_441 < 1.0)) && true)
            {
                float3 _502 = Fwd_TiledLightsShadeInfo._m0[_476].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _506 = dot(Fwd_TiledLightsShadeInfo._m0[_476].projectorMatrix[0u].xyz, _502);
                float _510 = dot(Fwd_TiledLightsShadeInfo._m0[_476].projectorMatrix[1u].xyz, _502);
                float _514 = dot(Fwd_TiledLightsShadeInfo._m0[_476].projectorMatrix[2u].xyz, _502);
                float3 _515 = float3(_506, _510, _514);
                float3 _626;
                float3 _627;
                float _628;
                if (((abs(_506) < 1.0) && (abs(_510) < 1.0)) && (abs(_514) < 1.0))
                {
                    float3 _526 = _515 * _515;
                    float3 _527 = _526.yzx;
                    float3 _528 = _526.zxy;
                    float3 _541 = (_515 * sqrt((float3(1.0) - ((_527 + _528) * 0.5)) + ((_527 * _528) * 0.3333333432674407958984375))) * 1.0;
                    float _547 = fast::clamp(fast::clamp(1.0 + dot(_541, -_541), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_476].attenuationParams)[1], 0.0, 1.0);
                    float _563 = (1.0 - _441) * (((_547 * _547) * (3.0 - (2.0 * _547))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_476].attenuationParams)[0]);
                    float _565 = float(Fwd_TiledLightsShadeInfo._m0[_476].resIndex & 65535u);
                    float4 _569 = float4(_271, _565);
                    float3 _579 = Fwd_TiledLightsShadeInfo._m0[_476].color.xyz * _563;
                    float3 _590 = fast::normalize(reflect(_403, _271));
                    float3 _596 = select((_502 + Fwd_TiledLightsShadeInfo._m0[_476].shadowMatrix[0u].xyz) / _590, (_502 + Fwd_TiledLightsShadeInfo._m0[_476].shadowMatrix[1u].xyz) / _590, _590 > float3(0.0));
                    float4 _609 = float4((-_502) + (_590 * precise::min(precise::min(_596.x, _596.y), _596.z)), _565);
                    float4 _613 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _609.xyz, uint(rint(_609.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_476].resIndex >> 24u) & 255u), _406)));
                    _626 = _436 + ((((float3(_613.xyz) * _415).xyz * _579) * _432) * Fwd_TiledLightsShadeInfo._m0[_476].color.w);
                    _627 = _439 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _569.xyz, uint(rint(_569.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_476].resIndex >> 16u) & 255u))).xyz).xyz * _579) * _425);
                    _628 = _441 + _563;
                }
                else
                {
                    _626 = _436;
                    _627 = _439;
                    _628 = _441;
                }
                _437 = _626;
                _440 = _627;
                _442 = _628;
            }
            else
            {
                _437 = _436;
                _440 = _439;
                _442 = _441;
            }
            _436 = _437;
            _439 = _440;
            _441 = _442;
            _443 = _444;
            _445 = _446;
            _447 = _448;
            continue;
        }
        float3 _632;
        float3 _634;
        _632 = _436;
        _634 = _439;
        uint _630;
        float3 _633;
        float3 _635;
        uint _637;
        int _639;
        uint _629 = _446;
        uint _636 = _448;
        int _638 = _444;
        for (;;)
        {
            if (_638 < 0)
            {
                break;
            }
            uint _699 = uint(_638) + (_636 * 32u);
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
                float3 _1813;
                float3 _1814;
                if (!_839)
                {
                    float _854;
                    if (_838)
                    {
                        uint3 _849 = uint3(int3(_284, _285, int(Fwd_TiledLightsShadeInfo._m0[_699].shadowMaskIndex)));
                        _854 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_849.xy), uint(_849.z), 0u)).x;
                    }
                    else
                    {
                        _854 = 1.0;
                    }
                    float3 _855 = _837 * _854;
                    float _862 = fast::clamp(dot(_271, _723), 0.0, 1.0);
                    float3 _1806;
                    float3 _1807;
                    if (_702 == 8)
                    {
                        float _918 = float(Fwd_TiledLightsShadeInfo._m0[_699].resIndex & 65535u);
                        float3 _1804;
                        float3 _1805;
                        do
                        {
                            float3 _925 = float3(Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].z);
                            float3 _929 = float3(Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[1].z);
                            float3 _933 = float3(Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[2].z);
                            float3 _937 = float3(Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[3].z);
                            uint _939 = uint(Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].w);
                            bool _941 = Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[1].w != 0.0;
                            bool _943 = Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[2].w != 0.0;
                            float3 _953 = _925 - in.in_var_TEXCOORD3.xyz;
                            bool _955 = dot(_953, cross(_929 - _925, _937 - _925)) < 0.0;
                            bool _956 = !_941;
                            if (_955 && _956)
                            {
                                _1804 = float3(0.0);
                                _1805 = float3(0.0);
                                break;
                            }
                            float _962 = fast::clamp(dot(_271, _404), 0.0, 1.0);
                            float2 _967 = (float2(precise::max(_344, 0.0199999995529651641845703125), sqrt(1.0 - _962)) * 0.984375) + float2(0.0078125);
                            float4 _971 = LTCTex_1.sample(SampStateTrilinearClamp, _967, level(0.0));
                            float4 _975 = LTCTex_2.sample(SampStateTrilinearClamp, _967, level(0.0));
                            float3x3 _982 = float3x3(float3(_971.x, 0.0, _971.z), float3(0.0, 1.0, 0.0), float3(_971.y, 0.0, _971.w));
                            float3 _985 = fast::normalize(_404 - (_271 * _962));
                            float3 _986 = cross(_271, _985);
                            float3 _1794;
                            float3 _1795;
                            if (_939 == 1u)
                            {
                                float3x3 _1484 = float3x3(_985, _986, _271);
                                float3x3 _1485 = _1484 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1486 = _953 * _1485;
                                float3 _1487 = _929 - in.in_var_TEXCOORD3.xyz;
                                float3 _1488 = _1487 * _1485;
                                float3 _1489 = _933 - in.in_var_TEXCOORD3.xyz;
                                float3 _1491 = _937 - in.in_var_TEXCOORD3.xyz;
                                float3 _1492 = _1491 * _1485;
                                float3 _1535;
                                if (_943)
                                {
                                    float3 _1495 = _1488 - _1486;
                                    float3 _1496 = _1492 - _1486;
                                    float3 _1497 = cross(_1495, _1496);
                                    float _1498 = dot(_1497, _1497);
                                    float _1499 = dot(_1497, _1486);
                                    float3 _1503 = ((_1497 * _1499) / float3(_1498)) - _1486;
                                    float _1504 = dot(_1495, _1496);
                                    float _1506 = 1.0 / dot(_1495, _1495);
                                    float3 _1509 = _1496 - ((_1495 * _1504) * _1506);
                                    float _1512 = dot(_1509, _1503) / dot(_1509, _1509);
                                    float3 _1527 = float3(float2(0.125) + (float2((dot(_1495, _1503) * _1506) - ((_1504 * _1506) * _1512), _1512) * 0.75), _918);
                                    _1535 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1527.xy, uint(rint(_1527.z)), level(log(2048.0 * (abs(_1499) / powr(_1498, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1535 = float3(1.0);
                                }
                                float3 _1536 = fast::normalize(_1486);
                                float3 _1537 = fast::normalize(_1488);
                                float3 _1538 = fast::normalize(_1489 * _1485);
                                float3 _1539 = fast::normalize(_1492);
                                float _1540 = dot(_1536, _1537);
                                float _1541 = abs(_1540);
                                float _1549 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1541)) * _1541)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1541) * _1541));
                                float _1560 = dot(_1537, _1538);
                                float _1561 = abs(_1560);
                                float _1569 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1561)) * _1561)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1561) * _1561));
                                float _1581 = dot(_1538, _1539);
                                float _1582 = abs(_1581);
                                float _1590 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1582)) * _1582)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1582) * _1582));
                                float _1602 = dot(_1539, _1536);
                                float _1603 = abs(_1602);
                                float _1611 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1603)) * _1603)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1603) * _1603));
                                float3 _1622 = (((cross(_1536, _1537) * ((_1540 > 0.0) ? _1549 : ((0.5 * rsqrt(precise::max(1.0 - (_1540 * _1540), 1.0000000116860974230803549289703e-07))) - _1549))) + (cross(_1537, _1538) * ((_1560 > 0.0) ? _1569 : ((0.5 * rsqrt(precise::max(1.0 - (_1560 * _1560), 1.0000000116860974230803549289703e-07))) - _1569)))) + (cross(_1538, _1539) * ((_1581 > 0.0) ? _1590 : ((0.5 * rsqrt(precise::max(1.0 - (_1581 * _1581), 1.0000000116860974230803549289703e-07))) - _1590)))) + (cross(_1539, _1536) * ((_1602 > 0.0) ? _1611 : ((0.5 * rsqrt(precise::max(1.0 - (_1602 * _1602), 1.0000000116860974230803549289703e-07))) - _1611)));
                                float _1623 = length(_1622);
                                float3x3 _1641 = _1484 * _982;
                                float3 _1642 = _953 * _1641;
                                float3 _1643 = _1487 * _1641;
                                float3 _1645 = _1491 * _1641;
                                float3 _1688;
                                if (_943)
                                {
                                    float3 _1648 = _1643 - _1642;
                                    float3 _1649 = _1645 - _1642;
                                    float3 _1650 = cross(_1648, _1649);
                                    float _1651 = dot(_1650, _1650);
                                    float _1652 = dot(_1650, _1642);
                                    float3 _1656 = ((_1650 * _1652) / float3(_1651)) - _1642;
                                    float _1657 = dot(_1648, _1649);
                                    float _1659 = 1.0 / dot(_1648, _1648);
                                    float3 _1662 = _1649 - ((_1648 * _1657) * _1659);
                                    float _1665 = dot(_1662, _1656) / dot(_1662, _1662);
                                    float3 _1680 = float3(float2(0.125) + (float2((dot(_1648, _1656) * _1659) - ((_1657 * _1659) * _1665), _1665) * 0.75), _918);
                                    _1688 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1680.xy, uint(rint(_1680.z)), level(log(2048.0 * (abs(_1652) / powr(_1651, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1688 = float3(1.0);
                                }
                                float3 _1689 = fast::normalize(_1642);
                                float3 _1690 = fast::normalize(_1643);
                                float3 _1691 = fast::normalize(_1489 * _1641);
                                float3 _1692 = fast::normalize(_1645);
                                float _1693 = dot(_1689, _1690);
                                float _1694 = abs(_1693);
                                float _1702 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1694)) * _1694)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1694) * _1694));
                                float _1713 = dot(_1690, _1691);
                                float _1714 = abs(_1713);
                                float _1722 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1714)) * _1714)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1714) * _1714));
                                float _1734 = dot(_1691, _1692);
                                float _1735 = abs(_1734);
                                float _1743 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1735)) * _1735)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1735) * _1735));
                                float _1755 = dot(_1692, _1689);
                                float _1756 = abs(_1755);
                                float _1764 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1756)) * _1756)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1756) * _1756));
                                float3 _1775 = (((cross(_1689, _1690) * ((_1693 > 0.0) ? _1702 : ((0.5 * rsqrt(precise::max(1.0 - (_1693 * _1693), 1.0000000116860974230803549289703e-07))) - _1702))) + (cross(_1690, _1691) * ((_1713 > 0.0) ? _1722 : ((0.5 * rsqrt(precise::max(1.0 - (_1713 * _1713), 1.0000000116860974230803549289703e-07))) - _1722)))) + (cross(_1691, _1692) * ((_1734 > 0.0) ? _1743 : ((0.5 * rsqrt(precise::max(1.0 - (_1734 * _1734), 1.0000000116860974230803549289703e-07))) - _1743)))) + (cross(_1692, _1689) * ((_1755 > 0.0) ? _1764 : ((0.5 * rsqrt(precise::max(1.0 - (_1755 * _1755), 1.0000000116860974230803549289703e-07))) - _1764)));
                                float _1776 = length(_1775);
                                float _1777 = _1775.z;
                                _1794 = float3(_1623 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_955 ? (-_1622.z) : _1622.z) / _1623) * 0.5) + 0.5, _1623) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1535;
                                _1795 = float3(_1776 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_955 ? (-_1777) : _1777) / _1776) * 0.5) + 0.5, _1776) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1688;
                            }
                            else
                            {
                                float3 _1482;
                                float3 _1483;
                                if (_939 == 2u)
                                {
                                    float3 _1005;
                                    float3 _1007;
                                    float3 _1009;
                                    float3 _1244;
                                    do
                                    {
                                        float3x3 _998 = float3x3(_985, _986, _271);
                                        float3 _999 = _953 * _998;
                                        float3 _1001 = (_929 - in.in_var_TEXCOORD3.xyz) * _998;
                                        float3 _1003 = (_933 - in.in_var_TEXCOORD3.xyz) * _998;
                                        _1005 = (_999 + _1003) * 0.5;
                                        _1007 = (_1001 - _1003) * 0.5;
                                        _1009 = (_1001 - _999) * 0.5;
                                        float3 _1010 = _1005 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1011 = _1007 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1012 = _1009 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1014 = dot(cross(_1011, _1012), _1010);
                                        bool _1015 = _1014 < 9.9999999747524270787835121154785e-07;
                                        if (_956 && _1015)
                                        {
                                            _1244 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_941 && _1015) && (_1014 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1244 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1025 = dot(_1011, _1011);
                                        float _1026 = dot(_1012, _1012);
                                        float _1027 = dot(_1011, _1012);
                                        float _1029 = _1025 * _1026;
                                        float _1082;
                                        float _1083;
                                        float3 _1084;
                                        float3 _1085;
                                        if ((abs(_1027) / sqrt(_1029)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1042 = _1025 + _1026;
                                            float _1047 = 2.0 * sqrt(((-_1027) * _1027) + _1029);
                                            float _1050 = 0.5 * sqrt(_1042 - _1047);
                                            float _1053 = 0.5 * sqrt(_1042 + _1047);
                                            float _1054 = _1050 + _1053;
                                            float _1055 = _1050 - _1053;
                                            float _1056 = _1054 * _1054;
                                            float _1057 = _1055 * _1055;
                                            float3 _1076;
                                            float3 _1077;
                                            if (_1025 > _1026)
                                            {
                                                float3 _1069 = _1011 * _1027;
                                                _1076 = _1069 + (_1012 * (_1057 - _1025));
                                                _1077 = _1069 + (_1012 * (_1056 - _1025));
                                            }
                                            else
                                            {
                                                float3 _1062 = _1012 * _1027;
                                                _1076 = _1062 + (_1011 * (_1057 - _1026));
                                                _1077 = _1062 + (_1011 * (_1056 - _1026));
                                            }
                                            _1082 = 1.0 / _1057;
                                            _1083 = 1.0 / _1056;
                                            _1084 = fast::normalize(_1076);
                                            _1085 = fast::normalize(_1077);
                                        }
                                        else
                                        {
                                            float _1036 = 1.0 / _1025;
                                            float _1037 = 1.0 / _1026;
                                            _1082 = _1037;
                                            _1083 = _1036;
                                            _1084 = _1012 * sqrt(_1037);
                                            _1085 = _1011 * sqrt(_1036);
                                        }
                                        float3 _1086 = cross(_1085, _1084);
                                        float3 _1092;
                                        if (dot(_1010, _1086) < 0.0)
                                        {
                                            _1092 = _1086 * (-1.0);
                                        }
                                        else
                                        {
                                            _1092 = _1086;
                                        }
                                        float _1093 = dot(_1092, _1010);
                                        float _1095 = dot(_1085, _1010) / _1093;
                                        float _1097 = dot(_1084, _1010) / _1093;
                                        float _1098 = _1093 * _1093;
                                        float _1099 = _1083 * _1098;
                                        float _1100 = _1082 * _1098;
                                        float _1101 = _1099 * _1100;
                                        float _1103 = 1.0 + (_1095 * _1095);
                                        float _1104 = _1097 * _1097;
                                        float4 _1114 = float4(_1101, ((_1101 * (_1103 + _1104)) - _1099) - _1100, (1.0 - (_1099 * _1103)) - (_1100 * (1.0 + _1104)), 1.0);
                                        float2 _1116 = _1114.yz * float2(0.3333333432674407958984375);
                                        float _1118 = _1116.y;
                                        float _1119 = _1116.x;
                                        float _1120 = -_1118;
                                        float _1122 = (_1120 * _1118) + _1119;
                                        float _1123 = -_1119;
                                        float _1125 = (_1123 * _1118) + _1101;
                                        float _1128 = dot(float2(_1118, _1123), float4(_1114.x, _1116.x, _1116.y, _1114.w).xy);
                                        float _1138 = sqrt(dot(float2(4.0 * _1122, -_1125), float3(_1122, _1125, _1128).zy));
                                        float _1141 = precise::atan2(_1138, -((((-2.0) * _1118) * _1122) + _1125)) * 0.3333333432674407958984375;
                                        float _1144 = 2.0 * sqrt(-_1122);
                                        float _1146 = _1144 * cos(_1141);
                                        float _1149 = _1144 * cos(_1141 + 2.0943334102630615234375);
                                        float _1154 = (((_1146 + _1149) > (2.0 * _1118)) ? _1146 : _1149) - _1118;
                                        float _1155 = -_1101;
                                        float _1157 = 2.0 * _1119;
                                        float _1163 = precise::atan2(_1101 * _1138, -((_1155 * _1125) + (_1157 * _1128))) * 0.3333333432674407958984375;
                                        float _1166 = 2.0 * sqrt(-_1128);
                                        float _1168 = _1166 * cos(_1163);
                                        float _1171 = _1166 * cos(_1163 + 2.0943334102630615234375);
                                        float _1175 = (((_1168 + _1171) < _1157) ? _1168 : _1171) + _1119;
                                        float _1178 = ((-_1154) * _1175) - _1155;
                                        float _1186 = _1155 / _1175;
                                        float _1187 = ((_1119 * _1178) - (_1118 * (_1154 * _1155))) / ((_1120 * _1178) + (_1119 * _1175));
                                        float3 _1188 = float3(_1186, _1187, _1154);
                                        float3 _1203;
                                        if ((_1186 < _1187) && (_1186 < _1154))
                                        {
                                            _1203 = _1188.yxz;
                                        }
                                        else
                                        {
                                            float3 _1201;
                                            if ((_1154 < _1186) && (_1154 < _1187))
                                            {
                                                _1201 = _1188.xzy;
                                            }
                                            else
                                            {
                                                _1201 = _1188;
                                            }
                                            _1203 = _1201;
                                        }
                                        float _1218 = -_1203.y;
                                        float _1220 = sqrt(_1218 / _1203.z);
                                        float _1222 = sqrt(_1218 / _1203.x);
                                        float _1230 = (_1220 * _1222) * rsqrt((1.0 + (_1220 * _1220)) * (1.0 + (_1222 * _1222)));
                                        _1244 = float3(_1230 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1099 * _1095) / (_1099 - _1203.y), (_1100 * _1097) / (_1100 - _1203.y), 1.0) * transpose(float3x3(_1085, _1084, _1092))).z * 0.5) + 0.5, _1230) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1481;
                                    do
                                    {
                                        float3 _1247 = _1005 * _982;
                                        float3 _1248 = _1007 * _982;
                                        float3 _1249 = _1009 * _982;
                                        float _1251 = dot(cross(_1248, _1249), _1247);
                                        bool _1252 = _1251 < 9.9999999747524270787835121154785e-07;
                                        if (_956 && _1252)
                                        {
                                            _1481 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_941 && _1252) && (_1251 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1481 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1262 = dot(_1248, _1248);
                                        float _1263 = dot(_1249, _1249);
                                        float _1264 = dot(_1248, _1249);
                                        float _1266 = _1262 * _1263;
                                        float _1319;
                                        float _1320;
                                        float3 _1321;
                                        float3 _1322;
                                        if ((abs(_1264) / sqrt(_1266)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1279 = _1262 + _1263;
                                            float _1284 = 2.0 * sqrt(((-_1264) * _1264) + _1266);
                                            float _1287 = 0.5 * sqrt(_1279 - _1284);
                                            float _1290 = 0.5 * sqrt(_1279 + _1284);
                                            float _1291 = _1287 + _1290;
                                            float _1292 = _1287 - _1290;
                                            float _1293 = _1291 * _1291;
                                            float _1294 = _1292 * _1292;
                                            float3 _1313;
                                            float3 _1314;
                                            if (_1262 > _1263)
                                            {
                                                float3 _1306 = _1248 * _1264;
                                                _1313 = _1306 + (_1249 * (_1294 - _1262));
                                                _1314 = _1306 + (_1249 * (_1293 - _1262));
                                            }
                                            else
                                            {
                                                float3 _1299 = _1249 * _1264;
                                                _1313 = _1299 + (_1248 * (_1294 - _1263));
                                                _1314 = _1299 + (_1248 * (_1293 - _1263));
                                            }
                                            _1319 = 1.0 / _1294;
                                            _1320 = 1.0 / _1293;
                                            _1321 = fast::normalize(_1313);
                                            _1322 = fast::normalize(_1314);
                                        }
                                        else
                                        {
                                            float _1273 = 1.0 / _1262;
                                            float _1274 = 1.0 / _1263;
                                            _1319 = _1274;
                                            _1320 = _1273;
                                            _1321 = _1249 * sqrt(_1274);
                                            _1322 = _1248 * sqrt(_1273);
                                        }
                                        float3 _1323 = cross(_1322, _1321);
                                        float3 _1329;
                                        if (dot(_1247, _1323) < 0.0)
                                        {
                                            _1329 = _1323 * (-1.0);
                                        }
                                        else
                                        {
                                            _1329 = _1323;
                                        }
                                        float _1330 = dot(_1329, _1247);
                                        float _1332 = dot(_1322, _1247) / _1330;
                                        float _1334 = dot(_1321, _1247) / _1330;
                                        float _1335 = _1330 * _1330;
                                        float _1336 = _1320 * _1335;
                                        float _1337 = _1319 * _1335;
                                        float _1338 = _1336 * _1337;
                                        float _1340 = 1.0 + (_1332 * _1332);
                                        float _1341 = _1334 * _1334;
                                        float4 _1351 = float4(_1338, ((_1338 * (_1340 + _1341)) - _1336) - _1337, (1.0 - (_1336 * _1340)) - (_1337 * (1.0 + _1341)), 1.0);
                                        float2 _1353 = _1351.yz * float2(0.3333333432674407958984375);
                                        float _1355 = _1353.y;
                                        float _1356 = _1353.x;
                                        float _1357 = -_1355;
                                        float _1359 = (_1357 * _1355) + _1356;
                                        float _1360 = -_1356;
                                        float _1362 = (_1360 * _1355) + _1338;
                                        float _1365 = dot(float2(_1355, _1360), float4(_1351.x, _1353.x, _1353.y, _1351.w).xy);
                                        float _1375 = sqrt(dot(float2(4.0 * _1359, -_1362), float3(_1359, _1362, _1365).zy));
                                        float _1378 = precise::atan2(_1375, -((((-2.0) * _1355) * _1359) + _1362)) * 0.3333333432674407958984375;
                                        float _1381 = 2.0 * sqrt(-_1359);
                                        float _1383 = _1381 * cos(_1378);
                                        float _1386 = _1381 * cos(_1378 + 2.0943334102630615234375);
                                        float _1391 = (((_1383 + _1386) > (2.0 * _1355)) ? _1383 : _1386) - _1355;
                                        float _1392 = -_1338;
                                        float _1394 = 2.0 * _1356;
                                        float _1400 = precise::atan2(_1338 * _1375, -((_1392 * _1362) + (_1394 * _1365))) * 0.3333333432674407958984375;
                                        float _1403 = 2.0 * sqrt(-_1365);
                                        float _1405 = _1403 * cos(_1400);
                                        float _1408 = _1403 * cos(_1400 + 2.0943334102630615234375);
                                        float _1412 = (((_1405 + _1408) < _1394) ? _1405 : _1408) + _1356;
                                        float _1415 = ((-_1391) * _1412) - _1392;
                                        float _1423 = _1392 / _1412;
                                        float _1424 = ((_1356 * _1415) - (_1355 * (_1391 * _1392))) / ((_1357 * _1415) + (_1356 * _1412));
                                        float3 _1425 = float3(_1423, _1424, _1391);
                                        float3 _1440;
                                        if ((_1423 < _1424) && (_1423 < _1391))
                                        {
                                            _1440 = _1425.yxz;
                                        }
                                        else
                                        {
                                            float3 _1438;
                                            if ((_1391 < _1423) && (_1391 < _1424))
                                            {
                                                _1438 = _1425.xzy;
                                            }
                                            else
                                            {
                                                _1438 = _1425;
                                            }
                                            _1440 = _1438;
                                        }
                                        float _1455 = -_1440.y;
                                        float _1457 = sqrt(_1455 / _1440.z);
                                        float _1459 = sqrt(_1455 / _1440.x);
                                        float _1467 = (_1457 * _1459) * rsqrt((1.0 + (_1457 * _1457)) * (1.0 + (_1459 * _1459)));
                                        _1481 = float3(_1467 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1336 * _1332) / (_1336 - _1440.y), (_1337 * _1334) / (_1337 - _1440.y), 1.0) * transpose(float3x3(_1322, _1321, _1329))).z * 0.5) + 0.5, _1467) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1482 = _1244;
                                    _1483 = _1481;
                                }
                                else
                                {
                                    _1482 = float3(0.0);
                                    _1483 = float3(0.0);
                                }
                                _1794 = _1482;
                                _1795 = _1483;
                            }
                            _1804 = _1794;
                            _1805 = _1795 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_699].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _271), 0.0, 1.0)) * _975.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _975.y));
                            break;
                        } while(false);
                        _1806 = _1804;
                        _1807 = _1805;
                    }
                    else
                    {
                        float3 _868 = fast::normalize(_300 + _723);
                        float3 _871 = float3(_862);
                        float3 _872 = float3(fast::clamp(dot(_300, _868), 0.0, 1.0));
                        float3 _876 = _319 + (((_872 * 2.0) * _872) * _305);
                        float _877 = _876.x;
                        float3 _878 = float3(1.0) - _871;
                        float _879 = _878.x;
                        float3 _890;
                        _890.x = (_871 * ((mix(1.0, _877, (((_879 * _879) * _879) * _879) * _879) * mix(1.0, _877, _337)) * _318)).x;
                        float _892 = fast::clamp(dot(_271, _868), 0.0, 1.0);
                        float _896 = (((_892 * _346) - _892) * _892) + 1.0;
                        _1806 = _890;
                        _1807 = (mix(PER_MATERIAL.MatSpecColor.xyz, _375, float3(powr(1.0 - fast::clamp(dot(_723, _868), 0.0, 1.0), 5.0))) * ((_346 / (_896 * _896)) * (0.5 / ((_862 * _360) + (_312 * sqrt(((((-_862) * _346) + _862) * _862) + _346)))))) * _862;
                    }
                    _1813 = _632 + (_1807 * _855);
                    _1814 = _634 + (_855 * _1806.x);
                }
                else
                {
                    _1813 = _632;
                    _1814 = _634;
                }
                _633 = _1813;
                _635 = _1814;
            }
            else
            {
                _633 = _632;
                _635 = _634;
            }
            _630 = _629;
            _637 = _636;
            int _1817;
            uint _1819;
            uint _1820;
            int _1816 = _638;
            for (;;)
            {
                if (_637 < 8u)
                {
                    _1817 = int(spvFindLSB(_630 & uint((_1816 < 31) ? (~((1 << ((_1816 + 1) & 31)) - 1)) : 0)));
                    if (_1817 >= 0)
                    {
                        _639 = _1817;
                        break;
                    }
                    _1820 = _637 + 1u;
                    _1819 = Fwd_TileLightMask._m0[_1820 + _402];
                    _1816 = _1817;
                    _630 = _1819;
                    _637 = _1820;
                    continue;
                }
                else
                {
                    _639 = _1816;
                    break;
                }
            }
            _629 = _630;
            _632 = _633;
            _634 = _635;
            _636 = _637;
            _638 = _639;
            continue;
        }
        float3 _650 = ((_634 * ((PER_MATERIAL.MatDifColor.xyz * _264.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _632) + _211;
        float4 _651 = float4(_650.x, _650.y, _650.z, float4(0.0).w);
        _651.w = 1.0;
        float _691 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1843;
        if (abs(_691) > 0.00999999977648258209228515625)
        {
            _1843 = (exp(_691 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _691;
        }
        else
        {
            _1843 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1844 = length(in.in_var_TEXCOORD3.xyz);
        float _1854 = fast::clamp((_1844 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1864 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1843 * (_1844 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1854 * (2.0 - _1854)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1868 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_170, _170, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1893 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1868 * (2.0 - _1868)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1844 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_403, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1864).xyz, _651.xyz, float3(fast::clamp(_1864, 0.0, 1.0)));
        _1895 = float4(_1893.x, _1893.y, _1893.z, _651.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1895;
    return out;
}

