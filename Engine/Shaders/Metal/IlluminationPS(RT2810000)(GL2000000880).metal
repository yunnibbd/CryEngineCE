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
    char _m7_pad[48];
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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> detailTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> DecalOpacityTex [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1814;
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
            _1814 = float4(_200.x, _200.y, _200.z, float4(0.0).w);
            break;
        }
        float4 _222 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _224 = PER_MATERIAL.MatSpecColor.w * _222.x;
        float4 _230 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _236 = (PER_MATERIAL.MatDifColor.xyz * _230.xyz) * in.in_var_COLOR0.xyz;
        float4 _251 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _256 = ((_251.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float _260 = _224 + (_224 * _256.w);
        float3 _266 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_256.x, _256.y, float3(0.0, 0.0, 1.0).z));
        float2 _271 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _276 = _271 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _279 = int(_276.x);
        int _280 = int(_276.y);
        int3 _282 = int4(_279, _280, 0, 0).xyz;
        float3 _293 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_282.xy), uint(_282.z), 0).x);
        float3 _295 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _297 = fast::clamp(dot(_266, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _299 = 1.0 - precise::min(_260, 1.0);
        float _300 = _299 * _299;
        float3 _302 = fast::normalize(_295 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _306 = abs(dot(_266, _295));
        float _307 = _306 + 9.9999997473787516355514526367188e-06;
        float3 _308 = float3(_297);
        float3 _310 = float3(fast::clamp(dot(_295, _302), 0.0, 1.0));
        float _313 = mix(1.0, 0.662251651287078857421875, _300);
        float3 _314 = float3(0.5 * _300);
        float3 _318 = _314 + (((_310 * 2.0) * _310) * _300);
        float _319 = _318.x;
        float3 _320 = float3(1.0) - _308;
        float _321 = _320.x;
        float3 _327 = float3(1.0) - precise::max(float3(_307), float3(0.100000001490116119384765625));
        float _328 = _327.x;
        float _332 = (((_328 * _328) * _328) * _328) * _328;
        float _338 = 1.0 - _260;
        float _339 = _338 * _338;
        float _340 = precise::max(_339, 0.001000000047497451305389404296875);
        float _341 = _340 * _340;
        float _343 = fast::clamp(dot(_266, _302), 0.0, 1.0);
        float _347 = (((_343 * _341) - _343) * _343) + 1.0;
        float _355 = sqrt((((((-9.9999997473787516355514526367188e-06) - _306) * _341) + _307) * _307) + _341);
        float3 _370 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _384 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _386 = _384.x;
        uint _397 = ((uint(_271.y * float(_384.y)) * _386) + uint(_271.x * float(_386))) * 8u;
        float3 _398 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _399 = -_398;
        float _401 = 6.0 - (_260 * 6.0);
        float _403 = fast::clamp(dot(_399, _266), 0.0, 1.0);
        float4 _407 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_403, _260), level(0.0));
        float3 _410 = mix(_407.xxx, _407.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _413 = Fwd_RandomRotations.read(uint2(uint2(_276)), 0u);
        float _414 = _413.w;
        float _416 = fast::clamp(1.0 - _414, 0.0, 1.0);
        float _419 = fast::clamp(1.0 - (_414 * 1.5), 0.0, 1.0);
        float _420 = _416 * _416;
        float _422 = precise::max(_419 * _419, 0.300000011920928955078125);
        float _427 = fast::clamp((powr(_403 + _422, _260) - 1.0) + _422, 0.0, 1.0);
        float3 _431;
        float3 _434;
        _431 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _370, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _302), 0.0, 1.0), 5.0))) * ((_341 / (_347 * _347)) * (0.5 / ((_297 * _355) + (_307 * sqrt(((((-_297) * _341) + _297) * _297) + _341)))))) * _297) * _293;
        _434 = _293 * (_308 * ((mix(1.0, _319, (((_321 * _321) * _321) * _321) * _321) * mix(1.0, _319, _332)) * _313)).x;
        float3 _432;
        float3 _435;
        float _437;
        int _439;
        uint _441;
        uint _443;
        int _446;
        float _436 = 0.0;
        int _438 = -1;
        uint _440 = Fwd_TileLightMask._m0[_397];
        uint _442 = 0u;
        for (;;)
        {
            _446 = _438;
            _441 = _440;
            _443 = _442;
            int _447;
            uint _449;
            uint _450;
            for (;;)
            {
                if (_443 < 8u)
                {
                    _447 = int(spvFindLSB(_441 & uint((_446 < 31) ? (~((1 << ((_446 + 1) & 31)) - 1)) : 0)));
                    if (_447 >= 0)
                    {
                        _439 = _447;
                        break;
                    }
                    _450 = _443 + 1u;
                    _449 = Fwd_TileLightMask._m0[_450 + _397];
                    _446 = _447;
                    _441 = _449;
                    _443 = _450;
                    continue;
                }
                else
                {
                    _439 = _446;
                    break;
                }
            }
            uint _471 = uint(_439) + (_443 * 32u);
            int _474 = int(Fwd_TiledLightsShadeInfo._m0[_471].lightType);
            if ((_439 < 0) || (_474 > 4))
            {
                break;
            }
            if (((_474 == 1) && (_436 < 1.0)) && true)
            {
                float3 _497 = Fwd_TiledLightsShadeInfo._m0[_471].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _501 = dot(Fwd_TiledLightsShadeInfo._m0[_471].projectorMatrix[0u].xyz, _497);
                float _505 = dot(Fwd_TiledLightsShadeInfo._m0[_471].projectorMatrix[1u].xyz, _497);
                float _509 = dot(Fwd_TiledLightsShadeInfo._m0[_471].projectorMatrix[2u].xyz, _497);
                float3 _510 = float3(_501, _505, _509);
                float3 _621;
                float3 _622;
                float _623;
                if (((abs(_501) < 1.0) && (abs(_505) < 1.0)) && (abs(_509) < 1.0))
                {
                    float3 _521 = _510 * _510;
                    float3 _522 = _521.yzx;
                    float3 _523 = _521.zxy;
                    float3 _536 = (_510 * sqrt((float3(1.0) - ((_522 + _523) * 0.5)) + ((_522 * _523) * 0.3333333432674407958984375))) * 1.0;
                    float _542 = fast::clamp(fast::clamp(1.0 + dot(_536, -_536), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_471].attenuationParams)[1], 0.0, 1.0);
                    float _558 = (1.0 - _436) * (((_542 * _542) * (3.0 - (2.0 * _542))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_471].attenuationParams)[0]);
                    float _560 = float(Fwd_TiledLightsShadeInfo._m0[_471].resIndex & 65535u);
                    float4 _564 = float4(_266, _560);
                    float3 _574 = Fwd_TiledLightsShadeInfo._m0[_471].color.xyz * _558;
                    float3 _585 = fast::normalize(reflect(_398, _266));
                    float3 _591 = select((_497 + Fwd_TiledLightsShadeInfo._m0[_471].shadowMatrix[0u].xyz) / _585, (_497 + Fwd_TiledLightsShadeInfo._m0[_471].shadowMatrix[1u].xyz) / _585, _585 > float3(0.0));
                    float4 _604 = float4((-_497) + (_585 * precise::min(precise::min(_591.x, _591.y), _591.z)), _560);
                    float4 _608 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _604.xyz, uint(rint(_604.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_471].resIndex >> 24u) & 255u), _401)));
                    _621 = _431 + ((((float3(_608.xyz) * _410).xyz * _574) * _427) * Fwd_TiledLightsShadeInfo._m0[_471].color.w);
                    _622 = _434 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _564.xyz, uint(rint(_564.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_471].resIndex >> 16u) & 255u))).xyz).xyz * _574) * _420);
                    _623 = _436 + _558;
                }
                else
                {
                    _621 = _431;
                    _622 = _434;
                    _623 = _436;
                }
                _432 = _621;
                _435 = _622;
                _437 = _623;
            }
            else
            {
                _432 = _431;
                _435 = _434;
                _437 = _436;
            }
            _431 = _432;
            _434 = _435;
            _436 = _437;
            _438 = _439;
            _440 = _441;
            _442 = _443;
            continue;
        }
        float3 _627;
        float3 _629;
        _627 = _431;
        _629 = _434;
        uint _625;
        float3 _628;
        float3 _630;
        uint _632;
        int _634;
        uint _624 = _441;
        uint _631 = _443;
        int _633 = _439;
        for (;;)
        {
            if (_633 < 0)
            {
                break;
            }
            uint _674 = uint(_633) + (_631 * 32u);
            int _677 = int(Fwd_TiledLightsShadeInfo._m0[_674].lightType);
            float3 _688 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _689 = Fwd_TiledLightsShadeInfo._m0[_674].posRad.xyz - _688;
            float _692 = length(_689);
            if ((true && (_677 > 4)) && (_692 < Fwd_TiledLightsShadeInfo._m0[_674].posRad.w))
            {
                float3 _698 = fast::normalize(_689);
                float _707 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_674].posRad.w - _692) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_674].posRad.w), 0.0, 1.0);
                float _711 = 1.0 + (precise::max(_692 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_674].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_674].attenuationParams)[0]);
                float _714 = (_707 * _707) / (_711 * _711);
                float3 _715 = Fwd_TiledLightsShadeInfo._m0[_674].color.xyz * _714;
                float3 _812;
                bool _813;
                bool _814;
                if (_677 == 6)
                {
                    float3 _809;
                    bool _810;
                    bool _811;
                    if (_714 > 0.0)
                    {
                        float4 _773 = float4(_688, 1.0) * Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix;
                        float _774 = _773.w;
                        float2 _777 = _773.xy / float2(_774);
                        float _779 = _777.x;
                        float _780 = _777.y;
                        bool _786 = ((_774 < 0.0) || (precise::min(_779, _780) < 0.0)) || (precise::max(_779, _780) > 1.0);
                        float3 _803;
                        if (_786)
                        {
                            _803 = _715;
                        }
                        else
                        {
                            float3 _797 = float3(_779, _780, float(Fwd_TiledLightsShadeInfo._m0[_674].resIndex & 65535u));
                            _803 = _715 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _797.xy, uint(rint(_797.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_674].resIndex >> 16u) & 255u))).xxx;
                        }
                        _809 = _803;
                        _810 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_674].shadowParams)[0] > 0.0) ? true : false;
                        _811 = _786 ? true : false;
                    }
                    else
                    {
                        _809 = _715;
                        _810 = false;
                        _811 = false;
                    }
                    _812 = _809;
                    _813 = _810;
                    _814 = _811;
                }
                else
                {
                    bool _720 = _677 == 7;
                    bool _762;
                    if (_720)
                    {
                        float3 _723 = abs(_689);
                        float _724 = _723.x;
                        float _725 = _723.y;
                        float _727 = _723.z;
                        _762 = Fwd_TiledLightsShadeInfo._m0[_674].resIndex != uint((((int(_724 > _725) * int(_724 > _727)) * int(_689.x == _724)) + ((int(_724 <= _725) * int(_725 > _727)) * (2 + int(_689.y == _725)))) + ((int(_724 <= _727) * int(_725 <= _727)) * (4 + int(_689.z == _727))));
                    }
                    else
                    {
                        _762 = false;
                    }
                    _812 = _715;
                    _813 = _720 ? true : false;
                    _814 = _762;
                }
                float3 _1788;
                float3 _1789;
                if (!_814)
                {
                    float _829;
                    if (_813)
                    {
                        uint3 _824 = uint3(int3(_279, _280, int(Fwd_TiledLightsShadeInfo._m0[_674].shadowMaskIndex)));
                        _829 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_824.xy), uint(_824.z), 0u)).x;
                    }
                    else
                    {
                        _829 = 1.0;
                    }
                    float3 _830 = _812 * _829;
                    float _837 = fast::clamp(dot(_266, _698), 0.0, 1.0);
                    float3 _1781;
                    float3 _1782;
                    if (_677 == 8)
                    {
                        float _893 = float(Fwd_TiledLightsShadeInfo._m0[_674].resIndex & 65535u);
                        float3 _1779;
                        float3 _1780;
                        do
                        {
                            float3 _900 = float3(Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[0].z);
                            float3 _904 = float3(Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[1].z);
                            float3 _908 = float3(Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[2].z);
                            float3 _912 = float3(Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[3].z);
                            uint _914 = uint(Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[0].w);
                            bool _916 = Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[1].w != 0.0;
                            bool _918 = Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[2].w != 0.0;
                            float3 _928 = _900 - in.in_var_TEXCOORD3.xyz;
                            bool _930 = dot(_928, cross(_904 - _900, _912 - _900)) < 0.0;
                            bool _931 = !_916;
                            if (_930 && _931)
                            {
                                _1779 = float3(0.0);
                                _1780 = float3(0.0);
                                break;
                            }
                            float _937 = fast::clamp(dot(_266, _399), 0.0, 1.0);
                            float2 _942 = (float2(precise::max(_339, 0.0199999995529651641845703125), sqrt(1.0 - _937)) * 0.984375) + float2(0.0078125);
                            float4 _946 = LTCTex_1.sample(SampStateTrilinearClamp, _942, level(0.0));
                            float4 _950 = LTCTex_2.sample(SampStateTrilinearClamp, _942, level(0.0));
                            float3x3 _957 = float3x3(float3(_946.x, 0.0, _946.z), float3(0.0, 1.0, 0.0), float3(_946.y, 0.0, _946.w));
                            float3 _960 = fast::normalize(_399 - (_266 * _937));
                            float3 _961 = cross(_266, _960);
                            float3 _1769;
                            float3 _1770;
                            if (_914 == 1u)
                            {
                                float3x3 _1459 = float3x3(_960, _961, _266);
                                float3x3 _1460 = _1459 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1461 = _928 * _1460;
                                float3 _1462 = _904 - in.in_var_TEXCOORD3.xyz;
                                float3 _1463 = _1462 * _1460;
                                float3 _1464 = _908 - in.in_var_TEXCOORD3.xyz;
                                float3 _1466 = _912 - in.in_var_TEXCOORD3.xyz;
                                float3 _1467 = _1466 * _1460;
                                float3 _1510;
                                if (_918)
                                {
                                    float3 _1470 = _1463 - _1461;
                                    float3 _1471 = _1467 - _1461;
                                    float3 _1472 = cross(_1470, _1471);
                                    float _1473 = dot(_1472, _1472);
                                    float _1474 = dot(_1472, _1461);
                                    float3 _1478 = ((_1472 * _1474) / float3(_1473)) - _1461;
                                    float _1479 = dot(_1470, _1471);
                                    float _1481 = 1.0 / dot(_1470, _1470);
                                    float3 _1484 = _1471 - ((_1470 * _1479) * _1481);
                                    float _1487 = dot(_1484, _1478) / dot(_1484, _1484);
                                    float3 _1502 = float3(float2(0.125) + (float2((dot(_1470, _1478) * _1481) - ((_1479 * _1481) * _1487), _1487) * 0.75), _893);
                                    _1510 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1502.xy, uint(rint(_1502.z)), level(log(2048.0 * (abs(_1474) / powr(_1473, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1510 = float3(1.0);
                                }
                                float3 _1511 = fast::normalize(_1461);
                                float3 _1512 = fast::normalize(_1463);
                                float3 _1513 = fast::normalize(_1464 * _1460);
                                float3 _1514 = fast::normalize(_1467);
                                float _1515 = dot(_1511, _1512);
                                float _1516 = abs(_1515);
                                float _1524 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1516)) * _1516)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1516) * _1516));
                                float _1535 = dot(_1512, _1513);
                                float _1536 = abs(_1535);
                                float _1544 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1536)) * _1536)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1536) * _1536));
                                float _1556 = dot(_1513, _1514);
                                float _1557 = abs(_1556);
                                float _1565 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1557)) * _1557)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1557) * _1557));
                                float _1577 = dot(_1514, _1511);
                                float _1578 = abs(_1577);
                                float _1586 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1578)) * _1578)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1578) * _1578));
                                float3 _1597 = (((cross(_1511, _1512) * ((_1515 > 0.0) ? _1524 : ((0.5 * rsqrt(precise::max(1.0 - (_1515 * _1515), 1.0000000116860974230803549289703e-07))) - _1524))) + (cross(_1512, _1513) * ((_1535 > 0.0) ? _1544 : ((0.5 * rsqrt(precise::max(1.0 - (_1535 * _1535), 1.0000000116860974230803549289703e-07))) - _1544)))) + (cross(_1513, _1514) * ((_1556 > 0.0) ? _1565 : ((0.5 * rsqrt(precise::max(1.0 - (_1556 * _1556), 1.0000000116860974230803549289703e-07))) - _1565)))) + (cross(_1514, _1511) * ((_1577 > 0.0) ? _1586 : ((0.5 * rsqrt(precise::max(1.0 - (_1577 * _1577), 1.0000000116860974230803549289703e-07))) - _1586)));
                                float _1598 = length(_1597);
                                float _1599 = _1597.z;
                                float3x3 _1616 = _1459 * _957;
                                float3 _1617 = _928 * _1616;
                                float3 _1618 = _1462 * _1616;
                                float3 _1620 = _1466 * _1616;
                                float3 _1663;
                                if (_918)
                                {
                                    float3 _1623 = _1618 - _1617;
                                    float3 _1624 = _1620 - _1617;
                                    float3 _1625 = cross(_1623, _1624);
                                    float _1626 = dot(_1625, _1625);
                                    float _1627 = dot(_1625, _1617);
                                    float3 _1631 = ((_1625 * _1627) / float3(_1626)) - _1617;
                                    float _1632 = dot(_1623, _1624);
                                    float _1634 = 1.0 / dot(_1623, _1623);
                                    float3 _1637 = _1624 - ((_1623 * _1632) * _1634);
                                    float _1640 = dot(_1637, _1631) / dot(_1637, _1637);
                                    float3 _1655 = float3(float2(0.125) + (float2((dot(_1623, _1631) * _1634) - ((_1632 * _1634) * _1640), _1640) * 0.75), _893);
                                    _1663 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1655.xy, uint(rint(_1655.z)), level(log(2048.0 * (abs(_1627) / powr(_1626, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1663 = float3(1.0);
                                }
                                float3 _1664 = fast::normalize(_1617);
                                float3 _1665 = fast::normalize(_1618);
                                float3 _1666 = fast::normalize(_1464 * _1616);
                                float3 _1667 = fast::normalize(_1620);
                                float _1668 = dot(_1664, _1665);
                                float _1669 = abs(_1668);
                                float _1677 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1669)) * _1669)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1669) * _1669));
                                float _1688 = dot(_1665, _1666);
                                float _1689 = abs(_1688);
                                float _1697 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1689)) * _1689)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1689) * _1689));
                                float _1709 = dot(_1666, _1667);
                                float _1710 = abs(_1709);
                                float _1718 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1710)) * _1710)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1710) * _1710));
                                float _1730 = dot(_1667, _1664);
                                float _1731 = abs(_1730);
                                float _1739 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1731)) * _1731)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1731) * _1731));
                                float3 _1750 = (((cross(_1664, _1665) * ((_1668 > 0.0) ? _1677 : ((0.5 * rsqrt(precise::max(1.0 - (_1668 * _1668), 1.0000000116860974230803549289703e-07))) - _1677))) + (cross(_1665, _1666) * ((_1688 > 0.0) ? _1697 : ((0.5 * rsqrt(precise::max(1.0 - (_1688 * _1688), 1.0000000116860974230803549289703e-07))) - _1697)))) + (cross(_1666, _1667) * ((_1709 > 0.0) ? _1718 : ((0.5 * rsqrt(precise::max(1.0 - (_1709 * _1709), 1.0000000116860974230803549289703e-07))) - _1718)))) + (cross(_1667, _1664) * ((_1730 > 0.0) ? _1739 : ((0.5 * rsqrt(precise::max(1.0 - (_1730 * _1730), 1.0000000116860974230803549289703e-07))) - _1739)));
                                float _1751 = length(_1750);
                                float _1752 = _1750.z;
                                _1769 = float3(_1598 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_930 ? (-_1599) : _1599) / _1598) * 0.5) + 0.5, _1598) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1510;
                                _1770 = float3(_1751 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_930 ? (-_1752) : _1752) / _1751) * 0.5) + 0.5, _1751) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1663;
                            }
                            else
                            {
                                float3 _1457;
                                float3 _1458;
                                if (_914 == 2u)
                                {
                                    float3 _980;
                                    float3 _982;
                                    float3 _984;
                                    float3 _1219;
                                    do
                                    {
                                        float3x3 _973 = float3x3(_960, _961, _266);
                                        float3 _974 = _928 * _973;
                                        float3 _976 = (_904 - in.in_var_TEXCOORD3.xyz) * _973;
                                        float3 _978 = (_908 - in.in_var_TEXCOORD3.xyz) * _973;
                                        _980 = (_974 + _978) * 0.5;
                                        _982 = (_976 - _978) * 0.5;
                                        _984 = (_976 - _974) * 0.5;
                                        float3 _985 = _980 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _986 = _982 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _987 = _984 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _989 = dot(cross(_986, _987), _985);
                                        bool _990 = _989 < 9.9999999747524270787835121154785e-07;
                                        if (_931 && _990)
                                        {
                                            _1219 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_916 && _990) && (_989 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1219 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1000 = dot(_986, _986);
                                        float _1001 = dot(_987, _987);
                                        float _1002 = dot(_986, _987);
                                        float _1004 = _1000 * _1001;
                                        float _1057;
                                        float _1058;
                                        float3 _1059;
                                        float3 _1060;
                                        if ((abs(_1002) / sqrt(_1004)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1017 = _1000 + _1001;
                                            float _1022 = 2.0 * sqrt(((-_1002) * _1002) + _1004);
                                            float _1025 = 0.5 * sqrt(_1017 - _1022);
                                            float _1028 = 0.5 * sqrt(_1017 + _1022);
                                            float _1029 = _1025 + _1028;
                                            float _1030 = _1025 - _1028;
                                            float _1031 = _1029 * _1029;
                                            float _1032 = _1030 * _1030;
                                            float3 _1051;
                                            float3 _1052;
                                            if (_1000 > _1001)
                                            {
                                                float3 _1044 = _986 * _1002;
                                                _1051 = _1044 + (_987 * (_1032 - _1000));
                                                _1052 = _1044 + (_987 * (_1031 - _1000));
                                            }
                                            else
                                            {
                                                float3 _1037 = _987 * _1002;
                                                _1051 = _1037 + (_986 * (_1032 - _1001));
                                                _1052 = _1037 + (_986 * (_1031 - _1001));
                                            }
                                            _1057 = 1.0 / _1032;
                                            _1058 = 1.0 / _1031;
                                            _1059 = fast::normalize(_1051);
                                            _1060 = fast::normalize(_1052);
                                        }
                                        else
                                        {
                                            float _1011 = 1.0 / _1000;
                                            float _1012 = 1.0 / _1001;
                                            _1057 = _1012;
                                            _1058 = _1011;
                                            _1059 = _987 * sqrt(_1012);
                                            _1060 = _986 * sqrt(_1011);
                                        }
                                        float3 _1061 = cross(_1060, _1059);
                                        float3 _1067;
                                        if (dot(_985, _1061) < 0.0)
                                        {
                                            _1067 = _1061 * (-1.0);
                                        }
                                        else
                                        {
                                            _1067 = _1061;
                                        }
                                        float _1068 = dot(_1067, _985);
                                        float _1070 = dot(_1060, _985) / _1068;
                                        float _1072 = dot(_1059, _985) / _1068;
                                        float _1073 = _1068 * _1068;
                                        float _1074 = _1058 * _1073;
                                        float _1075 = _1057 * _1073;
                                        float _1076 = _1074 * _1075;
                                        float _1078 = 1.0 + (_1070 * _1070);
                                        float _1079 = _1072 * _1072;
                                        float4 _1089 = float4(_1076, ((_1076 * (_1078 + _1079)) - _1074) - _1075, (1.0 - (_1074 * _1078)) - (_1075 * (1.0 + _1079)), 1.0);
                                        float2 _1091 = _1089.yz * float2(0.3333333432674407958984375);
                                        float _1093 = _1091.y;
                                        float _1094 = _1091.x;
                                        float _1095 = -_1093;
                                        float _1097 = (_1095 * _1093) + _1094;
                                        float _1098 = -_1094;
                                        float _1100 = (_1098 * _1093) + _1076;
                                        float _1103 = dot(float2(_1093, _1098), float4(_1089.x, _1091.x, _1091.y, _1089.w).xy);
                                        float _1113 = sqrt(dot(float2(4.0 * _1097, -_1100), float3(_1097, _1100, _1103).zy));
                                        float _1116 = precise::atan2(_1113, -((((-2.0) * _1093) * _1097) + _1100)) * 0.3333333432674407958984375;
                                        float _1119 = 2.0 * sqrt(-_1097);
                                        float _1121 = _1119 * cos(_1116);
                                        float _1124 = _1119 * cos(_1116 + 2.0943334102630615234375);
                                        float _1129 = (((_1121 + _1124) > (2.0 * _1093)) ? _1121 : _1124) - _1093;
                                        float _1130 = -_1076;
                                        float _1132 = 2.0 * _1094;
                                        float _1138 = precise::atan2(_1076 * _1113, -((_1130 * _1100) + (_1132 * _1103))) * 0.3333333432674407958984375;
                                        float _1141 = 2.0 * sqrt(-_1103);
                                        float _1143 = _1141 * cos(_1138);
                                        float _1146 = _1141 * cos(_1138 + 2.0943334102630615234375);
                                        float _1150 = (((_1143 + _1146) < _1132) ? _1143 : _1146) + _1094;
                                        float _1153 = ((-_1129) * _1150) - _1130;
                                        float _1161 = _1130 / _1150;
                                        float _1162 = ((_1094 * _1153) - (_1093 * (_1129 * _1130))) / ((_1095 * _1153) + (_1094 * _1150));
                                        float3 _1163 = float3(_1161, _1162, _1129);
                                        float3 _1178;
                                        if ((_1161 < _1162) && (_1161 < _1129))
                                        {
                                            _1178 = _1163.yxz;
                                        }
                                        else
                                        {
                                            float3 _1176;
                                            if ((_1129 < _1161) && (_1129 < _1162))
                                            {
                                                _1176 = _1163.xzy;
                                            }
                                            else
                                            {
                                                _1176 = _1163;
                                            }
                                            _1178 = _1176;
                                        }
                                        float _1193 = -_1178.y;
                                        float _1195 = sqrt(_1193 / _1178.z);
                                        float _1197 = sqrt(_1193 / _1178.x);
                                        float _1205 = (_1195 * _1197) * rsqrt((1.0 + (_1195 * _1195)) * (1.0 + (_1197 * _1197)));
                                        _1219 = float3(_1205 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1074 * _1070) / (_1074 - _1178.y), (_1075 * _1072) / (_1075 - _1178.y), 1.0) * transpose(float3x3(_1060, _1059, _1067))).z * 0.5) + 0.5, _1205) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1456;
                                    do
                                    {
                                        float3 _1222 = _980 * _957;
                                        float3 _1223 = _982 * _957;
                                        float3 _1224 = _984 * _957;
                                        float _1226 = dot(cross(_1223, _1224), _1222);
                                        bool _1227 = _1226 < 9.9999999747524270787835121154785e-07;
                                        if (_931 && _1227)
                                        {
                                            _1456 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_916 && _1227) && (_1226 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1456 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1237 = dot(_1223, _1223);
                                        float _1238 = dot(_1224, _1224);
                                        float _1239 = dot(_1223, _1224);
                                        float _1241 = _1237 * _1238;
                                        float _1294;
                                        float _1295;
                                        float3 _1296;
                                        float3 _1297;
                                        if ((abs(_1239) / sqrt(_1241)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1254 = _1237 + _1238;
                                            float _1259 = 2.0 * sqrt(((-_1239) * _1239) + _1241);
                                            float _1262 = 0.5 * sqrt(_1254 - _1259);
                                            float _1265 = 0.5 * sqrt(_1254 + _1259);
                                            float _1266 = _1262 + _1265;
                                            float _1267 = _1262 - _1265;
                                            float _1268 = _1266 * _1266;
                                            float _1269 = _1267 * _1267;
                                            float3 _1288;
                                            float3 _1289;
                                            if (_1237 > _1238)
                                            {
                                                float3 _1281 = _1223 * _1239;
                                                _1288 = _1281 + (_1224 * (_1269 - _1237));
                                                _1289 = _1281 + (_1224 * (_1268 - _1237));
                                            }
                                            else
                                            {
                                                float3 _1274 = _1224 * _1239;
                                                _1288 = _1274 + (_1223 * (_1269 - _1238));
                                                _1289 = _1274 + (_1223 * (_1268 - _1238));
                                            }
                                            _1294 = 1.0 / _1269;
                                            _1295 = 1.0 / _1268;
                                            _1296 = fast::normalize(_1288);
                                            _1297 = fast::normalize(_1289);
                                        }
                                        else
                                        {
                                            float _1248 = 1.0 / _1237;
                                            float _1249 = 1.0 / _1238;
                                            _1294 = _1249;
                                            _1295 = _1248;
                                            _1296 = _1224 * sqrt(_1249);
                                            _1297 = _1223 * sqrt(_1248);
                                        }
                                        float3 _1298 = cross(_1297, _1296);
                                        float3 _1304;
                                        if (dot(_1222, _1298) < 0.0)
                                        {
                                            _1304 = _1298 * (-1.0);
                                        }
                                        else
                                        {
                                            _1304 = _1298;
                                        }
                                        float _1305 = dot(_1304, _1222);
                                        float _1307 = dot(_1297, _1222) / _1305;
                                        float _1309 = dot(_1296, _1222) / _1305;
                                        float _1310 = _1305 * _1305;
                                        float _1311 = _1295 * _1310;
                                        float _1312 = _1294 * _1310;
                                        float _1313 = _1311 * _1312;
                                        float _1315 = 1.0 + (_1307 * _1307);
                                        float _1316 = _1309 * _1309;
                                        float4 _1326 = float4(_1313, ((_1313 * (_1315 + _1316)) - _1311) - _1312, (1.0 - (_1311 * _1315)) - (_1312 * (1.0 + _1316)), 1.0);
                                        float2 _1328 = _1326.yz * float2(0.3333333432674407958984375);
                                        float _1330 = _1328.y;
                                        float _1331 = _1328.x;
                                        float _1332 = -_1330;
                                        float _1334 = (_1332 * _1330) + _1331;
                                        float _1335 = -_1331;
                                        float _1337 = (_1335 * _1330) + _1313;
                                        float _1340 = dot(float2(_1330, _1335), float4(_1326.x, _1328.x, _1328.y, _1326.w).xy);
                                        float _1350 = sqrt(dot(float2(4.0 * _1334, -_1337), float3(_1334, _1337, _1340).zy));
                                        float _1353 = precise::atan2(_1350, -((((-2.0) * _1330) * _1334) + _1337)) * 0.3333333432674407958984375;
                                        float _1356 = 2.0 * sqrt(-_1334);
                                        float _1358 = _1356 * cos(_1353);
                                        float _1361 = _1356 * cos(_1353 + 2.0943334102630615234375);
                                        float _1366 = (((_1358 + _1361) > (2.0 * _1330)) ? _1358 : _1361) - _1330;
                                        float _1367 = -_1313;
                                        float _1369 = 2.0 * _1331;
                                        float _1375 = precise::atan2(_1313 * _1350, -((_1367 * _1337) + (_1369 * _1340))) * 0.3333333432674407958984375;
                                        float _1378 = 2.0 * sqrt(-_1340);
                                        float _1380 = _1378 * cos(_1375);
                                        float _1383 = _1378 * cos(_1375 + 2.0943334102630615234375);
                                        float _1387 = (((_1380 + _1383) < _1369) ? _1380 : _1383) + _1331;
                                        float _1390 = ((-_1366) * _1387) - _1367;
                                        float _1398 = _1367 / _1387;
                                        float _1399 = ((_1331 * _1390) - (_1330 * (_1366 * _1367))) / ((_1332 * _1390) + (_1331 * _1387));
                                        float3 _1400 = float3(_1398, _1399, _1366);
                                        float3 _1415;
                                        if ((_1398 < _1399) && (_1398 < _1366))
                                        {
                                            _1415 = _1400.yxz;
                                        }
                                        else
                                        {
                                            float3 _1413;
                                            if ((_1366 < _1398) && (_1366 < _1399))
                                            {
                                                _1413 = _1400.xzy;
                                            }
                                            else
                                            {
                                                _1413 = _1400;
                                            }
                                            _1415 = _1413;
                                        }
                                        float _1430 = -_1415.y;
                                        float _1432 = sqrt(_1430 / _1415.z);
                                        float _1434 = sqrt(_1430 / _1415.x);
                                        float _1442 = (_1432 * _1434) * rsqrt((1.0 + (_1432 * _1432)) * (1.0 + (_1434 * _1434)));
                                        _1456 = float3(_1442 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1311 * _1307) / (_1311 - _1415.y), (_1312 * _1309) / (_1312 - _1415.y), 1.0) * transpose(float3x3(_1297, _1296, _1304))).z * 0.5) + 0.5, _1442) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1457 = _1219;
                                    _1458 = _1456;
                                }
                                else
                                {
                                    _1457 = float3(0.0);
                                    _1458 = float3(0.0);
                                }
                                _1769 = _1457;
                                _1770 = _1458;
                            }
                            _1779 = _1769;
                            _1780 = _1770 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_674].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _266), 0.0, 1.0)) * _950.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _950.y));
                            break;
                        } while(false);
                        _1781 = _1779;
                        _1782 = _1780;
                    }
                    else
                    {
                        float3 _843 = fast::normalize(_295 + _698);
                        float3 _846 = float3(_837);
                        float3 _847 = float3(fast::clamp(dot(_295, _843), 0.0, 1.0));
                        float3 _851 = _314 + (((_847 * 2.0) * _847) * _300);
                        float _852 = _851.x;
                        float3 _853 = float3(1.0) - _846;
                        float _854 = _853.x;
                        float3 _865;
                        _865.x = (_846 * ((mix(1.0, _852, (((_854 * _854) * _854) * _854) * _854) * mix(1.0, _852, _332)) * _313)).x;
                        float _867 = fast::clamp(dot(_266, _843), 0.0, 1.0);
                        float _871 = (((_867 * _341) - _867) * _867) + 1.0;
                        _1781 = _865;
                        _1782 = (mix(PER_MATERIAL.MatSpecColor.xyz, _370, float3(powr(1.0 - fast::clamp(dot(_698, _843), 0.0, 1.0), 5.0))) * ((_341 / (_871 * _871)) * (0.5 / ((_837 * _355) + (_307 * sqrt(((((-_837) * _341) + _837) * _837) + _341)))))) * _837;
                    }
                    _1788 = _627 + (_1782 * _830);
                    _1789 = _629 + (_830 * _1781.x);
                }
                else
                {
                    _1788 = _627;
                    _1789 = _629;
                }
                _628 = _1788;
                _630 = _1789;
            }
            else
            {
                _628 = _627;
                _630 = _629;
            }
            _625 = _624;
            _632 = _631;
            int _1792;
            uint _1794;
            uint _1795;
            int _1791 = _633;
            for (;;)
            {
                if (_632 < 8u)
                {
                    _1792 = int(spvFindLSB(_625 & uint((_1791 < 31) ? (~((1 << ((_1791 + 1) & 31)) - 1)) : 0)));
                    if (_1792 >= 0)
                    {
                        _634 = _1792;
                        break;
                    }
                    _1795 = _632 + 1u;
                    _1794 = Fwd_TileLightMask._m0[_1795 + _397];
                    _1791 = _1792;
                    _625 = _1794;
                    _632 = _1795;
                    continue;
                }
                else
                {
                    _634 = _1791;
                    break;
                }
            }
            _624 = _625;
            _627 = _628;
            _629 = _630;
            _631 = _632;
            _633 = _634;
            continue;
        }
        float3 _645 = ((_629 * ((_236 + (_236 * _256.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _627) + _200;
        float4 _646 = float4(_645.x, _645.y, _645.z, float4(0.0).w);
        _646.w = fast::clamp(powr((((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * in.in_var_COLOR0.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
        _1814 = float4(_646.x, _646.y, _646.z, _646.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1814;
    return out;
}

