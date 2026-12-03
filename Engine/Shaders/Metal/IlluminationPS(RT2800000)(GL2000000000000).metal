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

constant float3 _157 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> specularTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1765;
    do
    {
        float3 _172 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _174 = dot(_172, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _198;
        if (_174)
        {
            float4 _183 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _184 = _183.xyz;
            _198 = _172 * precise::max((_184 * powr(precise::max(dot(_184, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _183.w, float3(0.0)).xyz;
        }
        else
        {
            _198 = _172;
        }
        if (_174 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1765 = float4(_198.x, _198.y, _198.z, float4(0.0).w);
            break;
        }
        float4 _220 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _222 = PER_MATERIAL.MatSpecColor.w * _220.x;
        float4 _228 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _236 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _238 = PER_MATERIAL.MatSpecColor.xyz * _236.xyz;
        float3 _240 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
        float2 _245 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _250 = _245 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _253 = int(_250.x);
        int _254 = int(_250.y);
        int3 _256 = int4(_253, _254, 0, 0).xyz;
        float3 _267 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_256.xy), uint(_256.z), 0).x);
        float3 _269 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _271 = fast::clamp(dot(_240, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _273 = 1.0 - precise::min(_222, 1.0);
        float _274 = _273 * _273;
        float3 _276 = fast::normalize(_269 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _280 = abs(dot(_240, _269));
        float _281 = _280 + 9.9999997473787516355514526367188e-06;
        float3 _282 = float3(_271);
        float3 _284 = float3(fast::clamp(dot(_269, _276), 0.0, 1.0));
        float _287 = mix(1.0, 0.662251651287078857421875, _274);
        float3 _288 = float3(0.5 * _274);
        float3 _292 = _288 + (((_284 * 2.0) * _284) * _274);
        float _293 = _292.x;
        float3 _294 = float3(1.0) - _282;
        float _295 = _294.x;
        float3 _301 = float3(1.0) - precise::max(float3(_281), float3(0.100000001490116119384765625));
        float _302 = _301.x;
        float _306 = (((_302 * _302) * _302) * _302) * _302;
        float _312 = 1.0 - _222;
        float _313 = _312 * _312;
        float _314 = precise::max(_313, 0.001000000047497451305389404296875);
        float _315 = _314 * _314;
        float _317 = fast::clamp(dot(_240, _276), 0.0, 1.0);
        float _321 = (((_317 * _315) - _317) * _317) + 1.0;
        float _329 = sqrt((((((-9.9999997473787516355514526367188e-06) - _280) * _315) + _281) * _281) + _315);
        float3 _344 = float3(fast::clamp(dot(_238, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _358 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _360 = _358.x;
        uint _371 = ((uint(_245.y * float(_358.y)) * _360) + uint(_245.x * float(_360))) * 8u;
        float3 _372 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _373 = -_372;
        float _375 = 6.0 - (_222 * 6.0);
        float _377 = fast::clamp(dot(_373, _240), 0.0, 1.0);
        float4 _381 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_377, _222), level(0.0));
        float3 _384 = mix(_381.xxx, _381.yyy, _238);
        float4 _387 = Fwd_RandomRotations.read(uint2(uint2(_250)), 0u);
        float _388 = _387.w;
        float _390 = fast::clamp(1.0 - _388, 0.0, 1.0);
        float _393 = fast::clamp(1.0 - (_388 * 1.5), 0.0, 1.0);
        float _394 = _390 * _390;
        float _396 = precise::max(_393 * _393, 0.300000011920928955078125);
        float _401 = fast::clamp((powr(_377 + _396, _222) - 1.0) + _396, 0.0, 1.0);
        float3 _405;
        float3 _408;
        _405 = ((mix(_238, _344, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _276), 0.0, 1.0), 5.0))) * ((_315 / (_321 * _321)) * (0.5 / ((_271 * _329) + (_281 * sqrt(((((-_271) * _315) + _271) * _271) + _315)))))) * _271) * _267;
        _408 = _267 * (_282 * ((mix(1.0, _293, (((_295 * _295) * _295) * _295) * _295) * mix(1.0, _293, _306)) * _287)).x;
        float3 _406;
        float3 _409;
        float _411;
        int _413;
        uint _415;
        uint _417;
        int _420;
        float _410 = 0.0;
        int _412 = -1;
        uint _414 = Fwd_TileLightMask._m0[_371];
        uint _416 = 0u;
        for (;;)
        {
            _420 = _412;
            _415 = _414;
            _417 = _416;
            int _421;
            uint _423;
            uint _424;
            for (;;)
            {
                if (_417 < 8u)
                {
                    _421 = int(spvFindLSB(_415 & uint((_420 < 31) ? (~((1 << ((_420 + 1) & 31)) - 1)) : 0)));
                    if (_421 >= 0)
                    {
                        _413 = _421;
                        break;
                    }
                    _424 = _417 + 1u;
                    _423 = Fwd_TileLightMask._m0[_424 + _371];
                    _420 = _421;
                    _415 = _423;
                    _417 = _424;
                    continue;
                }
                else
                {
                    _413 = _420;
                    break;
                }
            }
            uint _445 = uint(_413) + (_417 * 32u);
            int _448 = int(Fwd_TiledLightsShadeInfo._m0[_445].lightType);
            if ((_413 < 0) || (_448 > 4))
            {
                break;
            }
            if (((_448 == 1) && (_410 < 1.0)) && true)
            {
                float3 _471 = Fwd_TiledLightsShadeInfo._m0[_445].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _475 = dot(Fwd_TiledLightsShadeInfo._m0[_445].projectorMatrix[0u].xyz, _471);
                float _479 = dot(Fwd_TiledLightsShadeInfo._m0[_445].projectorMatrix[1u].xyz, _471);
                float _483 = dot(Fwd_TiledLightsShadeInfo._m0[_445].projectorMatrix[2u].xyz, _471);
                float3 _484 = float3(_475, _479, _483);
                float3 _595;
                float3 _596;
                float _597;
                if (((abs(_475) < 1.0) && (abs(_479) < 1.0)) && (abs(_483) < 1.0))
                {
                    float3 _495 = _484 * _484;
                    float3 _496 = _495.yzx;
                    float3 _497 = _495.zxy;
                    float3 _510 = (_484 * sqrt((float3(1.0) - ((_496 + _497) * 0.5)) + ((_496 * _497) * 0.3333333432674407958984375))) * 1.0;
                    float _516 = fast::clamp(fast::clamp(1.0 + dot(_510, -_510), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_445].attenuationParams)[1], 0.0, 1.0);
                    float _532 = (1.0 - _410) * (((_516 * _516) * (3.0 - (2.0 * _516))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_445].attenuationParams)[0]);
                    float _534 = float(Fwd_TiledLightsShadeInfo._m0[_445].resIndex & 65535u);
                    float4 _538 = float4(_240, _534);
                    float3 _548 = Fwd_TiledLightsShadeInfo._m0[_445].color.xyz * _532;
                    float3 _559 = fast::normalize(reflect(_372, _240));
                    float3 _565 = select((_471 + Fwd_TiledLightsShadeInfo._m0[_445].shadowMatrix[0u].xyz) / _559, (_471 + Fwd_TiledLightsShadeInfo._m0[_445].shadowMatrix[1u].xyz) / _559, _559 > float3(0.0));
                    float4 _578 = float4((-_471) + (_559 * precise::min(precise::min(_565.x, _565.y), _565.z)), _534);
                    float4 _582 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _578.xyz, uint(rint(_578.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_445].resIndex >> 24u) & 255u), _375)));
                    _595 = _405 + ((((float3(_582.xyz) * _384).xyz * _548) * _401) * Fwd_TiledLightsShadeInfo._m0[_445].color.w);
                    _596 = _408 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _538.xyz, uint(rint(_538.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_445].resIndex >> 16u) & 255u))).xyz).xyz * _548) * _394);
                    _597 = _410 + _532;
                }
                else
                {
                    _595 = _405;
                    _596 = _408;
                    _597 = _410;
                }
                _406 = _595;
                _409 = _596;
                _411 = _597;
            }
            else
            {
                _406 = _405;
                _409 = _408;
                _411 = _410;
            }
            _405 = _406;
            _408 = _409;
            _410 = _411;
            _412 = _413;
            _414 = _415;
            _416 = _417;
            continue;
        }
        float3 _601;
        float3 _603;
        _601 = _405;
        _603 = _408;
        uint _599;
        float3 _602;
        float3 _604;
        uint _606;
        int _608;
        uint _598 = _415;
        uint _605 = _417;
        int _607 = _413;
        for (;;)
        {
            if (_607 < 0)
            {
                break;
            }
            uint _625 = uint(_607) + (_605 * 32u);
            int _628 = int(Fwd_TiledLightsShadeInfo._m0[_625].lightType);
            float3 _639 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _640 = Fwd_TiledLightsShadeInfo._m0[_625].posRad.xyz - _639;
            float _643 = length(_640);
            if ((true && (_628 > 4)) && (_643 < Fwd_TiledLightsShadeInfo._m0[_625].posRad.w))
            {
                float3 _649 = fast::normalize(_640);
                float _658 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_625].posRad.w - _643) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_625].posRad.w), 0.0, 1.0);
                float _662 = 1.0 + (precise::max(_643 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_625].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_625].attenuationParams)[0]);
                float _665 = (_658 * _658) / (_662 * _662);
                float3 _666 = Fwd_TiledLightsShadeInfo._m0[_625].color.xyz * _665;
                float3 _763;
                bool _764;
                bool _765;
                if (_628 == 6)
                {
                    float3 _760;
                    bool _761;
                    bool _762;
                    if (_665 > 0.0)
                    {
                        float4 _724 = float4(_639, 1.0) * Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix;
                        float _725 = _724.w;
                        float2 _728 = _724.xy / float2(_725);
                        float _730 = _728.x;
                        float _731 = _728.y;
                        bool _737 = ((_725 < 0.0) || (precise::min(_730, _731) < 0.0)) || (precise::max(_730, _731) > 1.0);
                        float3 _754;
                        if (_737)
                        {
                            _754 = _666;
                        }
                        else
                        {
                            float3 _748 = float3(_730, _731, float(Fwd_TiledLightsShadeInfo._m0[_625].resIndex & 65535u));
                            _754 = _666 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _748.xy, uint(rint(_748.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_625].resIndex >> 16u) & 255u))).xxx;
                        }
                        _760 = _754;
                        _761 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_625].shadowParams)[0] > 0.0) ? true : false;
                        _762 = _737 ? true : false;
                    }
                    else
                    {
                        _760 = _666;
                        _761 = false;
                        _762 = false;
                    }
                    _763 = _760;
                    _764 = _761;
                    _765 = _762;
                }
                else
                {
                    bool _671 = _628 == 7;
                    bool _713;
                    if (_671)
                    {
                        float3 _674 = abs(_640);
                        float _675 = _674.x;
                        float _676 = _674.y;
                        float _678 = _674.z;
                        _713 = Fwd_TiledLightsShadeInfo._m0[_625].resIndex != uint((((int(_675 > _676) * int(_675 > _678)) * int(_640.x == _675)) + ((int(_675 <= _676) * int(_676 > _678)) * (2 + int(_640.y == _676)))) + ((int(_675 <= _678) * int(_676 <= _678)) * (4 + int(_640.z == _678))));
                    }
                    else
                    {
                        _713 = false;
                    }
                    _763 = _666;
                    _764 = _671 ? true : false;
                    _765 = _713;
                }
                float3 _1739;
                float3 _1740;
                if (!_765)
                {
                    float _780;
                    if (_764)
                    {
                        uint3 _775 = uint3(int3(_253, _254, int(Fwd_TiledLightsShadeInfo._m0[_625].shadowMaskIndex)));
                        _780 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_775.xy), uint(_775.z), 0u)).x;
                    }
                    else
                    {
                        _780 = 1.0;
                    }
                    float3 _781 = _763 * _780;
                    float _788 = fast::clamp(dot(_240, _649), 0.0, 1.0);
                    float3 _1732;
                    float3 _1733;
                    if (_628 == 8)
                    {
                        float _844 = float(Fwd_TiledLightsShadeInfo._m0[_625].resIndex & 65535u);
                        float3 _1730;
                        float3 _1731;
                        do
                        {
                            float3 _851 = float3(Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[0].z);
                            float3 _855 = float3(Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[1].z);
                            float3 _859 = float3(Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[2].z);
                            float3 _863 = float3(Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[3].z);
                            uint _865 = uint(Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[0].w);
                            bool _867 = Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[1].w != 0.0;
                            bool _869 = Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[2].w != 0.0;
                            float3 _879 = _851 - in.in_var_TEXCOORD3.xyz;
                            bool _881 = dot(_879, cross(_855 - _851, _863 - _851)) < 0.0;
                            bool _882 = !_867;
                            if (_881 && _882)
                            {
                                _1730 = float3(0.0);
                                _1731 = float3(0.0);
                                break;
                            }
                            float _888 = fast::clamp(dot(_240, _373), 0.0, 1.0);
                            float2 _893 = (float2(precise::max(_313, 0.0199999995529651641845703125), sqrt(1.0 - _888)) * 0.984375) + float2(0.0078125);
                            float4 _897 = LTCTex_1.sample(SampStateTrilinearClamp, _893, level(0.0));
                            float4 _901 = LTCTex_2.sample(SampStateTrilinearClamp, _893, level(0.0));
                            float3x3 _908 = float3x3(float3(_897.x, 0.0, _897.z), float3(0.0, 1.0, 0.0), float3(_897.y, 0.0, _897.w));
                            float3 _911 = fast::normalize(_373 - (_240 * _888));
                            float3 _912 = cross(_240, _911);
                            float3 _1720;
                            float3 _1721;
                            if (_865 == 1u)
                            {
                                float3x3 _1410 = float3x3(_911, _912, _240);
                                float3x3 _1411 = _1410 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1412 = _879 * _1411;
                                float3 _1413 = _855 - in.in_var_TEXCOORD3.xyz;
                                float3 _1414 = _1413 * _1411;
                                float3 _1415 = _859 - in.in_var_TEXCOORD3.xyz;
                                float3 _1417 = _863 - in.in_var_TEXCOORD3.xyz;
                                float3 _1418 = _1417 * _1411;
                                float3 _1461;
                                if (_869)
                                {
                                    float3 _1421 = _1414 - _1412;
                                    float3 _1422 = _1418 - _1412;
                                    float3 _1423 = cross(_1421, _1422);
                                    float _1424 = dot(_1423, _1423);
                                    float _1425 = dot(_1423, _1412);
                                    float3 _1429 = ((_1423 * _1425) / float3(_1424)) - _1412;
                                    float _1430 = dot(_1421, _1422);
                                    float _1432 = 1.0 / dot(_1421, _1421);
                                    float3 _1435 = _1422 - ((_1421 * _1430) * _1432);
                                    float _1438 = dot(_1435, _1429) / dot(_1435, _1435);
                                    float3 _1453 = float3(float2(0.125) + (float2((dot(_1421, _1429) * _1432) - ((_1430 * _1432) * _1438), _1438) * 0.75), _844);
                                    _1461 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1453.xy, uint(rint(_1453.z)), level(log(2048.0 * (abs(_1425) / powr(_1424, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1461 = float3(1.0);
                                }
                                float3 _1462 = fast::normalize(_1412);
                                float3 _1463 = fast::normalize(_1414);
                                float3 _1464 = fast::normalize(_1415 * _1411);
                                float3 _1465 = fast::normalize(_1418);
                                float _1466 = dot(_1462, _1463);
                                float _1467 = abs(_1466);
                                float _1475 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1467)) * _1467)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1467) * _1467));
                                float _1486 = dot(_1463, _1464);
                                float _1487 = abs(_1486);
                                float _1495 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1487)) * _1487)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1487) * _1487));
                                float _1507 = dot(_1464, _1465);
                                float _1508 = abs(_1507);
                                float _1516 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1508)) * _1508)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1508) * _1508));
                                float _1528 = dot(_1465, _1462);
                                float _1529 = abs(_1528);
                                float _1537 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1529)) * _1529)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1529) * _1529));
                                float3 _1548 = (((cross(_1462, _1463) * ((_1466 > 0.0) ? _1475 : ((0.5 * rsqrt(precise::max(1.0 - (_1466 * _1466), 1.0000000116860974230803549289703e-07))) - _1475))) + (cross(_1463, _1464) * ((_1486 > 0.0) ? _1495 : ((0.5 * rsqrt(precise::max(1.0 - (_1486 * _1486), 1.0000000116860974230803549289703e-07))) - _1495)))) + (cross(_1464, _1465) * ((_1507 > 0.0) ? _1516 : ((0.5 * rsqrt(precise::max(1.0 - (_1507 * _1507), 1.0000000116860974230803549289703e-07))) - _1516)))) + (cross(_1465, _1462) * ((_1528 > 0.0) ? _1537 : ((0.5 * rsqrt(precise::max(1.0 - (_1528 * _1528), 1.0000000116860974230803549289703e-07))) - _1537)));
                                float _1549 = length(_1548);
                                float _1550 = _1548.z;
                                float3x3 _1567 = _1410 * _908;
                                float3 _1568 = _879 * _1567;
                                float3 _1569 = _1413 * _1567;
                                float3 _1571 = _1417 * _1567;
                                float3 _1614;
                                if (_869)
                                {
                                    float3 _1574 = _1569 - _1568;
                                    float3 _1575 = _1571 - _1568;
                                    float3 _1576 = cross(_1574, _1575);
                                    float _1577 = dot(_1576, _1576);
                                    float _1578 = dot(_1576, _1568);
                                    float3 _1582 = ((_1576 * _1578) / float3(_1577)) - _1568;
                                    float _1583 = dot(_1574, _1575);
                                    float _1585 = 1.0 / dot(_1574, _1574);
                                    float3 _1588 = _1575 - ((_1574 * _1583) * _1585);
                                    float _1591 = dot(_1588, _1582) / dot(_1588, _1588);
                                    float3 _1606 = float3(float2(0.125) + (float2((dot(_1574, _1582) * _1585) - ((_1583 * _1585) * _1591), _1591) * 0.75), _844);
                                    _1614 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1606.xy, uint(rint(_1606.z)), level(log(2048.0 * (abs(_1578) / powr(_1577, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1614 = float3(1.0);
                                }
                                float3 _1615 = fast::normalize(_1568);
                                float3 _1616 = fast::normalize(_1569);
                                float3 _1617 = fast::normalize(_1415 * _1567);
                                float3 _1618 = fast::normalize(_1571);
                                float _1619 = dot(_1615, _1616);
                                float _1620 = abs(_1619);
                                float _1628 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1620)) * _1620)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1620) * _1620));
                                float _1639 = dot(_1616, _1617);
                                float _1640 = abs(_1639);
                                float _1648 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1640)) * _1640)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1640) * _1640));
                                float _1660 = dot(_1617, _1618);
                                float _1661 = abs(_1660);
                                float _1669 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1661)) * _1661)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1661) * _1661));
                                float _1681 = dot(_1618, _1615);
                                float _1682 = abs(_1681);
                                float _1690 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1682)) * _1682)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1682) * _1682));
                                float3 _1701 = (((cross(_1615, _1616) * ((_1619 > 0.0) ? _1628 : ((0.5 * rsqrt(precise::max(1.0 - (_1619 * _1619), 1.0000000116860974230803549289703e-07))) - _1628))) + (cross(_1616, _1617) * ((_1639 > 0.0) ? _1648 : ((0.5 * rsqrt(precise::max(1.0 - (_1639 * _1639), 1.0000000116860974230803549289703e-07))) - _1648)))) + (cross(_1617, _1618) * ((_1660 > 0.0) ? _1669 : ((0.5 * rsqrt(precise::max(1.0 - (_1660 * _1660), 1.0000000116860974230803549289703e-07))) - _1669)))) + (cross(_1618, _1615) * ((_1681 > 0.0) ? _1690 : ((0.5 * rsqrt(precise::max(1.0 - (_1681 * _1681), 1.0000000116860974230803549289703e-07))) - _1690)));
                                float _1702 = length(_1701);
                                float _1703 = _1701.z;
                                _1720 = float3(_1549 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_881 ? (-_1550) : _1550) / _1549) * 0.5) + 0.5, _1549) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1461;
                                _1721 = float3(_1702 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_881 ? (-_1703) : _1703) / _1702) * 0.5) + 0.5, _1702) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1614;
                            }
                            else
                            {
                                float3 _1408;
                                float3 _1409;
                                if (_865 == 2u)
                                {
                                    float3 _931;
                                    float3 _933;
                                    float3 _935;
                                    float3 _1170;
                                    do
                                    {
                                        float3x3 _924 = float3x3(_911, _912, _240);
                                        float3 _925 = _879 * _924;
                                        float3 _927 = (_855 - in.in_var_TEXCOORD3.xyz) * _924;
                                        float3 _929 = (_859 - in.in_var_TEXCOORD3.xyz) * _924;
                                        _931 = (_925 + _929) * 0.5;
                                        _933 = (_927 - _929) * 0.5;
                                        _935 = (_927 - _925) * 0.5;
                                        float3 _936 = _931 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _937 = _933 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _938 = _935 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _940 = dot(cross(_937, _938), _936);
                                        bool _941 = _940 < 9.9999999747524270787835121154785e-07;
                                        if (_882 && _941)
                                        {
                                            _1170 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_867 && _941) && (_940 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1170 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _951 = dot(_937, _937);
                                        float _952 = dot(_938, _938);
                                        float _953 = dot(_937, _938);
                                        float _955 = _951 * _952;
                                        float _1008;
                                        float _1009;
                                        float3 _1010;
                                        float3 _1011;
                                        if ((abs(_953) / sqrt(_955)) > 0.001000000047497451305389404296875)
                                        {
                                            float _968 = _951 + _952;
                                            float _973 = 2.0 * sqrt(((-_953) * _953) + _955);
                                            float _976 = 0.5 * sqrt(_968 - _973);
                                            float _979 = 0.5 * sqrt(_968 + _973);
                                            float _980 = _976 + _979;
                                            float _981 = _976 - _979;
                                            float _982 = _980 * _980;
                                            float _983 = _981 * _981;
                                            float3 _1002;
                                            float3 _1003;
                                            if (_951 > _952)
                                            {
                                                float3 _995 = _937 * _953;
                                                _1002 = _995 + (_938 * (_983 - _951));
                                                _1003 = _995 + (_938 * (_982 - _951));
                                            }
                                            else
                                            {
                                                float3 _988 = _938 * _953;
                                                _1002 = _988 + (_937 * (_983 - _952));
                                                _1003 = _988 + (_937 * (_982 - _952));
                                            }
                                            _1008 = 1.0 / _983;
                                            _1009 = 1.0 / _982;
                                            _1010 = fast::normalize(_1002);
                                            _1011 = fast::normalize(_1003);
                                        }
                                        else
                                        {
                                            float _962 = 1.0 / _951;
                                            float _963 = 1.0 / _952;
                                            _1008 = _963;
                                            _1009 = _962;
                                            _1010 = _938 * sqrt(_963);
                                            _1011 = _937 * sqrt(_962);
                                        }
                                        float3 _1012 = cross(_1011, _1010);
                                        float3 _1018;
                                        if (dot(_936, _1012) < 0.0)
                                        {
                                            _1018 = _1012 * (-1.0);
                                        }
                                        else
                                        {
                                            _1018 = _1012;
                                        }
                                        float _1019 = dot(_1018, _936);
                                        float _1021 = dot(_1011, _936) / _1019;
                                        float _1023 = dot(_1010, _936) / _1019;
                                        float _1024 = _1019 * _1019;
                                        float _1025 = _1009 * _1024;
                                        float _1026 = _1008 * _1024;
                                        float _1027 = _1025 * _1026;
                                        float _1029 = 1.0 + (_1021 * _1021);
                                        float _1030 = _1023 * _1023;
                                        float4 _1040 = float4(_1027, ((_1027 * (_1029 + _1030)) - _1025) - _1026, (1.0 - (_1025 * _1029)) - (_1026 * (1.0 + _1030)), 1.0);
                                        float2 _1042 = _1040.yz * float2(0.3333333432674407958984375);
                                        float _1044 = _1042.y;
                                        float _1045 = _1042.x;
                                        float _1046 = -_1044;
                                        float _1048 = (_1046 * _1044) + _1045;
                                        float _1049 = -_1045;
                                        float _1051 = (_1049 * _1044) + _1027;
                                        float _1054 = dot(float2(_1044, _1049), float4(_1040.x, _1042.x, _1042.y, _1040.w).xy);
                                        float _1064 = sqrt(dot(float2(4.0 * _1048, -_1051), float3(_1048, _1051, _1054).zy));
                                        float _1067 = precise::atan2(_1064, -((((-2.0) * _1044) * _1048) + _1051)) * 0.3333333432674407958984375;
                                        float _1070 = 2.0 * sqrt(-_1048);
                                        float _1072 = _1070 * cos(_1067);
                                        float _1075 = _1070 * cos(_1067 + 2.0943334102630615234375);
                                        float _1080 = (((_1072 + _1075) > (2.0 * _1044)) ? _1072 : _1075) - _1044;
                                        float _1081 = -_1027;
                                        float _1083 = 2.0 * _1045;
                                        float _1089 = precise::atan2(_1027 * _1064, -((_1081 * _1051) + (_1083 * _1054))) * 0.3333333432674407958984375;
                                        float _1092 = 2.0 * sqrt(-_1054);
                                        float _1094 = _1092 * cos(_1089);
                                        float _1097 = _1092 * cos(_1089 + 2.0943334102630615234375);
                                        float _1101 = (((_1094 + _1097) < _1083) ? _1094 : _1097) + _1045;
                                        float _1104 = ((-_1080) * _1101) - _1081;
                                        float _1112 = _1081 / _1101;
                                        float _1113 = ((_1045 * _1104) - (_1044 * (_1080 * _1081))) / ((_1046 * _1104) + (_1045 * _1101));
                                        float3 _1114 = float3(_1112, _1113, _1080);
                                        float3 _1129;
                                        if ((_1112 < _1113) && (_1112 < _1080))
                                        {
                                            _1129 = _1114.yxz;
                                        }
                                        else
                                        {
                                            float3 _1127;
                                            if ((_1080 < _1112) && (_1080 < _1113))
                                            {
                                                _1127 = _1114.xzy;
                                            }
                                            else
                                            {
                                                _1127 = _1114;
                                            }
                                            _1129 = _1127;
                                        }
                                        float _1144 = -_1129.y;
                                        float _1146 = sqrt(_1144 / _1129.z);
                                        float _1148 = sqrt(_1144 / _1129.x);
                                        float _1156 = (_1146 * _1148) * rsqrt((1.0 + (_1146 * _1146)) * (1.0 + (_1148 * _1148)));
                                        _1170 = float3(_1156 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1025 * _1021) / (_1025 - _1129.y), (_1026 * _1023) / (_1026 - _1129.y), 1.0) * transpose(float3x3(_1011, _1010, _1018))).z * 0.5) + 0.5, _1156) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1407;
                                    do
                                    {
                                        float3 _1173 = _931 * _908;
                                        float3 _1174 = _933 * _908;
                                        float3 _1175 = _935 * _908;
                                        float _1177 = dot(cross(_1174, _1175), _1173);
                                        bool _1178 = _1177 < 9.9999999747524270787835121154785e-07;
                                        if (_882 && _1178)
                                        {
                                            _1407 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_867 && _1178) && (_1177 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1407 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1188 = dot(_1174, _1174);
                                        float _1189 = dot(_1175, _1175);
                                        float _1190 = dot(_1174, _1175);
                                        float _1192 = _1188 * _1189;
                                        float _1245;
                                        float _1246;
                                        float3 _1247;
                                        float3 _1248;
                                        if ((abs(_1190) / sqrt(_1192)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1205 = _1188 + _1189;
                                            float _1210 = 2.0 * sqrt(((-_1190) * _1190) + _1192);
                                            float _1213 = 0.5 * sqrt(_1205 - _1210);
                                            float _1216 = 0.5 * sqrt(_1205 + _1210);
                                            float _1217 = _1213 + _1216;
                                            float _1218 = _1213 - _1216;
                                            float _1219 = _1217 * _1217;
                                            float _1220 = _1218 * _1218;
                                            float3 _1239;
                                            float3 _1240;
                                            if (_1188 > _1189)
                                            {
                                                float3 _1232 = _1174 * _1190;
                                                _1239 = _1232 + (_1175 * (_1220 - _1188));
                                                _1240 = _1232 + (_1175 * (_1219 - _1188));
                                            }
                                            else
                                            {
                                                float3 _1225 = _1175 * _1190;
                                                _1239 = _1225 + (_1174 * (_1220 - _1189));
                                                _1240 = _1225 + (_1174 * (_1219 - _1189));
                                            }
                                            _1245 = 1.0 / _1220;
                                            _1246 = 1.0 / _1219;
                                            _1247 = fast::normalize(_1239);
                                            _1248 = fast::normalize(_1240);
                                        }
                                        else
                                        {
                                            float _1199 = 1.0 / _1188;
                                            float _1200 = 1.0 / _1189;
                                            _1245 = _1200;
                                            _1246 = _1199;
                                            _1247 = _1175 * sqrt(_1200);
                                            _1248 = _1174 * sqrt(_1199);
                                        }
                                        float3 _1249 = cross(_1248, _1247);
                                        float3 _1255;
                                        if (dot(_1173, _1249) < 0.0)
                                        {
                                            _1255 = _1249 * (-1.0);
                                        }
                                        else
                                        {
                                            _1255 = _1249;
                                        }
                                        float _1256 = dot(_1255, _1173);
                                        float _1258 = dot(_1248, _1173) / _1256;
                                        float _1260 = dot(_1247, _1173) / _1256;
                                        float _1261 = _1256 * _1256;
                                        float _1262 = _1246 * _1261;
                                        float _1263 = _1245 * _1261;
                                        float _1264 = _1262 * _1263;
                                        float _1266 = 1.0 + (_1258 * _1258);
                                        float _1267 = _1260 * _1260;
                                        float4 _1277 = float4(_1264, ((_1264 * (_1266 + _1267)) - _1262) - _1263, (1.0 - (_1262 * _1266)) - (_1263 * (1.0 + _1267)), 1.0);
                                        float2 _1279 = _1277.yz * float2(0.3333333432674407958984375);
                                        float _1283 = -_1279.y;
                                        float _1285 = (_1283 * _1279.y) + _1279.x;
                                        float _1286 = -_1279.x;
                                        float _1288 = (_1286 * _1279.y) + _1264;
                                        float _1291 = dot(float2(_1279.y, _1286), float4(_1277.x, _1279.x, _1279.y, _1277.w).xy);
                                        float _1301 = sqrt(dot(float2(4.0 * _1285, -_1288), float3(_1285, _1288, _1291).zy));
                                        float _1304 = precise::atan2(_1301, -((((-2.0) * _1279.y) * _1285) + _1288)) * 0.3333333432674407958984375;
                                        float _1307 = 2.0 * sqrt(-_1285);
                                        float _1309 = _1307 * cos(_1304);
                                        float _1312 = _1307 * cos(_1304 + 2.0943334102630615234375);
                                        float _1317 = (((_1309 + _1312) > (2.0 * _1279.y)) ? _1309 : _1312) - _1279.y;
                                        float _1318 = -_1264;
                                        float _1320 = 2.0 * _1279.x;
                                        float _1326 = precise::atan2(_1264 * _1301, -((_1318 * _1288) + (_1320 * _1291))) * 0.3333333432674407958984375;
                                        float _1329 = 2.0 * sqrt(-_1291);
                                        float _1331 = _1329 * cos(_1326);
                                        float _1334 = _1329 * cos(_1326 + 2.0943334102630615234375);
                                        float _1338 = (((_1331 + _1334) < _1320) ? _1331 : _1334) + _1279.x;
                                        float _1341 = ((-_1317) * _1338) - _1318;
                                        float _1349 = _1318 / _1338;
                                        float _1350 = ((_1279.x * _1341) - (_1279.y * (_1317 * _1318))) / ((_1283 * _1341) + (_1279.x * _1338));
                                        float3 _1351 = float3(_1349, _1350, _1317);
                                        float3 _1366;
                                        if ((_1349 < _1350) && (_1349 < _1317))
                                        {
                                            _1366 = _1351.yxz;
                                        }
                                        else
                                        {
                                            float3 _1364;
                                            if ((_1317 < _1349) && (_1317 < _1350))
                                            {
                                                _1364 = _1351.xzy;
                                            }
                                            else
                                            {
                                                _1364 = _1351;
                                            }
                                            _1366 = _1364;
                                        }
                                        float _1381 = -_1366.y;
                                        float _1383 = sqrt(_1381 / _1366.z);
                                        float _1385 = sqrt(_1381 / _1366.x);
                                        float _1393 = (_1383 * _1385) * rsqrt((1.0 + (_1383 * _1383)) * (1.0 + (_1385 * _1385)));
                                        _1407 = float3(_1393 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1262 * _1258) / (_1262 - _1366.y), (_1263 * _1260) / (_1263 - _1366.y), 1.0) * transpose(float3x3(_1248, _1247, _1255))).z * 0.5) + 0.5, _1393) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1408 = _1170;
                                    _1409 = _1407;
                                }
                                else
                                {
                                    _1408 = float3(0.0);
                                    _1409 = float3(0.0);
                                }
                                _1720 = _1408;
                                _1721 = _1409;
                            }
                            _1730 = _1720;
                            _1731 = _1721 * (((_238 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_625].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _240), 0.0, 1.0)) * _901.x) + ((float3(1.0) - _238) * _901.y));
                            break;
                        } while(false);
                        _1732 = _1730;
                        _1733 = _1731;
                    }
                    else
                    {
                        float3 _794 = fast::normalize(_269 + _649);
                        float3 _797 = float3(_788);
                        float3 _798 = float3(fast::clamp(dot(_269, _794), 0.0, 1.0));
                        float3 _802 = _288 + (((_798 * 2.0) * _798) * _274);
                        float _803 = _802.x;
                        float3 _804 = float3(1.0) - _797;
                        float _805 = _804.x;
                        float3 _816;
                        _816.x = (_797 * ((mix(1.0, _803, (((_805 * _805) * _805) * _805) * _805) * mix(1.0, _803, _306)) * _287)).x;
                        float _818 = fast::clamp(dot(_240, _794), 0.0, 1.0);
                        float _822 = (((_818 * _315) - _818) * _818) + 1.0;
                        _1732 = _816;
                        _1733 = (mix(_238, _344, float3(powr(1.0 - fast::clamp(dot(_649, _794), 0.0, 1.0), 5.0))) * ((_315 / (_822 * _822)) * (0.5 / ((_788 * _329) + (_281 * sqrt(((((-_788) * _315) + _788) * _788) + _315)))))) * _788;
                    }
                    _1739 = _601 + (_1733 * _781);
                    _1740 = _603 + (_781 * _1732.x);
                }
                else
                {
                    _1739 = _601;
                    _1740 = _603;
                }
                _602 = _1739;
                _604 = _1740;
            }
            else
            {
                _602 = _601;
                _604 = _603;
            }
            _599 = _598;
            _606 = _605;
            int _1743;
            uint _1745;
            uint _1746;
            int _1742 = _607;
            for (;;)
            {
                if (_606 < 8u)
                {
                    _1743 = int(spvFindLSB(_599 & uint((_1742 < 31) ? (~((1 << ((_1742 + 1) & 31)) - 1)) : 0)));
                    if (_1743 >= 0)
                    {
                        _608 = _1743;
                        break;
                    }
                    _1746 = _606 + 1u;
                    _1745 = Fwd_TileLightMask._m0[_1746 + _371];
                    _1742 = _1743;
                    _599 = _1745;
                    _606 = _1746;
                    continue;
                }
                else
                {
                    _608 = _1742;
                    break;
                }
            }
            _598 = _599;
            _601 = _602;
            _603 = _604;
            _605 = _606;
            _607 = _608;
            continue;
        }
        float3 _619 = ((_603 * ((PER_MATERIAL.MatDifColor.xyz * _228.xyz) * fast::clamp(1.0 - dot(_238, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _601) + _198;
        float4 _620 = float4(_619.x, _619.y, _619.z, float4(0.0).w);
        _620.w = 1.0;
        _1765 = float4(_620.x, _620.y, _620.z, _620.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1765;
    return out;
}

