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

constant float3 _156 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texture2d<float> LTCTex_1 [[texture(5)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(6)]], texture2d_array<float> Fwd_SpotTexArray [[texture(7)]], texture2d<float> Fwd_RandomRotations [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(10)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1758;
    do
    {
        float3 _171 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _173 = dot(_171, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _197;
        if (_173)
        {
            float4 _182 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _183 = _182.xyz;
            _197 = _171 * precise::max((_183 * powr(precise::max(dot(_183, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _182.w, float3(0.0)).xyz;
        }
        else
        {
            _197 = _171;
        }
        if (_173 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1758 = float4(_197.x, _197.y, _197.z, float4(0.0).w);
            break;
        }
        float4 _219 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _221 = PER_MATERIAL.MatSpecColor.w * _219.x;
        float4 _227 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _233 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
        float2 _238 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _243 = _238 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _246 = int(_243.x);
        int _247 = int(_243.y);
        int3 _249 = int4(_246, _247, 0, 0).xyz;
        float3 _260 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_249.xy), uint(_249.z), 0).x);
        float3 _262 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _264 = fast::clamp(dot(_233, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _266 = 1.0 - precise::min(_221, 1.0);
        float _267 = _266 * _266;
        float3 _269 = fast::normalize(_262 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _273 = abs(dot(_233, _262));
        float _274 = _273 + 9.9999997473787516355514526367188e-06;
        float3 _275 = float3(_264);
        float3 _277 = float3(fast::clamp(dot(_262, _269), 0.0, 1.0));
        float _280 = mix(1.0, 0.662251651287078857421875, _267);
        float3 _281 = float3(0.5 * _267);
        float3 _285 = _281 + (((_277 * 2.0) * _277) * _267);
        float _286 = _285.x;
        float3 _287 = float3(1.0) - _275;
        float _288 = _287.x;
        float3 _294 = float3(1.0) - precise::max(float3(_274), float3(0.100000001490116119384765625));
        float _295 = _294.x;
        float _299 = (((_295 * _295) * _295) * _295) * _295;
        float _305 = 1.0 - _221;
        float _306 = _305 * _305;
        float _307 = precise::max(_306, 0.001000000047497451305389404296875);
        float _308 = _307 * _307;
        float _310 = fast::clamp(dot(_233, _269), 0.0, 1.0);
        float _314 = (((_310 * _308) - _310) * _310) + 1.0;
        float _322 = sqrt((((((-9.9999997473787516355514526367188e-06) - _273) * _308) + _274) * _274) + _308);
        float3 _337 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _351 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _353 = _351.x;
        uint _364 = ((uint(_238.y * float(_351.y)) * _353) + uint(_238.x * float(_353))) * 8u;
        float3 _365 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _366 = -_365;
        float _368 = 6.0 - (_221 * 6.0);
        float _370 = fast::clamp(dot(_366, _233), 0.0, 1.0);
        float4 _374 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_370, _221), level(0.0));
        float3 _377 = mix(_374.xxx, _374.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _380 = Fwd_RandomRotations.read(uint2(uint2(_243)), 0u);
        float _381 = _380.w;
        float _383 = fast::clamp(1.0 - _381, 0.0, 1.0);
        float _386 = fast::clamp(1.0 - (_381 * 1.5), 0.0, 1.0);
        float _387 = _383 * _383;
        float _389 = precise::max(_386 * _386, 0.300000011920928955078125);
        float _394 = fast::clamp((powr(_370 + _389, _221) - 1.0) + _389, 0.0, 1.0);
        float3 _398;
        float3 _401;
        _398 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _337, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _269), 0.0, 1.0), 5.0))) * ((_308 / (_314 * _314)) * (0.5 / ((_264 * _322) + (_274 * sqrt(((((-_264) * _308) + _264) * _264) + _308)))))) * _264) * _260;
        _401 = _260 * (_275 * ((mix(1.0, _286, (((_288 * _288) * _288) * _288) * _288) * mix(1.0, _286, _299)) * _280)).x;
        float3 _399;
        float3 _402;
        float _404;
        int _406;
        uint _408;
        uint _410;
        int _413;
        float _403 = 0.0;
        int _405 = -1;
        uint _407 = Fwd_TileLightMask._m0[_364];
        uint _409 = 0u;
        for (;;)
        {
            _413 = _405;
            _408 = _407;
            _410 = _409;
            int _414;
            uint _416;
            uint _417;
            for (;;)
            {
                if (_410 < 8u)
                {
                    _414 = int(spvFindLSB(_408 & uint((_413 < 31) ? (~((1 << ((_413 + 1) & 31)) - 1)) : 0)));
                    if (_414 >= 0)
                    {
                        _406 = _414;
                        break;
                    }
                    _417 = _410 + 1u;
                    _416 = Fwd_TileLightMask._m0[_417 + _364];
                    _413 = _414;
                    _408 = _416;
                    _410 = _417;
                    continue;
                }
                else
                {
                    _406 = _413;
                    break;
                }
            }
            uint _438 = uint(_406) + (_410 * 32u);
            int _441 = int(Fwd_TiledLightsShadeInfo._m0[_438].lightType);
            if ((_406 < 0) || (_441 > 4))
            {
                break;
            }
            if (((_441 == 1) && (_403 < 1.0)) && true)
            {
                float3 _464 = Fwd_TiledLightsShadeInfo._m0[_438].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _468 = dot(Fwd_TiledLightsShadeInfo._m0[_438].projectorMatrix[0u].xyz, _464);
                float _472 = dot(Fwd_TiledLightsShadeInfo._m0[_438].projectorMatrix[1u].xyz, _464);
                float _476 = dot(Fwd_TiledLightsShadeInfo._m0[_438].projectorMatrix[2u].xyz, _464);
                float3 _477 = float3(_468, _472, _476);
                float3 _588;
                float3 _589;
                float _590;
                if (((abs(_468) < 1.0) && (abs(_472) < 1.0)) && (abs(_476) < 1.0))
                {
                    float3 _488 = _477 * _477;
                    float3 _489 = _488.yzx;
                    float3 _490 = _488.zxy;
                    float3 _503 = (_477 * sqrt((float3(1.0) - ((_489 + _490) * 0.5)) + ((_489 * _490) * 0.3333333432674407958984375))) * 1.0;
                    float _509 = fast::clamp(fast::clamp(1.0 + dot(_503, -_503), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_438].attenuationParams)[1], 0.0, 1.0);
                    float _525 = (1.0 - _403) * (((_509 * _509) * (3.0 - (2.0 * _509))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_438].attenuationParams)[0]);
                    float _527 = float(Fwd_TiledLightsShadeInfo._m0[_438].resIndex & 65535u);
                    float4 _531 = float4(_233, _527);
                    float3 _541 = Fwd_TiledLightsShadeInfo._m0[_438].color.xyz * _525;
                    float3 _552 = fast::normalize(reflect(_365, _233));
                    float3 _558 = select((_464 + Fwd_TiledLightsShadeInfo._m0[_438].shadowMatrix[0u].xyz) / _552, (_464 + Fwd_TiledLightsShadeInfo._m0[_438].shadowMatrix[1u].xyz) / _552, _552 > float3(0.0));
                    float4 _571 = float4((-_464) + (_552 * precise::min(precise::min(_558.x, _558.y), _558.z)), _527);
                    float4 _575 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _571.xyz, uint(rint(_571.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_438].resIndex >> 24u) & 255u), _368)));
                    _588 = _398 + ((((float3(_575.xyz) * _377).xyz * _541) * _394) * Fwd_TiledLightsShadeInfo._m0[_438].color.w);
                    _589 = _401 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _531.xyz, uint(rint(_531.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_438].resIndex >> 16u) & 255u))).xyz).xyz * _541) * _387);
                    _590 = _403 + _525;
                }
                else
                {
                    _588 = _398;
                    _589 = _401;
                    _590 = _403;
                }
                _399 = _588;
                _402 = _589;
                _404 = _590;
            }
            else
            {
                _399 = _398;
                _402 = _401;
                _404 = _403;
            }
            _398 = _399;
            _401 = _402;
            _403 = _404;
            _405 = _406;
            _407 = _408;
            _409 = _410;
            continue;
        }
        float3 _594;
        float3 _596;
        _594 = _398;
        _596 = _401;
        uint _592;
        float3 _595;
        float3 _597;
        uint _599;
        int _601;
        uint _591 = _408;
        uint _598 = _410;
        int _600 = _406;
        for (;;)
        {
            if (_600 < 0)
            {
                break;
            }
            uint _618 = uint(_600) + (_598 * 32u);
            int _621 = int(Fwd_TiledLightsShadeInfo._m0[_618].lightType);
            float3 _632 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _633 = Fwd_TiledLightsShadeInfo._m0[_618].posRad.xyz - _632;
            float _636 = length(_633);
            if ((true && (_621 > 4)) && (_636 < Fwd_TiledLightsShadeInfo._m0[_618].posRad.w))
            {
                float3 _642 = fast::normalize(_633);
                float _651 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_618].posRad.w - _636) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_618].posRad.w), 0.0, 1.0);
                float _655 = 1.0 + (precise::max(_636 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_618].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_618].attenuationParams)[0]);
                float _658 = (_651 * _651) / (_655 * _655);
                float3 _659 = Fwd_TiledLightsShadeInfo._m0[_618].color.xyz * _658;
                float3 _756;
                bool _757;
                bool _758;
                if (_621 == 6)
                {
                    float3 _753;
                    bool _754;
                    bool _755;
                    if (_658 > 0.0)
                    {
                        float4 _717 = float4(_632, 1.0) * Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix;
                        float _718 = _717.w;
                        float2 _721 = _717.xy / float2(_718);
                        float _723 = _721.x;
                        float _724 = _721.y;
                        bool _730 = ((_718 < 0.0) || (precise::min(_723, _724) < 0.0)) || (precise::max(_723, _724) > 1.0);
                        float3 _747;
                        if (_730)
                        {
                            _747 = _659;
                        }
                        else
                        {
                            float3 _741 = float3(_723, _724, float(Fwd_TiledLightsShadeInfo._m0[_618].resIndex & 65535u));
                            _747 = _659 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _741.xy, uint(rint(_741.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_618].resIndex >> 16u) & 255u))).xxx;
                        }
                        _753 = _747;
                        _754 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_618].shadowParams)[0] > 0.0) ? true : false;
                        _755 = _730 ? true : false;
                    }
                    else
                    {
                        _753 = _659;
                        _754 = false;
                        _755 = false;
                    }
                    _756 = _753;
                    _757 = _754;
                    _758 = _755;
                }
                else
                {
                    bool _664 = _621 == 7;
                    bool _706;
                    if (_664)
                    {
                        float3 _667 = abs(_633);
                        float _668 = _667.x;
                        float _669 = _667.y;
                        float _671 = _667.z;
                        _706 = Fwd_TiledLightsShadeInfo._m0[_618].resIndex != uint((((int(_668 > _669) * int(_668 > _671)) * int(_633.x == _668)) + ((int(_668 <= _669) * int(_669 > _671)) * (2 + int(_633.y == _669)))) + ((int(_668 <= _671) * int(_669 <= _671)) * (4 + int(_633.z == _671))));
                    }
                    else
                    {
                        _706 = false;
                    }
                    _756 = _659;
                    _757 = _664 ? true : false;
                    _758 = _706;
                }
                float3 _1732;
                float3 _1733;
                if (!_758)
                {
                    float _773;
                    if (_757)
                    {
                        uint3 _768 = uint3(int3(_246, _247, int(Fwd_TiledLightsShadeInfo._m0[_618].shadowMaskIndex)));
                        _773 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_768.xy), uint(_768.z), 0u)).x;
                    }
                    else
                    {
                        _773 = 1.0;
                    }
                    float3 _774 = _756 * _773;
                    float _781 = fast::clamp(dot(_233, _642), 0.0, 1.0);
                    float3 _1725;
                    float3 _1726;
                    if (_621 == 8)
                    {
                        float _837 = float(Fwd_TiledLightsShadeInfo._m0[_618].resIndex & 65535u);
                        float3 _1723;
                        float3 _1724;
                        do
                        {
                            float3 _844 = float3(Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[0].z);
                            float3 _848 = float3(Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[1].z);
                            float3 _852 = float3(Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[2].z);
                            float3 _856 = float3(Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[3].z);
                            uint _858 = uint(Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[0].w);
                            bool _860 = Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[1].w != 0.0;
                            bool _862 = Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[2].w != 0.0;
                            float3 _872 = _844 - in.in_var_TEXCOORD3.xyz;
                            bool _874 = dot(_872, cross(_848 - _844, _856 - _844)) < 0.0;
                            bool _875 = !_860;
                            if (_874 && _875)
                            {
                                _1723 = float3(0.0);
                                _1724 = float3(0.0);
                                break;
                            }
                            float _881 = fast::clamp(dot(_233, _366), 0.0, 1.0);
                            float2 _886 = (float2(precise::max(_306, 0.0199999995529651641845703125), sqrt(1.0 - _881)) * 0.984375) + float2(0.0078125);
                            float4 _890 = LTCTex_1.sample(SampStateTrilinearClamp, _886, level(0.0));
                            float4 _894 = LTCTex_2.sample(SampStateTrilinearClamp, _886, level(0.0));
                            float3x3 _901 = float3x3(float3(_890.x, 0.0, _890.z), float3(0.0, 1.0, 0.0), float3(_890.y, 0.0, _890.w));
                            float3 _904 = fast::normalize(_366 - (_233 * _881));
                            float3 _905 = cross(_233, _904);
                            float3 _1713;
                            float3 _1714;
                            if (_858 == 1u)
                            {
                                float3x3 _1403 = float3x3(_904, _905, _233);
                                float3x3 _1404 = _1403 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1405 = _872 * _1404;
                                float3 _1406 = _848 - in.in_var_TEXCOORD3.xyz;
                                float3 _1407 = _1406 * _1404;
                                float3 _1408 = _852 - in.in_var_TEXCOORD3.xyz;
                                float3 _1410 = _856 - in.in_var_TEXCOORD3.xyz;
                                float3 _1411 = _1410 * _1404;
                                float3 _1454;
                                if (_862)
                                {
                                    float3 _1414 = _1407 - _1405;
                                    float3 _1415 = _1411 - _1405;
                                    float3 _1416 = cross(_1414, _1415);
                                    float _1417 = dot(_1416, _1416);
                                    float _1418 = dot(_1416, _1405);
                                    float3 _1422 = ((_1416 * _1418) / float3(_1417)) - _1405;
                                    float _1423 = dot(_1414, _1415);
                                    float _1425 = 1.0 / dot(_1414, _1414);
                                    float3 _1428 = _1415 - ((_1414 * _1423) * _1425);
                                    float _1431 = dot(_1428, _1422) / dot(_1428, _1428);
                                    float3 _1446 = float3(float2(0.125) + (float2((dot(_1414, _1422) * _1425) - ((_1423 * _1425) * _1431), _1431) * 0.75), _837);
                                    _1454 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1446.xy, uint(rint(_1446.z)), level(log(2048.0 * (abs(_1418) / powr(_1417, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1454 = float3(1.0);
                                }
                                float3 _1455 = fast::normalize(_1405);
                                float3 _1456 = fast::normalize(_1407);
                                float3 _1457 = fast::normalize(_1408 * _1404);
                                float3 _1458 = fast::normalize(_1411);
                                float _1459 = dot(_1455, _1456);
                                float _1460 = abs(_1459);
                                float _1468 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1460)) * _1460)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1460) * _1460));
                                float _1479 = dot(_1456, _1457);
                                float _1480 = abs(_1479);
                                float _1488 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1480)) * _1480)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1480) * _1480));
                                float _1500 = dot(_1457, _1458);
                                float _1501 = abs(_1500);
                                float _1509 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1501)) * _1501)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1501) * _1501));
                                float _1521 = dot(_1458, _1455);
                                float _1522 = abs(_1521);
                                float _1530 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1522)) * _1522)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1522) * _1522));
                                float3 _1541 = (((cross(_1455, _1456) * ((_1459 > 0.0) ? _1468 : ((0.5 * rsqrt(precise::max(1.0 - (_1459 * _1459), 1.0000000116860974230803549289703e-07))) - _1468))) + (cross(_1456, _1457) * ((_1479 > 0.0) ? _1488 : ((0.5 * rsqrt(precise::max(1.0 - (_1479 * _1479), 1.0000000116860974230803549289703e-07))) - _1488)))) + (cross(_1457, _1458) * ((_1500 > 0.0) ? _1509 : ((0.5 * rsqrt(precise::max(1.0 - (_1500 * _1500), 1.0000000116860974230803549289703e-07))) - _1509)))) + (cross(_1458, _1455) * ((_1521 > 0.0) ? _1530 : ((0.5 * rsqrt(precise::max(1.0 - (_1521 * _1521), 1.0000000116860974230803549289703e-07))) - _1530)));
                                float _1542 = length(_1541);
                                float _1543 = _1541.z;
                                float3x3 _1560 = _1403 * _901;
                                float3 _1561 = _872 * _1560;
                                float3 _1562 = _1406 * _1560;
                                float3 _1564 = _1410 * _1560;
                                float3 _1607;
                                if (_862)
                                {
                                    float3 _1567 = _1562 - _1561;
                                    float3 _1568 = _1564 - _1561;
                                    float3 _1569 = cross(_1567, _1568);
                                    float _1570 = dot(_1569, _1569);
                                    float _1571 = dot(_1569, _1561);
                                    float3 _1575 = ((_1569 * _1571) / float3(_1570)) - _1561;
                                    float _1576 = dot(_1567, _1568);
                                    float _1578 = 1.0 / dot(_1567, _1567);
                                    float3 _1581 = _1568 - ((_1567 * _1576) * _1578);
                                    float _1584 = dot(_1581, _1575) / dot(_1581, _1581);
                                    float3 _1599 = float3(float2(0.125) + (float2((dot(_1567, _1575) * _1578) - ((_1576 * _1578) * _1584), _1584) * 0.75), _837);
                                    _1607 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1599.xy, uint(rint(_1599.z)), level(log(2048.0 * (abs(_1571) / powr(_1570, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1607 = float3(1.0);
                                }
                                float3 _1608 = fast::normalize(_1561);
                                float3 _1609 = fast::normalize(_1562);
                                float3 _1610 = fast::normalize(_1408 * _1560);
                                float3 _1611 = fast::normalize(_1564);
                                float _1612 = dot(_1608, _1609);
                                float _1613 = abs(_1612);
                                float _1621 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1613)) * _1613)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1613) * _1613));
                                float _1632 = dot(_1609, _1610);
                                float _1633 = abs(_1632);
                                float _1641 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1633)) * _1633)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1633) * _1633));
                                float _1653 = dot(_1610, _1611);
                                float _1654 = abs(_1653);
                                float _1662 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1654)) * _1654)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1654) * _1654));
                                float _1674 = dot(_1611, _1608);
                                float _1675 = abs(_1674);
                                float _1683 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1675)) * _1675)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1675) * _1675));
                                float3 _1694 = (((cross(_1608, _1609) * ((_1612 > 0.0) ? _1621 : ((0.5 * rsqrt(precise::max(1.0 - (_1612 * _1612), 1.0000000116860974230803549289703e-07))) - _1621))) + (cross(_1609, _1610) * ((_1632 > 0.0) ? _1641 : ((0.5 * rsqrt(precise::max(1.0 - (_1632 * _1632), 1.0000000116860974230803549289703e-07))) - _1641)))) + (cross(_1610, _1611) * ((_1653 > 0.0) ? _1662 : ((0.5 * rsqrt(precise::max(1.0 - (_1653 * _1653), 1.0000000116860974230803549289703e-07))) - _1662)))) + (cross(_1611, _1608) * ((_1674 > 0.0) ? _1683 : ((0.5 * rsqrt(precise::max(1.0 - (_1674 * _1674), 1.0000000116860974230803549289703e-07))) - _1683)));
                                float _1695 = length(_1694);
                                float _1696 = _1694.z;
                                _1713 = float3(_1542 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_874 ? (-_1543) : _1543) / _1542) * 0.5) + 0.5, _1542) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1454;
                                _1714 = float3(_1695 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_874 ? (-_1696) : _1696) / _1695) * 0.5) + 0.5, _1695) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1607;
                            }
                            else
                            {
                                float3 _1401;
                                float3 _1402;
                                if (_858 == 2u)
                                {
                                    float3 _924;
                                    float3 _926;
                                    float3 _928;
                                    float3 _1163;
                                    do
                                    {
                                        float3x3 _917 = float3x3(_904, _905, _233);
                                        float3 _918 = _872 * _917;
                                        float3 _920 = (_848 - in.in_var_TEXCOORD3.xyz) * _917;
                                        float3 _922 = (_852 - in.in_var_TEXCOORD3.xyz) * _917;
                                        _924 = (_918 + _922) * 0.5;
                                        _926 = (_920 - _922) * 0.5;
                                        _928 = (_920 - _918) * 0.5;
                                        float3 _929 = _924 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _930 = _926 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _931 = _928 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _933 = dot(cross(_930, _931), _929);
                                        bool _934 = _933 < 9.9999999747524270787835121154785e-07;
                                        if (_875 && _934)
                                        {
                                            _1163 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_860 && _934) && (_933 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1163 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _944 = dot(_930, _930);
                                        float _945 = dot(_931, _931);
                                        float _946 = dot(_930, _931);
                                        float _948 = _944 * _945;
                                        float _1001;
                                        float _1002;
                                        float3 _1003;
                                        float3 _1004;
                                        if ((abs(_946) / sqrt(_948)) > 0.001000000047497451305389404296875)
                                        {
                                            float _961 = _944 + _945;
                                            float _966 = 2.0 * sqrt(((-_946) * _946) + _948);
                                            float _969 = 0.5 * sqrt(_961 - _966);
                                            float _972 = 0.5 * sqrt(_961 + _966);
                                            float _973 = _969 + _972;
                                            float _974 = _969 - _972;
                                            float _975 = _973 * _973;
                                            float _976 = _974 * _974;
                                            float3 _995;
                                            float3 _996;
                                            if (_944 > _945)
                                            {
                                                float3 _988 = _930 * _946;
                                                _995 = _988 + (_931 * (_976 - _944));
                                                _996 = _988 + (_931 * (_975 - _944));
                                            }
                                            else
                                            {
                                                float3 _981 = _931 * _946;
                                                _995 = _981 + (_930 * (_976 - _945));
                                                _996 = _981 + (_930 * (_975 - _945));
                                            }
                                            _1001 = 1.0 / _976;
                                            _1002 = 1.0 / _975;
                                            _1003 = fast::normalize(_995);
                                            _1004 = fast::normalize(_996);
                                        }
                                        else
                                        {
                                            float _955 = 1.0 / _944;
                                            float _956 = 1.0 / _945;
                                            _1001 = _956;
                                            _1002 = _955;
                                            _1003 = _931 * sqrt(_956);
                                            _1004 = _930 * sqrt(_955);
                                        }
                                        float3 _1005 = cross(_1004, _1003);
                                        float3 _1011;
                                        if (dot(_929, _1005) < 0.0)
                                        {
                                            _1011 = _1005 * (-1.0);
                                        }
                                        else
                                        {
                                            _1011 = _1005;
                                        }
                                        float _1012 = dot(_1011, _929);
                                        float _1014 = dot(_1004, _929) / _1012;
                                        float _1016 = dot(_1003, _929) / _1012;
                                        float _1017 = _1012 * _1012;
                                        float _1018 = _1002 * _1017;
                                        float _1019 = _1001 * _1017;
                                        float _1020 = _1018 * _1019;
                                        float _1022 = 1.0 + (_1014 * _1014);
                                        float _1023 = _1016 * _1016;
                                        float4 _1033 = float4(_1020, ((_1020 * (_1022 + _1023)) - _1018) - _1019, (1.0 - (_1018 * _1022)) - (_1019 * (1.0 + _1023)), 1.0);
                                        float2 _1035 = _1033.yz * float2(0.3333333432674407958984375);
                                        float _1037 = _1035.y;
                                        float _1038 = _1035.x;
                                        float _1039 = -_1037;
                                        float _1041 = (_1039 * _1037) + _1038;
                                        float _1042 = -_1038;
                                        float _1044 = (_1042 * _1037) + _1020;
                                        float _1047 = dot(float2(_1037, _1042), float4(_1033.x, _1035.x, _1035.y, _1033.w).xy);
                                        float _1057 = sqrt(dot(float2(4.0 * _1041, -_1044), float3(_1041, _1044, _1047).zy));
                                        float _1060 = precise::atan2(_1057, -((((-2.0) * _1037) * _1041) + _1044)) * 0.3333333432674407958984375;
                                        float _1063 = 2.0 * sqrt(-_1041);
                                        float _1065 = _1063 * cos(_1060);
                                        float _1068 = _1063 * cos(_1060 + 2.0943334102630615234375);
                                        float _1073 = (((_1065 + _1068) > (2.0 * _1037)) ? _1065 : _1068) - _1037;
                                        float _1074 = -_1020;
                                        float _1076 = 2.0 * _1038;
                                        float _1082 = precise::atan2(_1020 * _1057, -((_1074 * _1044) + (_1076 * _1047))) * 0.3333333432674407958984375;
                                        float _1085 = 2.0 * sqrt(-_1047);
                                        float _1087 = _1085 * cos(_1082);
                                        float _1090 = _1085 * cos(_1082 + 2.0943334102630615234375);
                                        float _1094 = (((_1087 + _1090) < _1076) ? _1087 : _1090) + _1038;
                                        float _1097 = ((-_1073) * _1094) - _1074;
                                        float _1105 = _1074 / _1094;
                                        float _1106 = ((_1038 * _1097) - (_1037 * (_1073 * _1074))) / ((_1039 * _1097) + (_1038 * _1094));
                                        float3 _1107 = float3(_1105, _1106, _1073);
                                        float3 _1122;
                                        if ((_1105 < _1106) && (_1105 < _1073))
                                        {
                                            _1122 = _1107.yxz;
                                        }
                                        else
                                        {
                                            float3 _1120;
                                            if ((_1073 < _1105) && (_1073 < _1106))
                                            {
                                                _1120 = _1107.xzy;
                                            }
                                            else
                                            {
                                                _1120 = _1107;
                                            }
                                            _1122 = _1120;
                                        }
                                        float _1137 = -_1122.y;
                                        float _1139 = sqrt(_1137 / _1122.z);
                                        float _1141 = sqrt(_1137 / _1122.x);
                                        float _1149 = (_1139 * _1141) * rsqrt((1.0 + (_1139 * _1139)) * (1.0 + (_1141 * _1141)));
                                        _1163 = float3(_1149 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1018 * _1014) / (_1018 - _1122.y), (_1019 * _1016) / (_1019 - _1122.y), 1.0) * transpose(float3x3(_1004, _1003, _1011))).z * 0.5) + 0.5, _1149) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1400;
                                    do
                                    {
                                        float3 _1166 = _924 * _901;
                                        float3 _1167 = _926 * _901;
                                        float3 _1168 = _928 * _901;
                                        float _1170 = dot(cross(_1167, _1168), _1166);
                                        bool _1171 = _1170 < 9.9999999747524270787835121154785e-07;
                                        if (_875 && _1171)
                                        {
                                            _1400 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_860 && _1171) && (_1170 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1400 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1181 = dot(_1167, _1167);
                                        float _1182 = dot(_1168, _1168);
                                        float _1183 = dot(_1167, _1168);
                                        float _1185 = _1181 * _1182;
                                        float _1238;
                                        float _1239;
                                        float3 _1240;
                                        float3 _1241;
                                        if ((abs(_1183) / sqrt(_1185)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1198 = _1181 + _1182;
                                            float _1203 = 2.0 * sqrt(((-_1183) * _1183) + _1185);
                                            float _1206 = 0.5 * sqrt(_1198 - _1203);
                                            float _1209 = 0.5 * sqrt(_1198 + _1203);
                                            float _1210 = _1206 + _1209;
                                            float _1211 = _1206 - _1209;
                                            float _1212 = _1210 * _1210;
                                            float _1213 = _1211 * _1211;
                                            float3 _1232;
                                            float3 _1233;
                                            if (_1181 > _1182)
                                            {
                                                float3 _1225 = _1167 * _1183;
                                                _1232 = _1225 + (_1168 * (_1213 - _1181));
                                                _1233 = _1225 + (_1168 * (_1212 - _1181));
                                            }
                                            else
                                            {
                                                float3 _1218 = _1168 * _1183;
                                                _1232 = _1218 + (_1167 * (_1213 - _1182));
                                                _1233 = _1218 + (_1167 * (_1212 - _1182));
                                            }
                                            _1238 = 1.0 / _1213;
                                            _1239 = 1.0 / _1212;
                                            _1240 = fast::normalize(_1232);
                                            _1241 = fast::normalize(_1233);
                                        }
                                        else
                                        {
                                            float _1192 = 1.0 / _1181;
                                            float _1193 = 1.0 / _1182;
                                            _1238 = _1193;
                                            _1239 = _1192;
                                            _1240 = _1168 * sqrt(_1193);
                                            _1241 = _1167 * sqrt(_1192);
                                        }
                                        float3 _1242 = cross(_1241, _1240);
                                        float3 _1248;
                                        if (dot(_1166, _1242) < 0.0)
                                        {
                                            _1248 = _1242 * (-1.0);
                                        }
                                        else
                                        {
                                            _1248 = _1242;
                                        }
                                        float _1249 = dot(_1248, _1166);
                                        float _1251 = dot(_1241, _1166) / _1249;
                                        float _1253 = dot(_1240, _1166) / _1249;
                                        float _1254 = _1249 * _1249;
                                        float _1255 = _1239 * _1254;
                                        float _1256 = _1238 * _1254;
                                        float _1257 = _1255 * _1256;
                                        float _1259 = 1.0 + (_1251 * _1251);
                                        float _1260 = _1253 * _1253;
                                        float4 _1270 = float4(_1257, ((_1257 * (_1259 + _1260)) - _1255) - _1256, (1.0 - (_1255 * _1259)) - (_1256 * (1.0 + _1260)), 1.0);
                                        float2 _1272 = _1270.yz * float2(0.3333333432674407958984375);
                                        float _1276 = -_1272.y;
                                        float _1278 = (_1276 * _1272.y) + _1272.x;
                                        float _1279 = -_1272.x;
                                        float _1281 = (_1279 * _1272.y) + _1257;
                                        float _1284 = dot(float2(_1272.y, _1279), float4(_1270.x, _1272.x, _1272.y, _1270.w).xy);
                                        float _1294 = sqrt(dot(float2(4.0 * _1278, -_1281), float3(_1278, _1281, _1284).zy));
                                        float _1297 = precise::atan2(_1294, -((((-2.0) * _1272.y) * _1278) + _1281)) * 0.3333333432674407958984375;
                                        float _1300 = 2.0 * sqrt(-_1278);
                                        float _1302 = _1300 * cos(_1297);
                                        float _1305 = _1300 * cos(_1297 + 2.0943334102630615234375);
                                        float _1310 = (((_1302 + _1305) > (2.0 * _1272.y)) ? _1302 : _1305) - _1272.y;
                                        float _1311 = -_1257;
                                        float _1313 = 2.0 * _1272.x;
                                        float _1319 = precise::atan2(_1257 * _1294, -((_1311 * _1281) + (_1313 * _1284))) * 0.3333333432674407958984375;
                                        float _1322 = 2.0 * sqrt(-_1284);
                                        float _1324 = _1322 * cos(_1319);
                                        float _1327 = _1322 * cos(_1319 + 2.0943334102630615234375);
                                        float _1331 = (((_1324 + _1327) < _1313) ? _1324 : _1327) + _1272.x;
                                        float _1334 = ((-_1310) * _1331) - _1311;
                                        float _1342 = _1311 / _1331;
                                        float _1343 = ((_1272.x * _1334) - (_1272.y * (_1310 * _1311))) / ((_1276 * _1334) + (_1272.x * _1331));
                                        float3 _1344 = float3(_1342, _1343, _1310);
                                        float3 _1359;
                                        if ((_1342 < _1343) && (_1342 < _1310))
                                        {
                                            _1359 = _1344.yxz;
                                        }
                                        else
                                        {
                                            float3 _1357;
                                            if ((_1310 < _1342) && (_1310 < _1343))
                                            {
                                                _1357 = _1344.xzy;
                                            }
                                            else
                                            {
                                                _1357 = _1344;
                                            }
                                            _1359 = _1357;
                                        }
                                        float _1374 = -_1359.y;
                                        float _1376 = sqrt(_1374 / _1359.z);
                                        float _1378 = sqrt(_1374 / _1359.x);
                                        float _1386 = (_1376 * _1378) * rsqrt((1.0 + (_1376 * _1376)) * (1.0 + (_1378 * _1378)));
                                        _1400 = float3(_1386 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1255 * _1251) / (_1255 - _1359.y), (_1256 * _1253) / (_1256 - _1359.y), 1.0) * transpose(float3x3(_1241, _1240, _1248))).z * 0.5) + 0.5, _1386) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1401 = _1163;
                                    _1402 = _1400;
                                }
                                else
                                {
                                    _1401 = float3(0.0);
                                    _1402 = float3(0.0);
                                }
                                _1713 = _1401;
                                _1714 = _1402;
                            }
                            _1723 = _1713;
                            _1724 = _1714 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_618].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _233), 0.0, 1.0)) * _894.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _894.y));
                            break;
                        } while(false);
                        _1725 = _1723;
                        _1726 = _1724;
                    }
                    else
                    {
                        float3 _787 = fast::normalize(_262 + _642);
                        float3 _790 = float3(_781);
                        float3 _791 = float3(fast::clamp(dot(_262, _787), 0.0, 1.0));
                        float3 _795 = _281 + (((_791 * 2.0) * _791) * _267);
                        float _796 = _795.x;
                        float3 _797 = float3(1.0) - _790;
                        float _798 = _797.x;
                        float3 _809;
                        _809.x = (_790 * ((mix(1.0, _796, (((_798 * _798) * _798) * _798) * _798) * mix(1.0, _796, _299)) * _280)).x;
                        float _811 = fast::clamp(dot(_233, _787), 0.0, 1.0);
                        float _815 = (((_811 * _308) - _811) * _811) + 1.0;
                        _1725 = _809;
                        _1726 = (mix(PER_MATERIAL.MatSpecColor.xyz, _337, float3(powr(1.0 - fast::clamp(dot(_642, _787), 0.0, 1.0), 5.0))) * ((_308 / (_815 * _815)) * (0.5 / ((_781 * _322) + (_274 * sqrt(((((-_781) * _308) + _781) * _781) + _308)))))) * _781;
                    }
                    _1732 = _594 + (_1726 * _774);
                    _1733 = _596 + (_774 * _1725.x);
                }
                else
                {
                    _1732 = _594;
                    _1733 = _596;
                }
                _595 = _1732;
                _597 = _1733;
            }
            else
            {
                _595 = _594;
                _597 = _596;
            }
            _592 = _591;
            _599 = _598;
            int _1736;
            uint _1738;
            uint _1739;
            int _1735 = _600;
            for (;;)
            {
                if (_599 < 8u)
                {
                    _1736 = int(spvFindLSB(_592 & uint((_1735 < 31) ? (~((1 << ((_1735 + 1) & 31)) - 1)) : 0)));
                    if (_1736 >= 0)
                    {
                        _601 = _1736;
                        break;
                    }
                    _1739 = _599 + 1u;
                    _1738 = Fwd_TileLightMask._m0[_1739 + _364];
                    _1735 = _1736;
                    _592 = _1738;
                    _599 = _1739;
                    continue;
                }
                else
                {
                    _601 = _1735;
                    break;
                }
            }
            _591 = _592;
            _594 = _595;
            _596 = _597;
            _598 = _599;
            _600 = _601;
            continue;
        }
        float3 _612 = ((_596 * ((PER_MATERIAL.MatDifColor.xyz * _227.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _594) + _197;
        float4 _613 = float4(_612.x, _612.y, _612.z, float4(0.0).w);
        _613.w = 1.0;
        _1758 = float4(_613.x, _613.y, _613.z, _613.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1758;
    return out;
}

