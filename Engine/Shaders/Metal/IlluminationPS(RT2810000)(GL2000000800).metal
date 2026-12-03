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
    char _m6_pad[80];
    float4 _0_1_2DecalFalloff_3DecalAlphaMult;
    float4 _0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity;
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

constant float3 _158 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texture2d<float> LTCTex_1 [[texture(5)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(6)]], texture2d_array<float> Fwd_SpotTexArray [[texture(7)]], texture2d<float> Fwd_RandomRotations [[texture(8)]], texture2d<float> DecalOpacityTex [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1786;
    do
    {
        float3 _174 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _176 = dot(_174, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _200;
        if (_176)
        {
            float4 _185 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _186 = _185.xyz;
            _200 = _174 * precise::max((_186 * powr(precise::max(dot(_186, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _185.w, float3(0.0)).xyz;
        }
        else
        {
            _200 = _174;
        }
        if (_176 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1786 = float4(_200.x, _200.y, _200.z, float4(0.0).w);
            break;
        }
        float4 _222 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _224 = PER_MATERIAL.MatSpecColor.w * _222.x;
        float4 _230 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _238 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
        float2 _243 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _248 = _243 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _251 = int(_248.x);
        int _252 = int(_248.y);
        int3 _254 = int4(_251, _252, 0, 0).xyz;
        float3 _265 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_254.xy), uint(_254.z), 0).x);
        float3 _267 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _269 = fast::clamp(dot(_238, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _271 = 1.0 - precise::min(_224, 1.0);
        float _272 = _271 * _271;
        float3 _274 = fast::normalize(_267 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _278 = abs(dot(_238, _267));
        float _279 = _278 + 9.9999997473787516355514526367188e-06;
        float3 _280 = float3(_269);
        float3 _282 = float3(fast::clamp(dot(_267, _274), 0.0, 1.0));
        float _285 = mix(1.0, 0.662251651287078857421875, _272);
        float3 _286 = float3(0.5 * _272);
        float3 _290 = _286 + (((_282 * 2.0) * _282) * _272);
        float _291 = _290.x;
        float3 _292 = float3(1.0) - _280;
        float _293 = _292.x;
        float3 _299 = float3(1.0) - precise::max(float3(_279), float3(0.100000001490116119384765625));
        float _300 = _299.x;
        float _304 = (((_300 * _300) * _300) * _300) * _300;
        float _310 = 1.0 - _224;
        float _311 = _310 * _310;
        float _312 = precise::max(_311, 0.001000000047497451305389404296875);
        float _313 = _312 * _312;
        float _315 = fast::clamp(dot(_238, _274), 0.0, 1.0);
        float _319 = (((_315 * _313) - _315) * _315) + 1.0;
        float _327 = sqrt((((((-9.9999997473787516355514526367188e-06) - _278) * _313) + _279) * _279) + _313);
        float3 _342 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _356 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _358 = _356.x;
        uint _369 = ((uint(_243.y * float(_356.y)) * _358) + uint(_243.x * float(_358))) * 8u;
        float3 _370 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _371 = -_370;
        float _373 = 6.0 - (_224 * 6.0);
        float _375 = fast::clamp(dot(_371, _238), 0.0, 1.0);
        float4 _379 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_375, _224), level(0.0));
        float3 _382 = mix(_379.xxx, _379.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _385 = Fwd_RandomRotations.read(uint2(uint2(_248)), 0u);
        float _386 = _385.w;
        float _388 = fast::clamp(1.0 - _386, 0.0, 1.0);
        float _391 = fast::clamp(1.0 - (_386 * 1.5), 0.0, 1.0);
        float _392 = _388 * _388;
        float _394 = precise::max(_391 * _391, 0.300000011920928955078125);
        float _399 = fast::clamp((powr(_375 + _394, _224) - 1.0) + _394, 0.0, 1.0);
        float3 _403;
        float3 _406;
        _403 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _342, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _274), 0.0, 1.0), 5.0))) * ((_313 / (_319 * _319)) * (0.5 / ((_269 * _327) + (_279 * sqrt(((((-_269) * _313) + _269) * _269) + _313)))))) * _269) * _265;
        _406 = _265 * (_280 * ((mix(1.0, _291, (((_293 * _293) * _293) * _293) * _293) * mix(1.0, _291, _304)) * _285)).x;
        float3 _404;
        float3 _407;
        float _409;
        int _411;
        uint _413;
        uint _415;
        int _418;
        float _408 = 0.0;
        int _410 = -1;
        uint _412 = Fwd_TileLightMask._m0[_369];
        uint _414 = 0u;
        for (;;)
        {
            _418 = _410;
            _413 = _412;
            _415 = _414;
            int _419;
            uint _421;
            uint _422;
            for (;;)
            {
                if (_415 < 8u)
                {
                    _419 = int(spvFindLSB(_413 & uint((_418 < 31) ? (~((1 << ((_418 + 1) & 31)) - 1)) : 0)));
                    if (_419 >= 0)
                    {
                        _411 = _419;
                        break;
                    }
                    _422 = _415 + 1u;
                    _421 = Fwd_TileLightMask._m0[_422 + _369];
                    _418 = _419;
                    _413 = _421;
                    _415 = _422;
                    continue;
                }
                else
                {
                    _411 = _418;
                    break;
                }
            }
            uint _443 = uint(_411) + (_415 * 32u);
            int _446 = int(Fwd_TiledLightsShadeInfo._m0[_443].lightType);
            if ((_411 < 0) || (_446 > 4))
            {
                break;
            }
            if (((_446 == 1) && (_408 < 1.0)) && true)
            {
                float3 _469 = Fwd_TiledLightsShadeInfo._m0[_443].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _473 = dot(Fwd_TiledLightsShadeInfo._m0[_443].projectorMatrix[0u].xyz, _469);
                float _477 = dot(Fwd_TiledLightsShadeInfo._m0[_443].projectorMatrix[1u].xyz, _469);
                float _481 = dot(Fwd_TiledLightsShadeInfo._m0[_443].projectorMatrix[2u].xyz, _469);
                float3 _482 = float3(_473, _477, _481);
                float3 _593;
                float3 _594;
                float _595;
                if (((abs(_473) < 1.0) && (abs(_477) < 1.0)) && (abs(_481) < 1.0))
                {
                    float3 _493 = _482 * _482;
                    float3 _494 = _493.yzx;
                    float3 _495 = _493.zxy;
                    float3 _508 = (_482 * sqrt((float3(1.0) - ((_494 + _495) * 0.5)) + ((_494 * _495) * 0.3333333432674407958984375))) * 1.0;
                    float _514 = fast::clamp(fast::clamp(1.0 + dot(_508, -_508), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_443].attenuationParams)[1], 0.0, 1.0);
                    float _530 = (1.0 - _408) * (((_514 * _514) * (3.0 - (2.0 * _514))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_443].attenuationParams)[0]);
                    float _532 = float(Fwd_TiledLightsShadeInfo._m0[_443].resIndex & 65535u);
                    float4 _536 = float4(_238, _532);
                    float3 _546 = Fwd_TiledLightsShadeInfo._m0[_443].color.xyz * _530;
                    float3 _557 = fast::normalize(reflect(_370, _238));
                    float3 _563 = select((_469 + Fwd_TiledLightsShadeInfo._m0[_443].shadowMatrix[0u].xyz) / _557, (_469 + Fwd_TiledLightsShadeInfo._m0[_443].shadowMatrix[1u].xyz) / _557, _557 > float3(0.0));
                    float4 _576 = float4((-_469) + (_557 * precise::min(precise::min(_563.x, _563.y), _563.z)), _532);
                    float4 _580 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _576.xyz, uint(rint(_576.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_443].resIndex >> 24u) & 255u), _373)));
                    _593 = _403 + ((((float3(_580.xyz) * _382).xyz * _546) * _399) * Fwd_TiledLightsShadeInfo._m0[_443].color.w);
                    _594 = _406 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _536.xyz, uint(rint(_536.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_443].resIndex >> 16u) & 255u))).xyz).xyz * _546) * _392);
                    _595 = _408 + _530;
                }
                else
                {
                    _593 = _403;
                    _594 = _406;
                    _595 = _408;
                }
                _404 = _593;
                _407 = _594;
                _409 = _595;
            }
            else
            {
                _404 = _403;
                _407 = _406;
                _409 = _408;
            }
            _403 = _404;
            _406 = _407;
            _408 = _409;
            _410 = _411;
            _412 = _413;
            _414 = _415;
            continue;
        }
        float3 _599;
        float3 _601;
        _599 = _403;
        _601 = _406;
        uint _597;
        float3 _600;
        float3 _602;
        uint _604;
        int _606;
        uint _596 = _413;
        uint _603 = _415;
        int _605 = _411;
        for (;;)
        {
            if (_605 < 0)
            {
                break;
            }
            uint _646 = uint(_605) + (_603 * 32u);
            int _649 = int(Fwd_TiledLightsShadeInfo._m0[_646].lightType);
            float3 _660 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _661 = Fwd_TiledLightsShadeInfo._m0[_646].posRad.xyz - _660;
            float _664 = length(_661);
            if ((true && (_649 > 4)) && (_664 < Fwd_TiledLightsShadeInfo._m0[_646].posRad.w))
            {
                float3 _670 = fast::normalize(_661);
                float _679 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_646].posRad.w - _664) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_646].posRad.w), 0.0, 1.0);
                float _683 = 1.0 + (precise::max(_664 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_646].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_646].attenuationParams)[0]);
                float _686 = (_679 * _679) / (_683 * _683);
                float3 _687 = Fwd_TiledLightsShadeInfo._m0[_646].color.xyz * _686;
                float3 _784;
                bool _785;
                bool _786;
                if (_649 == 6)
                {
                    float3 _781;
                    bool _782;
                    bool _783;
                    if (_686 > 0.0)
                    {
                        float4 _745 = float4(_660, 1.0) * Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix;
                        float _746 = _745.w;
                        float2 _749 = _745.xy / float2(_746);
                        float _751 = _749.x;
                        float _752 = _749.y;
                        bool _758 = ((_746 < 0.0) || (precise::min(_751, _752) < 0.0)) || (precise::max(_751, _752) > 1.0);
                        float3 _775;
                        if (_758)
                        {
                            _775 = _687;
                        }
                        else
                        {
                            float3 _769 = float3(_751, _752, float(Fwd_TiledLightsShadeInfo._m0[_646].resIndex & 65535u));
                            _775 = _687 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _769.xy, uint(rint(_769.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_646].resIndex >> 16u) & 255u))).xxx;
                        }
                        _781 = _775;
                        _782 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_646].shadowParams)[0] > 0.0) ? true : false;
                        _783 = _758 ? true : false;
                    }
                    else
                    {
                        _781 = _687;
                        _782 = false;
                        _783 = false;
                    }
                    _784 = _781;
                    _785 = _782;
                    _786 = _783;
                }
                else
                {
                    bool _692 = _649 == 7;
                    bool _734;
                    if (_692)
                    {
                        float3 _695 = abs(_661);
                        float _696 = _695.x;
                        float _697 = _695.y;
                        float _699 = _695.z;
                        _734 = Fwd_TiledLightsShadeInfo._m0[_646].resIndex != uint((((int(_696 > _697) * int(_696 > _699)) * int(_661.x == _696)) + ((int(_696 <= _697) * int(_697 > _699)) * (2 + int(_661.y == _697)))) + ((int(_696 <= _699) * int(_697 <= _699)) * (4 + int(_661.z == _699))));
                    }
                    else
                    {
                        _734 = false;
                    }
                    _784 = _687;
                    _785 = _692 ? true : false;
                    _786 = _734;
                }
                float3 _1760;
                float3 _1761;
                if (!_786)
                {
                    float _801;
                    if (_785)
                    {
                        uint3 _796 = uint3(int3(_251, _252, int(Fwd_TiledLightsShadeInfo._m0[_646].shadowMaskIndex)));
                        _801 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_796.xy), uint(_796.z), 0u)).x;
                    }
                    else
                    {
                        _801 = 1.0;
                    }
                    float3 _802 = _784 * _801;
                    float _809 = fast::clamp(dot(_238, _670), 0.0, 1.0);
                    float3 _1753;
                    float3 _1754;
                    if (_649 == 8)
                    {
                        float _865 = float(Fwd_TiledLightsShadeInfo._m0[_646].resIndex & 65535u);
                        float3 _1751;
                        float3 _1752;
                        do
                        {
                            float3 _872 = float3(Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[0].z);
                            float3 _876 = float3(Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[1].z);
                            float3 _880 = float3(Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[2].z);
                            float3 _884 = float3(Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[3].z);
                            uint _886 = uint(Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[0].w);
                            bool _888 = Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[1].w != 0.0;
                            bool _890 = Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[2].w != 0.0;
                            float3 _900 = _872 - in.in_var_TEXCOORD3.xyz;
                            bool _902 = dot(_900, cross(_876 - _872, _884 - _872)) < 0.0;
                            bool _903 = !_888;
                            if (_902 && _903)
                            {
                                _1751 = float3(0.0);
                                _1752 = float3(0.0);
                                break;
                            }
                            float _909 = fast::clamp(dot(_238, _371), 0.0, 1.0);
                            float2 _914 = (float2(precise::max(_311, 0.0199999995529651641845703125), sqrt(1.0 - _909)) * 0.984375) + float2(0.0078125);
                            float4 _918 = LTCTex_1.sample(SampStateTrilinearClamp, _914, level(0.0));
                            float4 _922 = LTCTex_2.sample(SampStateTrilinearClamp, _914, level(0.0));
                            float3x3 _929 = float3x3(float3(_918.x, 0.0, _918.z), float3(0.0, 1.0, 0.0), float3(_918.y, 0.0, _918.w));
                            float3 _932 = fast::normalize(_371 - (_238 * _909));
                            float3 _933 = cross(_238, _932);
                            float3 _1741;
                            float3 _1742;
                            if (_886 == 1u)
                            {
                                float3x3 _1431 = float3x3(_932, _933, _238);
                                float3x3 _1432 = _1431 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1433 = _900 * _1432;
                                float3 _1434 = _876 - in.in_var_TEXCOORD3.xyz;
                                float3 _1435 = _1434 * _1432;
                                float3 _1436 = _880 - in.in_var_TEXCOORD3.xyz;
                                float3 _1438 = _884 - in.in_var_TEXCOORD3.xyz;
                                float3 _1439 = _1438 * _1432;
                                float3 _1482;
                                if (_890)
                                {
                                    float3 _1442 = _1435 - _1433;
                                    float3 _1443 = _1439 - _1433;
                                    float3 _1444 = cross(_1442, _1443);
                                    float _1445 = dot(_1444, _1444);
                                    float _1446 = dot(_1444, _1433);
                                    float3 _1450 = ((_1444 * _1446) / float3(_1445)) - _1433;
                                    float _1451 = dot(_1442, _1443);
                                    float _1453 = 1.0 / dot(_1442, _1442);
                                    float3 _1456 = _1443 - ((_1442 * _1451) * _1453);
                                    float _1459 = dot(_1456, _1450) / dot(_1456, _1456);
                                    float3 _1474 = float3(float2(0.125) + (float2((dot(_1442, _1450) * _1453) - ((_1451 * _1453) * _1459), _1459) * 0.75), _865);
                                    _1482 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1474.xy, uint(rint(_1474.z)), level(log(2048.0 * (abs(_1446) / powr(_1445, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1482 = float3(1.0);
                                }
                                float3 _1483 = fast::normalize(_1433);
                                float3 _1484 = fast::normalize(_1435);
                                float3 _1485 = fast::normalize(_1436 * _1432);
                                float3 _1486 = fast::normalize(_1439);
                                float _1487 = dot(_1483, _1484);
                                float _1488 = abs(_1487);
                                float _1496 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1488)) * _1488)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1488) * _1488));
                                float _1507 = dot(_1484, _1485);
                                float _1508 = abs(_1507);
                                float _1516 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1508)) * _1508)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1508) * _1508));
                                float _1528 = dot(_1485, _1486);
                                float _1529 = abs(_1528);
                                float _1537 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1529)) * _1529)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1529) * _1529));
                                float _1549 = dot(_1486, _1483);
                                float _1550 = abs(_1549);
                                float _1558 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1550)) * _1550)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1550) * _1550));
                                float3 _1569 = (((cross(_1483, _1484) * ((_1487 > 0.0) ? _1496 : ((0.5 * rsqrt(precise::max(1.0 - (_1487 * _1487), 1.0000000116860974230803549289703e-07))) - _1496))) + (cross(_1484, _1485) * ((_1507 > 0.0) ? _1516 : ((0.5 * rsqrt(precise::max(1.0 - (_1507 * _1507), 1.0000000116860974230803549289703e-07))) - _1516)))) + (cross(_1485, _1486) * ((_1528 > 0.0) ? _1537 : ((0.5 * rsqrt(precise::max(1.0 - (_1528 * _1528), 1.0000000116860974230803549289703e-07))) - _1537)))) + (cross(_1486, _1483) * ((_1549 > 0.0) ? _1558 : ((0.5 * rsqrt(precise::max(1.0 - (_1549 * _1549), 1.0000000116860974230803549289703e-07))) - _1558)));
                                float _1570 = length(_1569);
                                float _1571 = _1569.z;
                                float3x3 _1588 = _1431 * _929;
                                float3 _1589 = _900 * _1588;
                                float3 _1590 = _1434 * _1588;
                                float3 _1592 = _1438 * _1588;
                                float3 _1635;
                                if (_890)
                                {
                                    float3 _1595 = _1590 - _1589;
                                    float3 _1596 = _1592 - _1589;
                                    float3 _1597 = cross(_1595, _1596);
                                    float _1598 = dot(_1597, _1597);
                                    float _1599 = dot(_1597, _1589);
                                    float3 _1603 = ((_1597 * _1599) / float3(_1598)) - _1589;
                                    float _1604 = dot(_1595, _1596);
                                    float _1606 = 1.0 / dot(_1595, _1595);
                                    float3 _1609 = _1596 - ((_1595 * _1604) * _1606);
                                    float _1612 = dot(_1609, _1603) / dot(_1609, _1609);
                                    float3 _1627 = float3(float2(0.125) + (float2((dot(_1595, _1603) * _1606) - ((_1604 * _1606) * _1612), _1612) * 0.75), _865);
                                    _1635 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1627.xy, uint(rint(_1627.z)), level(log(2048.0 * (abs(_1599) / powr(_1598, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1635 = float3(1.0);
                                }
                                float3 _1636 = fast::normalize(_1589);
                                float3 _1637 = fast::normalize(_1590);
                                float3 _1638 = fast::normalize(_1436 * _1588);
                                float3 _1639 = fast::normalize(_1592);
                                float _1640 = dot(_1636, _1637);
                                float _1641 = abs(_1640);
                                float _1649 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1641)) * _1641)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1641) * _1641));
                                float _1660 = dot(_1637, _1638);
                                float _1661 = abs(_1660);
                                float _1669 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1661)) * _1661)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1661) * _1661));
                                float _1681 = dot(_1638, _1639);
                                float _1682 = abs(_1681);
                                float _1690 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1682)) * _1682)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1682) * _1682));
                                float _1702 = dot(_1639, _1636);
                                float _1703 = abs(_1702);
                                float _1711 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1703)) * _1703)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1703) * _1703));
                                float3 _1722 = (((cross(_1636, _1637) * ((_1640 > 0.0) ? _1649 : ((0.5 * rsqrt(precise::max(1.0 - (_1640 * _1640), 1.0000000116860974230803549289703e-07))) - _1649))) + (cross(_1637, _1638) * ((_1660 > 0.0) ? _1669 : ((0.5 * rsqrt(precise::max(1.0 - (_1660 * _1660), 1.0000000116860974230803549289703e-07))) - _1669)))) + (cross(_1638, _1639) * ((_1681 > 0.0) ? _1690 : ((0.5 * rsqrt(precise::max(1.0 - (_1681 * _1681), 1.0000000116860974230803549289703e-07))) - _1690)))) + (cross(_1639, _1636) * ((_1702 > 0.0) ? _1711 : ((0.5 * rsqrt(precise::max(1.0 - (_1702 * _1702), 1.0000000116860974230803549289703e-07))) - _1711)));
                                float _1723 = length(_1722);
                                float _1724 = _1722.z;
                                _1741 = float3(_1570 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_902 ? (-_1571) : _1571) / _1570) * 0.5) + 0.5, _1570) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1482;
                                _1742 = float3(_1723 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_902 ? (-_1724) : _1724) / _1723) * 0.5) + 0.5, _1723) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1635;
                            }
                            else
                            {
                                float3 _1429;
                                float3 _1430;
                                if (_886 == 2u)
                                {
                                    float3 _952;
                                    float3 _954;
                                    float3 _956;
                                    float3 _1191;
                                    do
                                    {
                                        float3x3 _945 = float3x3(_932, _933, _238);
                                        float3 _946 = _900 * _945;
                                        float3 _948 = (_876 - in.in_var_TEXCOORD3.xyz) * _945;
                                        float3 _950 = (_880 - in.in_var_TEXCOORD3.xyz) * _945;
                                        _952 = (_946 + _950) * 0.5;
                                        _954 = (_948 - _950) * 0.5;
                                        _956 = (_948 - _946) * 0.5;
                                        float3 _957 = _952 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _958 = _954 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _959 = _956 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _961 = dot(cross(_958, _959), _957);
                                        bool _962 = _961 < 9.9999999747524270787835121154785e-07;
                                        if (_903 && _962)
                                        {
                                            _1191 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_888 && _962) && (_961 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1191 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _972 = dot(_958, _958);
                                        float _973 = dot(_959, _959);
                                        float _974 = dot(_958, _959);
                                        float _976 = _972 * _973;
                                        float _1029;
                                        float _1030;
                                        float3 _1031;
                                        float3 _1032;
                                        if ((abs(_974) / sqrt(_976)) > 0.001000000047497451305389404296875)
                                        {
                                            float _989 = _972 + _973;
                                            float _994 = 2.0 * sqrt(((-_974) * _974) + _976);
                                            float _997 = 0.5 * sqrt(_989 - _994);
                                            float _1000 = 0.5 * sqrt(_989 + _994);
                                            float _1001 = _997 + _1000;
                                            float _1002 = _997 - _1000;
                                            float _1003 = _1001 * _1001;
                                            float _1004 = _1002 * _1002;
                                            float3 _1023;
                                            float3 _1024;
                                            if (_972 > _973)
                                            {
                                                float3 _1016 = _958 * _974;
                                                _1023 = _1016 + (_959 * (_1004 - _972));
                                                _1024 = _1016 + (_959 * (_1003 - _972));
                                            }
                                            else
                                            {
                                                float3 _1009 = _959 * _974;
                                                _1023 = _1009 + (_958 * (_1004 - _973));
                                                _1024 = _1009 + (_958 * (_1003 - _973));
                                            }
                                            _1029 = 1.0 / _1004;
                                            _1030 = 1.0 / _1003;
                                            _1031 = fast::normalize(_1023);
                                            _1032 = fast::normalize(_1024);
                                        }
                                        else
                                        {
                                            float _983 = 1.0 / _972;
                                            float _984 = 1.0 / _973;
                                            _1029 = _984;
                                            _1030 = _983;
                                            _1031 = _959 * sqrt(_984);
                                            _1032 = _958 * sqrt(_983);
                                        }
                                        float3 _1033 = cross(_1032, _1031);
                                        float3 _1039;
                                        if (dot(_957, _1033) < 0.0)
                                        {
                                            _1039 = _1033 * (-1.0);
                                        }
                                        else
                                        {
                                            _1039 = _1033;
                                        }
                                        float _1040 = dot(_1039, _957);
                                        float _1042 = dot(_1032, _957) / _1040;
                                        float _1044 = dot(_1031, _957) / _1040;
                                        float _1045 = _1040 * _1040;
                                        float _1046 = _1030 * _1045;
                                        float _1047 = _1029 * _1045;
                                        float _1048 = _1046 * _1047;
                                        float _1050 = 1.0 + (_1042 * _1042);
                                        float _1051 = _1044 * _1044;
                                        float4 _1061 = float4(_1048, ((_1048 * (_1050 + _1051)) - _1046) - _1047, (1.0 - (_1046 * _1050)) - (_1047 * (1.0 + _1051)), 1.0);
                                        float2 _1063 = _1061.yz * float2(0.3333333432674407958984375);
                                        float _1065 = _1063.y;
                                        float _1066 = _1063.x;
                                        float _1067 = -_1065;
                                        float _1069 = (_1067 * _1065) + _1066;
                                        float _1070 = -_1066;
                                        float _1072 = (_1070 * _1065) + _1048;
                                        float _1075 = dot(float2(_1065, _1070), float4(_1061.x, _1063.x, _1063.y, _1061.w).xy);
                                        float _1085 = sqrt(dot(float2(4.0 * _1069, -_1072), float3(_1069, _1072, _1075).zy));
                                        float _1088 = precise::atan2(_1085, -((((-2.0) * _1065) * _1069) + _1072)) * 0.3333333432674407958984375;
                                        float _1091 = 2.0 * sqrt(-_1069);
                                        float _1093 = _1091 * cos(_1088);
                                        float _1096 = _1091 * cos(_1088 + 2.0943334102630615234375);
                                        float _1101 = (((_1093 + _1096) > (2.0 * _1065)) ? _1093 : _1096) - _1065;
                                        float _1102 = -_1048;
                                        float _1104 = 2.0 * _1066;
                                        float _1110 = precise::atan2(_1048 * _1085, -((_1102 * _1072) + (_1104 * _1075))) * 0.3333333432674407958984375;
                                        float _1113 = 2.0 * sqrt(-_1075);
                                        float _1115 = _1113 * cos(_1110);
                                        float _1118 = _1113 * cos(_1110 + 2.0943334102630615234375);
                                        float _1122 = (((_1115 + _1118) < _1104) ? _1115 : _1118) + _1066;
                                        float _1125 = ((-_1101) * _1122) - _1102;
                                        float _1133 = _1102 / _1122;
                                        float _1134 = ((_1066 * _1125) - (_1065 * (_1101 * _1102))) / ((_1067 * _1125) + (_1066 * _1122));
                                        float3 _1135 = float3(_1133, _1134, _1101);
                                        float3 _1150;
                                        if ((_1133 < _1134) && (_1133 < _1101))
                                        {
                                            _1150 = _1135.yxz;
                                        }
                                        else
                                        {
                                            float3 _1148;
                                            if ((_1101 < _1133) && (_1101 < _1134))
                                            {
                                                _1148 = _1135.xzy;
                                            }
                                            else
                                            {
                                                _1148 = _1135;
                                            }
                                            _1150 = _1148;
                                        }
                                        float _1165 = -_1150.y;
                                        float _1167 = sqrt(_1165 / _1150.z);
                                        float _1169 = sqrt(_1165 / _1150.x);
                                        float _1177 = (_1167 * _1169) * rsqrt((1.0 + (_1167 * _1167)) * (1.0 + (_1169 * _1169)));
                                        _1191 = float3(_1177 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1046 * _1042) / (_1046 - _1150.y), (_1047 * _1044) / (_1047 - _1150.y), 1.0) * transpose(float3x3(_1032, _1031, _1039))).z * 0.5) + 0.5, _1177) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1428;
                                    do
                                    {
                                        float3 _1194 = _952 * _929;
                                        float3 _1195 = _954 * _929;
                                        float3 _1196 = _956 * _929;
                                        float _1198 = dot(cross(_1195, _1196), _1194);
                                        bool _1199 = _1198 < 9.9999999747524270787835121154785e-07;
                                        if (_903 && _1199)
                                        {
                                            _1428 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_888 && _1199) && (_1198 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1428 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1209 = dot(_1195, _1195);
                                        float _1210 = dot(_1196, _1196);
                                        float _1211 = dot(_1195, _1196);
                                        float _1213 = _1209 * _1210;
                                        float _1266;
                                        float _1267;
                                        float3 _1268;
                                        float3 _1269;
                                        if ((abs(_1211) / sqrt(_1213)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1226 = _1209 + _1210;
                                            float _1231 = 2.0 * sqrt(((-_1211) * _1211) + _1213);
                                            float _1234 = 0.5 * sqrt(_1226 - _1231);
                                            float _1237 = 0.5 * sqrt(_1226 + _1231);
                                            float _1238 = _1234 + _1237;
                                            float _1239 = _1234 - _1237;
                                            float _1240 = _1238 * _1238;
                                            float _1241 = _1239 * _1239;
                                            float3 _1260;
                                            float3 _1261;
                                            if (_1209 > _1210)
                                            {
                                                float3 _1253 = _1195 * _1211;
                                                _1260 = _1253 + (_1196 * (_1241 - _1209));
                                                _1261 = _1253 + (_1196 * (_1240 - _1209));
                                            }
                                            else
                                            {
                                                float3 _1246 = _1196 * _1211;
                                                _1260 = _1246 + (_1195 * (_1241 - _1210));
                                                _1261 = _1246 + (_1195 * (_1240 - _1210));
                                            }
                                            _1266 = 1.0 / _1241;
                                            _1267 = 1.0 / _1240;
                                            _1268 = fast::normalize(_1260);
                                            _1269 = fast::normalize(_1261);
                                        }
                                        else
                                        {
                                            float _1220 = 1.0 / _1209;
                                            float _1221 = 1.0 / _1210;
                                            _1266 = _1221;
                                            _1267 = _1220;
                                            _1268 = _1196 * sqrt(_1221);
                                            _1269 = _1195 * sqrt(_1220);
                                        }
                                        float3 _1270 = cross(_1269, _1268);
                                        float3 _1276;
                                        if (dot(_1194, _1270) < 0.0)
                                        {
                                            _1276 = _1270 * (-1.0);
                                        }
                                        else
                                        {
                                            _1276 = _1270;
                                        }
                                        float _1277 = dot(_1276, _1194);
                                        float _1279 = dot(_1269, _1194) / _1277;
                                        float _1281 = dot(_1268, _1194) / _1277;
                                        float _1282 = _1277 * _1277;
                                        float _1283 = _1267 * _1282;
                                        float _1284 = _1266 * _1282;
                                        float _1285 = _1283 * _1284;
                                        float _1287 = 1.0 + (_1279 * _1279);
                                        float _1288 = _1281 * _1281;
                                        float4 _1298 = float4(_1285, ((_1285 * (_1287 + _1288)) - _1283) - _1284, (1.0 - (_1283 * _1287)) - (_1284 * (1.0 + _1288)), 1.0);
                                        float2 _1300 = _1298.yz * float2(0.3333333432674407958984375);
                                        float _1304 = -_1300.y;
                                        float _1306 = (_1304 * _1300.y) + _1300.x;
                                        float _1307 = -_1300.x;
                                        float _1309 = (_1307 * _1300.y) + _1285;
                                        float _1312 = dot(float2(_1300.y, _1307), float4(_1298.x, _1300.x, _1300.y, _1298.w).xy);
                                        float _1322 = sqrt(dot(float2(4.0 * _1306, -_1309), float3(_1306, _1309, _1312).zy));
                                        float _1325 = precise::atan2(_1322, -((((-2.0) * _1300.y) * _1306) + _1309)) * 0.3333333432674407958984375;
                                        float _1328 = 2.0 * sqrt(-_1306);
                                        float _1330 = _1328 * cos(_1325);
                                        float _1333 = _1328 * cos(_1325 + 2.0943334102630615234375);
                                        float _1338 = (((_1330 + _1333) > (2.0 * _1300.y)) ? _1330 : _1333) - _1300.y;
                                        float _1339 = -_1285;
                                        float _1341 = 2.0 * _1300.x;
                                        float _1347 = precise::atan2(_1285 * _1322, -((_1339 * _1309) + (_1341 * _1312))) * 0.3333333432674407958984375;
                                        float _1350 = 2.0 * sqrt(-_1312);
                                        float _1352 = _1350 * cos(_1347);
                                        float _1355 = _1350 * cos(_1347 + 2.0943334102630615234375);
                                        float _1359 = (((_1352 + _1355) < _1341) ? _1352 : _1355) + _1300.x;
                                        float _1362 = ((-_1338) * _1359) - _1339;
                                        float _1370 = _1339 / _1359;
                                        float _1371 = ((_1300.x * _1362) - (_1300.y * (_1338 * _1339))) / ((_1304 * _1362) + (_1300.x * _1359));
                                        float3 _1372 = float3(_1370, _1371, _1338);
                                        float3 _1387;
                                        if ((_1370 < _1371) && (_1370 < _1338))
                                        {
                                            _1387 = _1372.yxz;
                                        }
                                        else
                                        {
                                            float3 _1385;
                                            if ((_1338 < _1370) && (_1338 < _1371))
                                            {
                                                _1385 = _1372.xzy;
                                            }
                                            else
                                            {
                                                _1385 = _1372;
                                            }
                                            _1387 = _1385;
                                        }
                                        float _1402 = -_1387.y;
                                        float _1404 = sqrt(_1402 / _1387.z);
                                        float _1406 = sqrt(_1402 / _1387.x);
                                        float _1414 = (_1404 * _1406) * rsqrt((1.0 + (_1404 * _1404)) * (1.0 + (_1406 * _1406)));
                                        _1428 = float3(_1414 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1283 * _1279) / (_1283 - _1387.y), (_1284 * _1281) / (_1284 - _1387.y), 1.0) * transpose(float3x3(_1269, _1268, _1276))).z * 0.5) + 0.5, _1414) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1429 = _1191;
                                    _1430 = _1428;
                                }
                                else
                                {
                                    _1429 = float3(0.0);
                                    _1430 = float3(0.0);
                                }
                                _1741 = _1429;
                                _1742 = _1430;
                            }
                            _1751 = _1741;
                            _1752 = _1742 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_646].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _238), 0.0, 1.0)) * _922.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _922.y));
                            break;
                        } while(false);
                        _1753 = _1751;
                        _1754 = _1752;
                    }
                    else
                    {
                        float3 _815 = fast::normalize(_267 + _670);
                        float3 _818 = float3(_809);
                        float3 _819 = float3(fast::clamp(dot(_267, _815), 0.0, 1.0));
                        float3 _823 = _286 + (((_819 * 2.0) * _819) * _272);
                        float _824 = _823.x;
                        float3 _825 = float3(1.0) - _818;
                        float _826 = _825.x;
                        float3 _837;
                        _837.x = (_818 * ((mix(1.0, _824, (((_826 * _826) * _826) * _826) * _826) * mix(1.0, _824, _304)) * _285)).x;
                        float _839 = fast::clamp(dot(_238, _815), 0.0, 1.0);
                        float _843 = (((_839 * _313) - _839) * _839) + 1.0;
                        _1753 = _837;
                        _1754 = (mix(PER_MATERIAL.MatSpecColor.xyz, _342, float3(powr(1.0 - fast::clamp(dot(_670, _815), 0.0, 1.0), 5.0))) * ((_313 / (_843 * _843)) * (0.5 / ((_809 * _327) + (_279 * sqrt(((((-_809) * _313) + _809) * _809) + _313)))))) * _809;
                    }
                    _1760 = _599 + (_1754 * _802);
                    _1761 = _601 + (_802 * _1753.x);
                }
                else
                {
                    _1760 = _599;
                    _1761 = _601;
                }
                _600 = _1760;
                _602 = _1761;
            }
            else
            {
                _600 = _599;
                _602 = _601;
            }
            _597 = _596;
            _604 = _603;
            int _1764;
            uint _1766;
            uint _1767;
            int _1763 = _605;
            for (;;)
            {
                if (_604 < 8u)
                {
                    _1764 = int(spvFindLSB(_597 & uint((_1763 < 31) ? (~((1 << ((_1763 + 1) & 31)) - 1)) : 0)));
                    if (_1764 >= 0)
                    {
                        _606 = _1764;
                        break;
                    }
                    _1767 = _604 + 1u;
                    _1766 = Fwd_TileLightMask._m0[_1767 + _369];
                    _1763 = _1764;
                    _597 = _1766;
                    _604 = _1767;
                    continue;
                }
                else
                {
                    _606 = _1763;
                    break;
                }
            }
            _596 = _597;
            _599 = _600;
            _601 = _602;
            _603 = _604;
            _605 = _606;
            continue;
        }
        float3 _617 = ((_601 * (((PER_MATERIAL.MatDifColor.xyz * _230.xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _599) + _200;
        float4 _618 = float4(_617.x, _617.y, _617.z, float4(0.0).w);
        _618.w = fast::clamp(powr((((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * in.in_var_COLOR0.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
        _1786 = float4(_618.x, _618.y, _618.z, _618.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1786;
    return out;
}

