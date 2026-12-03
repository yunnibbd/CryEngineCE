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

constant float3 _158 = {};
constant float3 _159 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> specularTex [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(6)]], texture2d<float> LTCTex_1 [[texture(7)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(8)]], texture2d_array<float> Fwd_SpotTexArray [[texture(9)]], texture2d<float> Fwd_RandomRotations [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1780;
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
            _1780 = float4(_200.x, _200.y, _200.z, float4(0.0).w);
            break;
        }
        float4 _219 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _220 = float3(_219.y, _219.x, _158.z);
        float2 _221 = _219.yx;
        _220.z = sqrt(fast::clamp(1.0 + dot(_221, -_221), 0.0, 1.0));
        float4 _234 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _236 = PER_MATERIAL.MatSpecColor.w * _234.x;
        float4 _242 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _250 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _252 = PER_MATERIAL.MatSpecColor.xyz * _250.xyz;
        float3 _255 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _220);
        float2 _260 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _265 = _260 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _268 = int(_265.x);
        int _269 = int(_265.y);
        int3 _271 = int4(_268, _269, 0, 0).xyz;
        float3 _282 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_271.xy), uint(_271.z), 0).x);
        float3 _284 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _286 = fast::clamp(dot(_255, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _288 = 1.0 - precise::min(_236, 1.0);
        float _289 = _288 * _288;
        float3 _291 = fast::normalize(_284 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _295 = abs(dot(_255, _284));
        float _296 = _295 + 9.9999997473787516355514526367188e-06;
        float3 _297 = float3(_286);
        float3 _299 = float3(fast::clamp(dot(_284, _291), 0.0, 1.0));
        float _302 = mix(1.0, 0.662251651287078857421875, _289);
        float3 _303 = float3(0.5 * _289);
        float3 _307 = _303 + (((_299 * 2.0) * _299) * _289);
        float _308 = _307.x;
        float3 _309 = float3(1.0) - _297;
        float _310 = _309.x;
        float3 _316 = float3(1.0) - precise::max(float3(_296), float3(0.100000001490116119384765625));
        float _317 = _316.x;
        float _321 = (((_317 * _317) * _317) * _317) * _317;
        float _327 = 1.0 - _236;
        float _328 = _327 * _327;
        float _329 = precise::max(_328, 0.001000000047497451305389404296875);
        float _330 = _329 * _329;
        float _332 = fast::clamp(dot(_255, _291), 0.0, 1.0);
        float _336 = (((_332 * _330) - _332) * _332) + 1.0;
        float _344 = sqrt((((((-9.9999997473787516355514526367188e-06) - _295) * _330) + _296) * _296) + _330);
        float3 _359 = float3(fast::clamp(dot(_252, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _373 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _375 = _373.x;
        uint _386 = ((uint(_260.y * float(_373.y)) * _375) + uint(_260.x * float(_375))) * 8u;
        float3 _387 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _388 = -_387;
        float _390 = 6.0 - (_236 * 6.0);
        float _392 = fast::clamp(dot(_388, _255), 0.0, 1.0);
        float4 _396 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_392, _236), level(0.0));
        float3 _399 = mix(_396.xxx, _396.yyy, _252);
        float4 _402 = Fwd_RandomRotations.read(uint2(uint2(_265)), 0u);
        float _403 = _402.w;
        float _405 = fast::clamp(1.0 - _403, 0.0, 1.0);
        float _408 = fast::clamp(1.0 - (_403 * 1.5), 0.0, 1.0);
        float _409 = _405 * _405;
        float _411 = precise::max(_408 * _408, 0.300000011920928955078125);
        float _416 = fast::clamp((powr(_392 + _411, _236) - 1.0) + _411, 0.0, 1.0);
        float3 _420;
        float3 _423;
        _420 = ((mix(_252, _359, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _291), 0.0, 1.0), 5.0))) * ((_330 / (_336 * _336)) * (0.5 / ((_286 * _344) + (_296 * sqrt(((((-_286) * _330) + _286) * _286) + _330)))))) * _286) * _282;
        _423 = _282 * (_297 * ((mix(1.0, _308, (((_310 * _310) * _310) * _310) * _310) * mix(1.0, _308, _321)) * _302)).x;
        float3 _421;
        float3 _424;
        float _426;
        int _428;
        uint _430;
        uint _432;
        int _435;
        float _425 = 0.0;
        int _427 = -1;
        uint _429 = Fwd_TileLightMask._m0[_386];
        uint _431 = 0u;
        for (;;)
        {
            _435 = _427;
            _430 = _429;
            _432 = _431;
            int _436;
            uint _438;
            uint _439;
            for (;;)
            {
                if (_432 < 8u)
                {
                    _436 = int(spvFindLSB(_430 & uint((_435 < 31) ? (~((1 << ((_435 + 1) & 31)) - 1)) : 0)));
                    if (_436 >= 0)
                    {
                        _428 = _436;
                        break;
                    }
                    _439 = _432 + 1u;
                    _438 = Fwd_TileLightMask._m0[_439 + _386];
                    _435 = _436;
                    _430 = _438;
                    _432 = _439;
                    continue;
                }
                else
                {
                    _428 = _435;
                    break;
                }
            }
            uint _460 = uint(_428) + (_432 * 32u);
            int _463 = int(Fwd_TiledLightsShadeInfo._m0[_460].lightType);
            if ((_428 < 0) || (_463 > 4))
            {
                break;
            }
            if (((_463 == 1) && (_425 < 1.0)) && true)
            {
                float3 _486 = Fwd_TiledLightsShadeInfo._m0[_460].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _490 = dot(Fwd_TiledLightsShadeInfo._m0[_460].projectorMatrix[0u].xyz, _486);
                float _494 = dot(Fwd_TiledLightsShadeInfo._m0[_460].projectorMatrix[1u].xyz, _486);
                float _498 = dot(Fwd_TiledLightsShadeInfo._m0[_460].projectorMatrix[2u].xyz, _486);
                float3 _499 = float3(_490, _494, _498);
                float3 _610;
                float3 _611;
                float _612;
                if (((abs(_490) < 1.0) && (abs(_494) < 1.0)) && (abs(_498) < 1.0))
                {
                    float3 _510 = _499 * _499;
                    float3 _511 = _510.yzx;
                    float3 _512 = _510.zxy;
                    float3 _525 = (_499 * sqrt((float3(1.0) - ((_511 + _512) * 0.5)) + ((_511 * _512) * 0.3333333432674407958984375))) * 1.0;
                    float _531 = fast::clamp(fast::clamp(1.0 + dot(_525, -_525), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_460].attenuationParams)[1], 0.0, 1.0);
                    float _547 = (1.0 - _425) * (((_531 * _531) * (3.0 - (2.0 * _531))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_460].attenuationParams)[0]);
                    float _549 = float(Fwd_TiledLightsShadeInfo._m0[_460].resIndex & 65535u);
                    float4 _553 = float4(_255, _549);
                    float3 _563 = Fwd_TiledLightsShadeInfo._m0[_460].color.xyz * _547;
                    float3 _574 = fast::normalize(reflect(_387, _255));
                    float3 _580 = select((_486 + Fwd_TiledLightsShadeInfo._m0[_460].shadowMatrix[0u].xyz) / _574, (_486 + Fwd_TiledLightsShadeInfo._m0[_460].shadowMatrix[1u].xyz) / _574, _574 > float3(0.0));
                    float4 _593 = float4((-_486) + (_574 * precise::min(precise::min(_580.x, _580.y), _580.z)), _549);
                    float4 _597 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _593.xyz, uint(rint(_593.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_460].resIndex >> 24u) & 255u), _390)));
                    _610 = _420 + ((((float3(_597.xyz) * _399).xyz * _563) * _416) * Fwd_TiledLightsShadeInfo._m0[_460].color.w);
                    _611 = _423 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _553.xyz, uint(rint(_553.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_460].resIndex >> 16u) & 255u))).xyz).xyz * _563) * _409);
                    _612 = _425 + _547;
                }
                else
                {
                    _610 = _420;
                    _611 = _423;
                    _612 = _425;
                }
                _421 = _610;
                _424 = _611;
                _426 = _612;
            }
            else
            {
                _421 = _420;
                _424 = _423;
                _426 = _425;
            }
            _420 = _421;
            _423 = _424;
            _425 = _426;
            _427 = _428;
            _429 = _430;
            _431 = _432;
            continue;
        }
        float3 _616;
        float3 _618;
        _616 = _420;
        _618 = _423;
        uint _614;
        float3 _617;
        float3 _619;
        uint _621;
        int _623;
        uint _613 = _430;
        uint _620 = _432;
        int _622 = _428;
        for (;;)
        {
            if (_622 < 0)
            {
                break;
            }
            uint _640 = uint(_622) + (_620 * 32u);
            int _643 = int(Fwd_TiledLightsShadeInfo._m0[_640].lightType);
            float3 _654 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _655 = Fwd_TiledLightsShadeInfo._m0[_640].posRad.xyz - _654;
            float _658 = length(_655);
            if ((true && (_643 > 4)) && (_658 < Fwd_TiledLightsShadeInfo._m0[_640].posRad.w))
            {
                float3 _664 = fast::normalize(_655);
                float _673 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_640].posRad.w - _658) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_640].posRad.w), 0.0, 1.0);
                float _677 = 1.0 + (precise::max(_658 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_640].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_640].attenuationParams)[0]);
                float _680 = (_673 * _673) / (_677 * _677);
                float3 _681 = Fwd_TiledLightsShadeInfo._m0[_640].color.xyz * _680;
                float3 _778;
                bool _779;
                bool _780;
                if (_643 == 6)
                {
                    float3 _775;
                    bool _776;
                    bool _777;
                    if (_680 > 0.0)
                    {
                        float4 _739 = float4(_654, 1.0) * Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix;
                        float _740 = _739.w;
                        float2 _743 = _739.xy / float2(_740);
                        float _745 = _743.x;
                        float _746 = _743.y;
                        bool _752 = ((_740 < 0.0) || (precise::min(_745, _746) < 0.0)) || (precise::max(_745, _746) > 1.0);
                        float3 _769;
                        if (_752)
                        {
                            _769 = _681;
                        }
                        else
                        {
                            float3 _763 = float3(_745, _746, float(Fwd_TiledLightsShadeInfo._m0[_640].resIndex & 65535u));
                            _769 = _681 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _763.xy, uint(rint(_763.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_640].resIndex >> 16u) & 255u))).xxx;
                        }
                        _775 = _769;
                        _776 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_640].shadowParams)[0] > 0.0) ? true : false;
                        _777 = _752 ? true : false;
                    }
                    else
                    {
                        _775 = _681;
                        _776 = false;
                        _777 = false;
                    }
                    _778 = _775;
                    _779 = _776;
                    _780 = _777;
                }
                else
                {
                    bool _686 = _643 == 7;
                    bool _728;
                    if (_686)
                    {
                        float3 _689 = abs(_655);
                        float _690 = _689.x;
                        float _691 = _689.y;
                        float _693 = _689.z;
                        _728 = Fwd_TiledLightsShadeInfo._m0[_640].resIndex != uint((((int(_690 > _691) * int(_690 > _693)) * int(_655.x == _690)) + ((int(_690 <= _691) * int(_691 > _693)) * (2 + int(_655.y == _691)))) + ((int(_690 <= _693) * int(_691 <= _693)) * (4 + int(_655.z == _693))));
                    }
                    else
                    {
                        _728 = false;
                    }
                    _778 = _681;
                    _779 = _686 ? true : false;
                    _780 = _728;
                }
                float3 _1754;
                float3 _1755;
                if (!_780)
                {
                    float _795;
                    if (_779)
                    {
                        uint3 _790 = uint3(int3(_268, _269, int(Fwd_TiledLightsShadeInfo._m0[_640].shadowMaskIndex)));
                        _795 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_790.xy), uint(_790.z), 0u)).x;
                    }
                    else
                    {
                        _795 = 1.0;
                    }
                    float3 _796 = _778 * _795;
                    float _803 = fast::clamp(dot(_255, _664), 0.0, 1.0);
                    float3 _1747;
                    float3 _1748;
                    if (_643 == 8)
                    {
                        float _859 = float(Fwd_TiledLightsShadeInfo._m0[_640].resIndex & 65535u);
                        float3 _1745;
                        float3 _1746;
                        do
                        {
                            float3 _866 = float3(Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[0].z);
                            float3 _870 = float3(Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[1].z);
                            float3 _874 = float3(Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[2].z);
                            float3 _878 = float3(Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[3].z);
                            uint _880 = uint(Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[0].w);
                            bool _882 = Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[1].w != 0.0;
                            bool _884 = Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[2].w != 0.0;
                            float3 _894 = _866 - in.in_var_TEXCOORD3.xyz;
                            bool _896 = dot(_894, cross(_870 - _866, _878 - _866)) < 0.0;
                            bool _897 = !_882;
                            if (_896 && _897)
                            {
                                _1745 = float3(0.0);
                                _1746 = float3(0.0);
                                break;
                            }
                            float _903 = fast::clamp(dot(_255, _388), 0.0, 1.0);
                            float2 _908 = (float2(precise::max(_328, 0.0199999995529651641845703125), sqrt(1.0 - _903)) * 0.984375) + float2(0.0078125);
                            float4 _912 = LTCTex_1.sample(SampStateTrilinearClamp, _908, level(0.0));
                            float4 _916 = LTCTex_2.sample(SampStateTrilinearClamp, _908, level(0.0));
                            float3x3 _923 = float3x3(float3(_912.x, 0.0, _912.z), float3(0.0, 1.0, 0.0), float3(_912.y, 0.0, _912.w));
                            float3 _926 = fast::normalize(_388 - (_255 * _903));
                            float3 _927 = cross(_255, _926);
                            float3 _1735;
                            float3 _1736;
                            if (_880 == 1u)
                            {
                                float3x3 _1425 = float3x3(_926, _927, _255);
                                float3x3 _1426 = _1425 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1427 = _894 * _1426;
                                float3 _1428 = _870 - in.in_var_TEXCOORD3.xyz;
                                float3 _1429 = _1428 * _1426;
                                float3 _1430 = _874 - in.in_var_TEXCOORD3.xyz;
                                float3 _1432 = _878 - in.in_var_TEXCOORD3.xyz;
                                float3 _1433 = _1432 * _1426;
                                float3 _1476;
                                if (_884)
                                {
                                    float3 _1436 = _1429 - _1427;
                                    float3 _1437 = _1433 - _1427;
                                    float3 _1438 = cross(_1436, _1437);
                                    float _1439 = dot(_1438, _1438);
                                    float _1440 = dot(_1438, _1427);
                                    float3 _1444 = ((_1438 * _1440) / float3(_1439)) - _1427;
                                    float _1445 = dot(_1436, _1437);
                                    float _1447 = 1.0 / dot(_1436, _1436);
                                    float3 _1450 = _1437 - ((_1436 * _1445) * _1447);
                                    float _1453 = dot(_1450, _1444) / dot(_1450, _1450);
                                    float3 _1468 = float3(float2(0.125) + (float2((dot(_1436, _1444) * _1447) - ((_1445 * _1447) * _1453), _1453) * 0.75), _859);
                                    _1476 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1468.xy, uint(rint(_1468.z)), level(log(2048.0 * (abs(_1440) / powr(_1439, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1476 = float3(1.0);
                                }
                                float3 _1477 = fast::normalize(_1427);
                                float3 _1478 = fast::normalize(_1429);
                                float3 _1479 = fast::normalize(_1430 * _1426);
                                float3 _1480 = fast::normalize(_1433);
                                float _1481 = dot(_1477, _1478);
                                float _1482 = abs(_1481);
                                float _1490 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1482)) * _1482)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1482) * _1482));
                                float _1501 = dot(_1478, _1479);
                                float _1502 = abs(_1501);
                                float _1510 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1502)) * _1502)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1502) * _1502));
                                float _1522 = dot(_1479, _1480);
                                float _1523 = abs(_1522);
                                float _1531 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1523)) * _1523)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1523) * _1523));
                                float _1543 = dot(_1480, _1477);
                                float _1544 = abs(_1543);
                                float _1552 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1544)) * _1544)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1544) * _1544));
                                float3 _1563 = (((cross(_1477, _1478) * ((_1481 > 0.0) ? _1490 : ((0.5 * rsqrt(precise::max(1.0 - (_1481 * _1481), 1.0000000116860974230803549289703e-07))) - _1490))) + (cross(_1478, _1479) * ((_1501 > 0.0) ? _1510 : ((0.5 * rsqrt(precise::max(1.0 - (_1501 * _1501), 1.0000000116860974230803549289703e-07))) - _1510)))) + (cross(_1479, _1480) * ((_1522 > 0.0) ? _1531 : ((0.5 * rsqrt(precise::max(1.0 - (_1522 * _1522), 1.0000000116860974230803549289703e-07))) - _1531)))) + (cross(_1480, _1477) * ((_1543 > 0.0) ? _1552 : ((0.5 * rsqrt(precise::max(1.0 - (_1543 * _1543), 1.0000000116860974230803549289703e-07))) - _1552)));
                                float _1564 = length(_1563);
                                float3x3 _1582 = _1425 * _923;
                                float3 _1583 = _894 * _1582;
                                float3 _1584 = _1428 * _1582;
                                float3 _1586 = _1432 * _1582;
                                float3 _1629;
                                if (_884)
                                {
                                    float3 _1589 = _1584 - _1583;
                                    float3 _1590 = _1586 - _1583;
                                    float3 _1591 = cross(_1589, _1590);
                                    float _1592 = dot(_1591, _1591);
                                    float _1593 = dot(_1591, _1583);
                                    float3 _1597 = ((_1591 * _1593) / float3(_1592)) - _1583;
                                    float _1598 = dot(_1589, _1590);
                                    float _1600 = 1.0 / dot(_1589, _1589);
                                    float3 _1603 = _1590 - ((_1589 * _1598) * _1600);
                                    float _1606 = dot(_1603, _1597) / dot(_1603, _1603);
                                    float3 _1621 = float3(float2(0.125) + (float2((dot(_1589, _1597) * _1600) - ((_1598 * _1600) * _1606), _1606) * 0.75), _859);
                                    _1629 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1621.xy, uint(rint(_1621.z)), level(log(2048.0 * (abs(_1593) / powr(_1592, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1629 = float3(1.0);
                                }
                                float3 _1630 = fast::normalize(_1583);
                                float3 _1631 = fast::normalize(_1584);
                                float3 _1632 = fast::normalize(_1430 * _1582);
                                float3 _1633 = fast::normalize(_1586);
                                float _1634 = dot(_1630, _1631);
                                float _1635 = abs(_1634);
                                float _1643 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1635)) * _1635)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1635) * _1635));
                                float _1654 = dot(_1631, _1632);
                                float _1655 = abs(_1654);
                                float _1663 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1655)) * _1655)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1655) * _1655));
                                float _1675 = dot(_1632, _1633);
                                float _1676 = abs(_1675);
                                float _1684 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1676)) * _1676)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1676) * _1676));
                                float _1696 = dot(_1633, _1630);
                                float _1697 = abs(_1696);
                                float _1705 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1697)) * _1697)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1697) * _1697));
                                float3 _1716 = (((cross(_1630, _1631) * ((_1634 > 0.0) ? _1643 : ((0.5 * rsqrt(precise::max(1.0 - (_1634 * _1634), 1.0000000116860974230803549289703e-07))) - _1643))) + (cross(_1631, _1632) * ((_1654 > 0.0) ? _1663 : ((0.5 * rsqrt(precise::max(1.0 - (_1654 * _1654), 1.0000000116860974230803549289703e-07))) - _1663)))) + (cross(_1632, _1633) * ((_1675 > 0.0) ? _1684 : ((0.5 * rsqrt(precise::max(1.0 - (_1675 * _1675), 1.0000000116860974230803549289703e-07))) - _1684)))) + (cross(_1633, _1630) * ((_1696 > 0.0) ? _1705 : ((0.5 * rsqrt(precise::max(1.0 - (_1696 * _1696), 1.0000000116860974230803549289703e-07))) - _1705)));
                                float _1717 = length(_1716);
                                float _1718 = _1716.z;
                                _1735 = float3(_1564 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_896 ? (-_1563.z) : _1563.z) / _1564) * 0.5) + 0.5, _1564) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1476;
                                _1736 = float3(_1717 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_896 ? (-_1718) : _1718) / _1717) * 0.5) + 0.5, _1717) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1629;
                            }
                            else
                            {
                                float3 _1423;
                                float3 _1424;
                                if (_880 == 2u)
                                {
                                    float3 _946;
                                    float3 _948;
                                    float3 _950;
                                    float3 _1185;
                                    do
                                    {
                                        float3x3 _939 = float3x3(_926, _927, _255);
                                        float3 _940 = _894 * _939;
                                        float3 _942 = (_870 - in.in_var_TEXCOORD3.xyz) * _939;
                                        float3 _944 = (_874 - in.in_var_TEXCOORD3.xyz) * _939;
                                        _946 = (_940 + _944) * 0.5;
                                        _948 = (_942 - _944) * 0.5;
                                        _950 = (_942 - _940) * 0.5;
                                        float3 _951 = _946 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _952 = _948 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _953 = _950 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _955 = dot(cross(_952, _953), _951);
                                        bool _956 = _955 < 9.9999999747524270787835121154785e-07;
                                        if (_897 && _956)
                                        {
                                            _1185 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_882 && _956) && (_955 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1185 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _966 = dot(_952, _952);
                                        float _967 = dot(_953, _953);
                                        float _968 = dot(_952, _953);
                                        float _970 = _966 * _967;
                                        float _1023;
                                        float _1024;
                                        float3 _1025;
                                        float3 _1026;
                                        if ((abs(_968) / sqrt(_970)) > 0.001000000047497451305389404296875)
                                        {
                                            float _983 = _966 + _967;
                                            float _988 = 2.0 * sqrt(((-_968) * _968) + _970);
                                            float _991 = 0.5 * sqrt(_983 - _988);
                                            float _994 = 0.5 * sqrt(_983 + _988);
                                            float _995 = _991 + _994;
                                            float _996 = _991 - _994;
                                            float _997 = _995 * _995;
                                            float _998 = _996 * _996;
                                            float3 _1017;
                                            float3 _1018;
                                            if (_966 > _967)
                                            {
                                                float3 _1010 = _952 * _968;
                                                _1017 = _1010 + (_953 * (_998 - _966));
                                                _1018 = _1010 + (_953 * (_997 - _966));
                                            }
                                            else
                                            {
                                                float3 _1003 = _953 * _968;
                                                _1017 = _1003 + (_952 * (_998 - _967));
                                                _1018 = _1003 + (_952 * (_997 - _967));
                                            }
                                            _1023 = 1.0 / _998;
                                            _1024 = 1.0 / _997;
                                            _1025 = fast::normalize(_1017);
                                            _1026 = fast::normalize(_1018);
                                        }
                                        else
                                        {
                                            float _977 = 1.0 / _966;
                                            float _978 = 1.0 / _967;
                                            _1023 = _978;
                                            _1024 = _977;
                                            _1025 = _953 * sqrt(_978);
                                            _1026 = _952 * sqrt(_977);
                                        }
                                        float3 _1027 = cross(_1026, _1025);
                                        float3 _1033;
                                        if (dot(_951, _1027) < 0.0)
                                        {
                                            _1033 = _1027 * (-1.0);
                                        }
                                        else
                                        {
                                            _1033 = _1027;
                                        }
                                        float _1034 = dot(_1033, _951);
                                        float _1036 = dot(_1026, _951) / _1034;
                                        float _1038 = dot(_1025, _951) / _1034;
                                        float _1039 = _1034 * _1034;
                                        float _1040 = _1024 * _1039;
                                        float _1041 = _1023 * _1039;
                                        float _1042 = _1040 * _1041;
                                        float _1044 = 1.0 + (_1036 * _1036);
                                        float _1045 = _1038 * _1038;
                                        float4 _1055 = float4(_1042, ((_1042 * (_1044 + _1045)) - _1040) - _1041, (1.0 - (_1040 * _1044)) - (_1041 * (1.0 + _1045)), 1.0);
                                        float2 _1057 = _1055.yz * float2(0.3333333432674407958984375);
                                        float _1059 = _1057.y;
                                        float _1060 = _1057.x;
                                        float _1061 = -_1059;
                                        float _1063 = (_1061 * _1059) + _1060;
                                        float _1064 = -_1060;
                                        float _1066 = (_1064 * _1059) + _1042;
                                        float _1069 = dot(float2(_1059, _1064), float4(_1055.x, _1057.x, _1057.y, _1055.w).xy);
                                        float _1079 = sqrt(dot(float2(4.0 * _1063, -_1066), float3(_1063, _1066, _1069).zy));
                                        float _1082 = precise::atan2(_1079, -((((-2.0) * _1059) * _1063) + _1066)) * 0.3333333432674407958984375;
                                        float _1085 = 2.0 * sqrt(-_1063);
                                        float _1087 = _1085 * cos(_1082);
                                        float _1090 = _1085 * cos(_1082 + 2.0943334102630615234375);
                                        float _1095 = (((_1087 + _1090) > (2.0 * _1059)) ? _1087 : _1090) - _1059;
                                        float _1096 = -_1042;
                                        float _1098 = 2.0 * _1060;
                                        float _1104 = precise::atan2(_1042 * _1079, -((_1096 * _1066) + (_1098 * _1069))) * 0.3333333432674407958984375;
                                        float _1107 = 2.0 * sqrt(-_1069);
                                        float _1109 = _1107 * cos(_1104);
                                        float _1112 = _1107 * cos(_1104 + 2.0943334102630615234375);
                                        float _1116 = (((_1109 + _1112) < _1098) ? _1109 : _1112) + _1060;
                                        float _1119 = ((-_1095) * _1116) - _1096;
                                        float _1127 = _1096 / _1116;
                                        float _1128 = ((_1060 * _1119) - (_1059 * (_1095 * _1096))) / ((_1061 * _1119) + (_1060 * _1116));
                                        float3 _1129 = float3(_1127, _1128, _1095);
                                        float3 _1144;
                                        if ((_1127 < _1128) && (_1127 < _1095))
                                        {
                                            _1144 = _1129.yxz;
                                        }
                                        else
                                        {
                                            float3 _1142;
                                            if ((_1095 < _1127) && (_1095 < _1128))
                                            {
                                                _1142 = _1129.xzy;
                                            }
                                            else
                                            {
                                                _1142 = _1129;
                                            }
                                            _1144 = _1142;
                                        }
                                        float _1159 = -_1144.y;
                                        float _1161 = sqrt(_1159 / _1144.z);
                                        float _1163 = sqrt(_1159 / _1144.x);
                                        float _1171 = (_1161 * _1163) * rsqrt((1.0 + (_1161 * _1161)) * (1.0 + (_1163 * _1163)));
                                        _1185 = float3(_1171 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1040 * _1036) / (_1040 - _1144.y), (_1041 * _1038) / (_1041 - _1144.y), 1.0) * transpose(float3x3(_1026, _1025, _1033))).z * 0.5) + 0.5, _1171) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1422;
                                    do
                                    {
                                        float3 _1188 = _946 * _923;
                                        float3 _1189 = _948 * _923;
                                        float3 _1190 = _950 * _923;
                                        float _1192 = dot(cross(_1189, _1190), _1188);
                                        bool _1193 = _1192 < 9.9999999747524270787835121154785e-07;
                                        if (_897 && _1193)
                                        {
                                            _1422 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_882 && _1193) && (_1192 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1422 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1203 = dot(_1189, _1189);
                                        float _1204 = dot(_1190, _1190);
                                        float _1205 = dot(_1189, _1190);
                                        float _1207 = _1203 * _1204;
                                        float _1260;
                                        float _1261;
                                        float3 _1262;
                                        float3 _1263;
                                        if ((abs(_1205) / sqrt(_1207)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1220 = _1203 + _1204;
                                            float _1225 = 2.0 * sqrt(((-_1205) * _1205) + _1207);
                                            float _1228 = 0.5 * sqrt(_1220 - _1225);
                                            float _1231 = 0.5 * sqrt(_1220 + _1225);
                                            float _1232 = _1228 + _1231;
                                            float _1233 = _1228 - _1231;
                                            float _1234 = _1232 * _1232;
                                            float _1235 = _1233 * _1233;
                                            float3 _1254;
                                            float3 _1255;
                                            if (_1203 > _1204)
                                            {
                                                float3 _1247 = _1189 * _1205;
                                                _1254 = _1247 + (_1190 * (_1235 - _1203));
                                                _1255 = _1247 + (_1190 * (_1234 - _1203));
                                            }
                                            else
                                            {
                                                float3 _1240 = _1190 * _1205;
                                                _1254 = _1240 + (_1189 * (_1235 - _1204));
                                                _1255 = _1240 + (_1189 * (_1234 - _1204));
                                            }
                                            _1260 = 1.0 / _1235;
                                            _1261 = 1.0 / _1234;
                                            _1262 = fast::normalize(_1254);
                                            _1263 = fast::normalize(_1255);
                                        }
                                        else
                                        {
                                            float _1214 = 1.0 / _1203;
                                            float _1215 = 1.0 / _1204;
                                            _1260 = _1215;
                                            _1261 = _1214;
                                            _1262 = _1190 * sqrt(_1215);
                                            _1263 = _1189 * sqrt(_1214);
                                        }
                                        float3 _1264 = cross(_1263, _1262);
                                        float3 _1270;
                                        if (dot(_1188, _1264) < 0.0)
                                        {
                                            _1270 = _1264 * (-1.0);
                                        }
                                        else
                                        {
                                            _1270 = _1264;
                                        }
                                        float _1271 = dot(_1270, _1188);
                                        float _1273 = dot(_1263, _1188) / _1271;
                                        float _1275 = dot(_1262, _1188) / _1271;
                                        float _1276 = _1271 * _1271;
                                        float _1277 = _1261 * _1276;
                                        float _1278 = _1260 * _1276;
                                        float _1279 = _1277 * _1278;
                                        float _1281 = 1.0 + (_1273 * _1273);
                                        float _1282 = _1275 * _1275;
                                        float4 _1292 = float4(_1279, ((_1279 * (_1281 + _1282)) - _1277) - _1278, (1.0 - (_1277 * _1281)) - (_1278 * (1.0 + _1282)), 1.0);
                                        float2 _1294 = _1292.yz * float2(0.3333333432674407958984375);
                                        float _1296 = _1294.y;
                                        float _1297 = _1294.x;
                                        float _1298 = -_1296;
                                        float _1300 = (_1298 * _1296) + _1297;
                                        float _1301 = -_1297;
                                        float _1303 = (_1301 * _1296) + _1279;
                                        float _1306 = dot(float2(_1296, _1301), float4(_1292.x, _1294.x, _1294.y, _1292.w).xy);
                                        float _1316 = sqrt(dot(float2(4.0 * _1300, -_1303), float3(_1300, _1303, _1306).zy));
                                        float _1319 = precise::atan2(_1316, -((((-2.0) * _1296) * _1300) + _1303)) * 0.3333333432674407958984375;
                                        float _1322 = 2.0 * sqrt(-_1300);
                                        float _1324 = _1322 * cos(_1319);
                                        float _1327 = _1322 * cos(_1319 + 2.0943334102630615234375);
                                        float _1332 = (((_1324 + _1327) > (2.0 * _1296)) ? _1324 : _1327) - _1296;
                                        float _1333 = -_1279;
                                        float _1335 = 2.0 * _1297;
                                        float _1341 = precise::atan2(_1279 * _1316, -((_1333 * _1303) + (_1335 * _1306))) * 0.3333333432674407958984375;
                                        float _1344 = 2.0 * sqrt(-_1306);
                                        float _1346 = _1344 * cos(_1341);
                                        float _1349 = _1344 * cos(_1341 + 2.0943334102630615234375);
                                        float _1353 = (((_1346 + _1349) < _1335) ? _1346 : _1349) + _1297;
                                        float _1356 = ((-_1332) * _1353) - _1333;
                                        float _1364 = _1333 / _1353;
                                        float _1365 = ((_1297 * _1356) - (_1296 * (_1332 * _1333))) / ((_1298 * _1356) + (_1297 * _1353));
                                        float3 _1366 = float3(_1364, _1365, _1332);
                                        float3 _1381;
                                        if ((_1364 < _1365) && (_1364 < _1332))
                                        {
                                            _1381 = _1366.yxz;
                                        }
                                        else
                                        {
                                            float3 _1379;
                                            if ((_1332 < _1364) && (_1332 < _1365))
                                            {
                                                _1379 = _1366.xzy;
                                            }
                                            else
                                            {
                                                _1379 = _1366;
                                            }
                                            _1381 = _1379;
                                        }
                                        float _1396 = -_1381.y;
                                        float _1398 = sqrt(_1396 / _1381.z);
                                        float _1400 = sqrt(_1396 / _1381.x);
                                        float _1408 = (_1398 * _1400) * rsqrt((1.0 + (_1398 * _1398)) * (1.0 + (_1400 * _1400)));
                                        _1422 = float3(_1408 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1277 * _1273) / (_1277 - _1381.y), (_1278 * _1275) / (_1278 - _1381.y), 1.0) * transpose(float3x3(_1263, _1262, _1270))).z * 0.5) + 0.5, _1408) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1423 = _1185;
                                    _1424 = _1422;
                                }
                                else
                                {
                                    _1423 = float3(0.0);
                                    _1424 = float3(0.0);
                                }
                                _1735 = _1423;
                                _1736 = _1424;
                            }
                            _1745 = _1735;
                            _1746 = _1736 * (((_252 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_640].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _255), 0.0, 1.0)) * _916.x) + ((float3(1.0) - _252) * _916.y));
                            break;
                        } while(false);
                        _1747 = _1745;
                        _1748 = _1746;
                    }
                    else
                    {
                        float3 _809 = fast::normalize(_284 + _664);
                        float3 _812 = float3(_803);
                        float3 _813 = float3(fast::clamp(dot(_284, _809), 0.0, 1.0));
                        float3 _817 = _303 + (((_813 * 2.0) * _813) * _289);
                        float _818 = _817.x;
                        float3 _819 = float3(1.0) - _812;
                        float _820 = _819.x;
                        float3 _831;
                        _831.x = (_812 * ((mix(1.0, _818, (((_820 * _820) * _820) * _820) * _820) * mix(1.0, _818, _321)) * _302)).x;
                        float _833 = fast::clamp(dot(_255, _809), 0.0, 1.0);
                        float _837 = (((_833 * _330) - _833) * _833) + 1.0;
                        _1747 = _831;
                        _1748 = (mix(_252, _359, float3(powr(1.0 - fast::clamp(dot(_664, _809), 0.0, 1.0), 5.0))) * ((_330 / (_837 * _837)) * (0.5 / ((_803 * _344) + (_296 * sqrt(((((-_803) * _330) + _803) * _803) + _330)))))) * _803;
                    }
                    _1754 = _616 + (_1748 * _796);
                    _1755 = _618 + (_796 * _1747.x);
                }
                else
                {
                    _1754 = _616;
                    _1755 = _618;
                }
                _617 = _1754;
                _619 = _1755;
            }
            else
            {
                _617 = _616;
                _619 = _618;
            }
            _614 = _613;
            _621 = _620;
            int _1758;
            uint _1760;
            uint _1761;
            int _1757 = _622;
            for (;;)
            {
                if (_621 < 8u)
                {
                    _1758 = int(spvFindLSB(_614 & uint((_1757 < 31) ? (~((1 << ((_1757 + 1) & 31)) - 1)) : 0)));
                    if (_1758 >= 0)
                    {
                        _623 = _1758;
                        break;
                    }
                    _1761 = _621 + 1u;
                    _1760 = Fwd_TileLightMask._m0[_1761 + _386];
                    _1757 = _1758;
                    _614 = _1760;
                    _621 = _1761;
                    continue;
                }
                else
                {
                    _623 = _1757;
                    break;
                }
            }
            _613 = _614;
            _616 = _617;
            _618 = _619;
            _620 = _621;
            _622 = _623;
            continue;
        }
        float3 _634 = ((_618 * ((PER_MATERIAL.MatDifColor.xyz * _242.xyz) * fast::clamp(1.0 - dot(_252, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _616) + _200;
        float4 _635 = float4(_634.x, _634.y, _634.z, float4(0.0).w);
        _635.w = 1.0;
        _1780 = float4(_635.x, _635.y, _635.z, _635.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1780;
    return out;
}

