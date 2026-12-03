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
    float4 in_var_COLOR0 [[user(locn5)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], texture_buffer<uint> Fwd_TileLightMask [[texture(12)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1791;
    do
    {
        float3 _175 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _177 = dot(_175, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _201;
        if (_177)
        {
            float4 _186 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _187 = _186.xyz;
            _201 = _175 * precise::max((_187 * powr(precise::max(dot(_187, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _186.w, float3(0.0)).xyz;
        }
        else
        {
            _201 = _175;
        }
        if (_177 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1791 = float4(_201.x, _201.y, _201.z, float4(0.0).w);
            break;
        }
        if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
        {
            discard_fragment();
        }
        float4 _231 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _232 = float3(_231.y, _231.x, _158.z);
        float2 _233 = _231.yx;
        _232.z = sqrt(fast::clamp(1.0 + dot(_233, -_233), 0.0, 1.0));
        float4 _246 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _248 = PER_MATERIAL.MatSpecColor.w * _246.x;
        float4 _254 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _263 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _232);
        float2 _268 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _273 = _268 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _276 = int(_273.x);
        int _277 = int(_273.y);
        int3 _279 = int4(_276, _277, 0, 0).xyz;
        float3 _290 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_279.xy), uint(_279.z), 0).x);
        float3 _292 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _294 = fast::clamp(dot(_263, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _296 = 1.0 - precise::min(_248, 1.0);
        float _297 = _296 * _296;
        float3 _299 = fast::normalize(_292 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _303 = abs(dot(_263, _292));
        float _304 = _303 + 9.9999997473787516355514526367188e-06;
        float3 _305 = float3(_294);
        float3 _307 = float3(fast::clamp(dot(_292, _299), 0.0, 1.0));
        float _310 = mix(1.0, 0.662251651287078857421875, _297);
        float3 _311 = float3(0.5 * _297);
        float3 _315 = _311 + (((_307 * 2.0) * _307) * _297);
        float _316 = _315.x;
        float3 _317 = float3(1.0) - _305;
        float _318 = _317.x;
        float3 _324 = float3(1.0) - precise::max(float3(_304), float3(0.100000001490116119384765625));
        float _325 = _324.x;
        float _329 = (((_325 * _325) * _325) * _325) * _325;
        float _335 = 1.0 - _248;
        float _336 = _335 * _335;
        float _337 = precise::max(_336, 0.001000000047497451305389404296875);
        float _338 = _337 * _337;
        float _340 = fast::clamp(dot(_263, _299), 0.0, 1.0);
        float _344 = (((_340 * _338) - _340) * _340) + 1.0;
        float _352 = sqrt((((((-9.9999997473787516355514526367188e-06) - _303) * _338) + _304) * _304) + _338);
        float3 _367 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _381 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _383 = _381.x;
        uint _394 = ((uint(_268.y * float(_381.y)) * _383) + uint(_268.x * float(_383))) * 8u;
        float3 _395 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _396 = -_395;
        float _398 = 6.0 - (_248 * 6.0);
        float _400 = fast::clamp(dot(_396, _263), 0.0, 1.0);
        float4 _404 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_400, _248), level(0.0));
        float3 _407 = mix(_404.xxx, _404.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _410 = Fwd_RandomRotations.read(uint2(uint2(_273)), 0u);
        float _411 = _410.w;
        float _413 = fast::clamp(1.0 - _411, 0.0, 1.0);
        float _416 = fast::clamp(1.0 - (_411 * 1.5), 0.0, 1.0);
        float _417 = _413 * _413;
        float _419 = precise::max(_416 * _416, 0.300000011920928955078125);
        float _424 = fast::clamp((powr(_400 + _419, _248) - 1.0) + _419, 0.0, 1.0);
        uint4 _426 = Fwd_TileLightMask.read(uint(_394));
        uint _427 = _426.x;
        float3 _429;
        float3 _432;
        _429 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _367, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _299), 0.0, 1.0), 5.0))) * ((_338 / (_344 * _344)) * (0.5 / ((_294 * _352) + (_304 * sqrt(((((-_294) * _338) + _294) * _294) + _338)))))) * _294) * _290;
        _432 = _290 * (_305 * ((mix(1.0, _316, (((_318 * _318) * _318) * _318) * _318) * mix(1.0, _316, _329)) * _310)).x;
        float3 _430;
        float3 _433;
        float _435;
        int _437;
        uint _439;
        uint _441;
        int _444;
        float _434 = 0.0;
        int _436 = -1;
        uint _438 = _427;
        uint _440 = 0u;
        for (;;)
        {
            _444 = _436;
            _439 = _438;
            _441 = _440;
            int _445;
            uint _447;
            uint _448;
            for (;;)
            {
                if (_441 < 8u)
                {
                    _445 = int(spvFindLSB(_439 & uint((_444 < 31) ? (~((1 << ((_444 + 1) & 31)) - 1)) : 0)));
                    if (_445 >= 0)
                    {
                        _437 = _445;
                        break;
                    }
                    _448 = _441 + 1u;
                    _447 = Fwd_TileLightMask.read(uint((_448 + _394))).x;
                    _444 = _445;
                    _439 = _447;
                    _441 = _448;
                    continue;
                }
                else
                {
                    _437 = _444;
                    break;
                }
            }
            uint _470 = uint(_437) + (_441 * 32u);
            int _473 = int(Fwd_TiledLightsShadeInfo._m0[_470].lightType);
            if ((_437 < 0) || (_473 > 4))
            {
                break;
            }
            if (((_473 == 1) && (_434 < 1.0)) && true)
            {
                float3 _496 = Fwd_TiledLightsShadeInfo._m0[_470].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _500 = dot(Fwd_TiledLightsShadeInfo._m0[_470].projectorMatrix[0u].xyz, _496);
                float _504 = dot(Fwd_TiledLightsShadeInfo._m0[_470].projectorMatrix[1u].xyz, _496);
                float _508 = dot(Fwd_TiledLightsShadeInfo._m0[_470].projectorMatrix[2u].xyz, _496);
                float3 _509 = float3(_500, _504, _508);
                float3 _620;
                float3 _621;
                float _622;
                if (((abs(_500) < 1.0) && (abs(_504) < 1.0)) && (abs(_508) < 1.0))
                {
                    float3 _520 = _509 * _509;
                    float3 _521 = _520.yzx;
                    float3 _522 = _520.zxy;
                    float3 _535 = (_509 * sqrt((float3(1.0) - ((_521 + _522) * 0.5)) + ((_521 * _522) * 0.3333333432674407958984375))) * 1.0;
                    float _541 = fast::clamp(fast::clamp(1.0 + dot(_535, -_535), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_470].attenuationParams)[1], 0.0, 1.0);
                    float _557 = (1.0 - _434) * (((_541 * _541) * (3.0 - (2.0 * _541))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_470].attenuationParams)[0]);
                    float _559 = float(Fwd_TiledLightsShadeInfo._m0[_470].resIndex & 65535u);
                    float4 _563 = float4(_263, _559);
                    float3 _573 = Fwd_TiledLightsShadeInfo._m0[_470].color.xyz * _557;
                    float3 _584 = fast::normalize(reflect(_395, _263));
                    float3 _590 = select((_496 + Fwd_TiledLightsShadeInfo._m0[_470].shadowMatrix[0u].xyz) / _584, (_496 + Fwd_TiledLightsShadeInfo._m0[_470].shadowMatrix[1u].xyz) / _584, _584 > float3(0.0));
                    float4 _603 = float4((-_496) + (_584 * precise::min(precise::min(_590.x, _590.y), _590.z)), _559);
                    float4 _607 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _603.xyz, uint(rint(_603.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_470].resIndex >> 24u) & 255u), _398)));
                    _620 = _429 + ((((float3(_607.xyz) * _407).xyz * _573) * _424) * Fwd_TiledLightsShadeInfo._m0[_470].color.w);
                    _621 = _432 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _563.xyz, uint(rint(_563.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_470].resIndex >> 16u) & 255u))).xyz).xyz * _573) * _417);
                    _622 = _434 + _557;
                }
                else
                {
                    _620 = _429;
                    _621 = _432;
                    _622 = _434;
                }
                _430 = _620;
                _433 = _621;
                _435 = _622;
            }
            else
            {
                _430 = _429;
                _433 = _432;
                _435 = _434;
            }
            _429 = _430;
            _432 = _433;
            _434 = _435;
            _436 = _437;
            _438 = _439;
            _440 = _441;
            continue;
        }
        float3 _626;
        float3 _628;
        _626 = _429;
        _628 = _432;
        uint _624;
        float3 _627;
        float3 _629;
        uint _631;
        int _633;
        uint _623 = _439;
        uint _630 = _441;
        int _632 = _437;
        for (;;)
        {
            if (_632 < 0)
            {
                break;
            }
            uint _650 = uint(_632) + (_630 * 32u);
            int _653 = int(Fwd_TiledLightsShadeInfo._m0[_650].lightType);
            float3 _664 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _665 = Fwd_TiledLightsShadeInfo._m0[_650].posRad.xyz - _664;
            float _668 = length(_665);
            if ((true && (_653 > 4)) && (_668 < Fwd_TiledLightsShadeInfo._m0[_650].posRad.w))
            {
                float3 _674 = fast::normalize(_665);
                float _683 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_650].posRad.w - _668) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_650].posRad.w), 0.0, 1.0);
                float _687 = 1.0 + (precise::max(_668 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_650].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_650].attenuationParams)[0]);
                float _690 = (_683 * _683) / (_687 * _687);
                float3 _691 = Fwd_TiledLightsShadeInfo._m0[_650].color.xyz * _690;
                float3 _788;
                bool _789;
                bool _790;
                if (_653 == 6)
                {
                    float3 _785;
                    bool _786;
                    bool _787;
                    if (_690 > 0.0)
                    {
                        float4 _749 = float4(_664, 1.0) * Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix;
                        float _750 = _749.w;
                        float2 _753 = _749.xy / float2(_750);
                        float _755 = _753.x;
                        float _756 = _753.y;
                        bool _762 = ((_750 < 0.0) || (precise::min(_755, _756) < 0.0)) || (precise::max(_755, _756) > 1.0);
                        float3 _779;
                        if (_762)
                        {
                            _779 = _691;
                        }
                        else
                        {
                            float3 _773 = float3(_755, _756, float(Fwd_TiledLightsShadeInfo._m0[_650].resIndex & 65535u));
                            _779 = _691 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _773.xy, uint(rint(_773.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_650].resIndex >> 16u) & 255u))).xxx;
                        }
                        _785 = _779;
                        _786 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_650].shadowParams)[0] > 0.0) ? true : false;
                        _787 = _762 ? true : false;
                    }
                    else
                    {
                        _785 = _691;
                        _786 = false;
                        _787 = false;
                    }
                    _788 = _785;
                    _789 = _786;
                    _790 = _787;
                }
                else
                {
                    bool _696 = _653 == 7;
                    bool _738;
                    if (_696)
                    {
                        float3 _699 = abs(_665);
                        float _700 = _699.x;
                        float _701 = _699.y;
                        float _703 = _699.z;
                        _738 = Fwd_TiledLightsShadeInfo._m0[_650].resIndex != uint((((int(_700 > _701) * int(_700 > _703)) * int(_665.x == _700)) + ((int(_700 <= _701) * int(_701 > _703)) * (2 + int(_665.y == _701)))) + ((int(_700 <= _703) * int(_701 <= _703)) * (4 + int(_665.z == _703))));
                    }
                    else
                    {
                        _738 = false;
                    }
                    _788 = _691;
                    _789 = _696 ? true : false;
                    _790 = _738;
                }
                float3 _1764;
                float3 _1765;
                if (!_790)
                {
                    float _805;
                    if (_789)
                    {
                        uint3 _800 = uint3(int3(_276, _277, int(Fwd_TiledLightsShadeInfo._m0[_650].shadowMaskIndex)));
                        _805 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_800.xy), uint(_800.z), 0u)).x;
                    }
                    else
                    {
                        _805 = 1.0;
                    }
                    float3 _806 = _788 * _805;
                    float _813 = fast::clamp(dot(_263, _674), 0.0, 1.0);
                    float3 _1757;
                    float3 _1758;
                    if (_653 == 8)
                    {
                        float _869 = float(Fwd_TiledLightsShadeInfo._m0[_650].resIndex & 65535u);
                        float3 _1755;
                        float3 _1756;
                        do
                        {
                            float3 _876 = float3(Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[0].z);
                            float3 _880 = float3(Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[1].z);
                            float3 _884 = float3(Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[2].z);
                            float3 _888 = float3(Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[3].z);
                            uint _890 = uint(Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[0].w);
                            bool _892 = Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[1].w != 0.0;
                            bool _894 = Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[2].w != 0.0;
                            float3 _904 = _876 - in.in_var_TEXCOORD3.xyz;
                            bool _906 = dot(_904, cross(_880 - _876, _888 - _876)) < 0.0;
                            bool _907 = !_892;
                            if (_906 && _907)
                            {
                                _1755 = float3(0.0);
                                _1756 = float3(0.0);
                                break;
                            }
                            float _913 = fast::clamp(dot(_263, _396), 0.0, 1.0);
                            float2 _918 = (float2(precise::max(_336, 0.0199999995529651641845703125), sqrt(1.0 - _913)) * 0.984375) + float2(0.0078125);
                            float4 _922 = LTCTex_1.sample(SampStateTrilinearClamp, _918, level(0.0));
                            float4 _926 = LTCTex_2.sample(SampStateTrilinearClamp, _918, level(0.0));
                            float3x3 _933 = float3x3(float3(_922.x, 0.0, _922.z), float3(0.0, 1.0, 0.0), float3(_922.y, 0.0, _922.w));
                            float3 _936 = fast::normalize(_396 - (_263 * _913));
                            float3 _937 = cross(_263, _936);
                            float3 _1745;
                            float3 _1746;
                            if (_890 == 1u)
                            {
                                float3x3 _1435 = float3x3(_936, _937, _263);
                                float3x3 _1436 = _1435 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1437 = _904 * _1436;
                                float3 _1438 = _880 - in.in_var_TEXCOORD3.xyz;
                                float3 _1439 = _1438 * _1436;
                                float3 _1440 = _884 - in.in_var_TEXCOORD3.xyz;
                                float3 _1442 = _888 - in.in_var_TEXCOORD3.xyz;
                                float3 _1443 = _1442 * _1436;
                                float3 _1486;
                                if (_894)
                                {
                                    float3 _1446 = _1439 - _1437;
                                    float3 _1447 = _1443 - _1437;
                                    float3 _1448 = cross(_1446, _1447);
                                    float _1449 = dot(_1448, _1448);
                                    float _1450 = dot(_1448, _1437);
                                    float3 _1454 = ((_1448 * _1450) / float3(_1449)) - _1437;
                                    float _1455 = dot(_1446, _1447);
                                    float _1457 = 1.0 / dot(_1446, _1446);
                                    float3 _1460 = _1447 - ((_1446 * _1455) * _1457);
                                    float _1463 = dot(_1460, _1454) / dot(_1460, _1460);
                                    float3 _1478 = float3(float2(0.125) + (float2((dot(_1446, _1454) * _1457) - ((_1455 * _1457) * _1463), _1463) * 0.75), _869);
                                    _1486 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1478.xy, uint(rint(_1478.z)), level(log(2048.0 * (abs(_1450) / powr(_1449, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1486 = float3(1.0);
                                }
                                float3 _1487 = fast::normalize(_1437);
                                float3 _1488 = fast::normalize(_1439);
                                float3 _1489 = fast::normalize(_1440 * _1436);
                                float3 _1490 = fast::normalize(_1443);
                                float _1491 = dot(_1487, _1488);
                                float _1492 = abs(_1491);
                                float _1500 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1492)) * _1492)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1492) * _1492));
                                float _1511 = dot(_1488, _1489);
                                float _1512 = abs(_1511);
                                float _1520 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1512)) * _1512)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1512) * _1512));
                                float _1532 = dot(_1489, _1490);
                                float _1533 = abs(_1532);
                                float _1541 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1533)) * _1533)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1533) * _1533));
                                float _1553 = dot(_1490, _1487);
                                float _1554 = abs(_1553);
                                float _1562 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1554)) * _1554)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1554) * _1554));
                                float3 _1573 = (((cross(_1487, _1488) * ((_1491 > 0.0) ? _1500 : ((0.5 * rsqrt(precise::max(1.0 - (_1491 * _1491), 1.0000000116860974230803549289703e-07))) - _1500))) + (cross(_1488, _1489) * ((_1511 > 0.0) ? _1520 : ((0.5 * rsqrt(precise::max(1.0 - (_1511 * _1511), 1.0000000116860974230803549289703e-07))) - _1520)))) + (cross(_1489, _1490) * ((_1532 > 0.0) ? _1541 : ((0.5 * rsqrt(precise::max(1.0 - (_1532 * _1532), 1.0000000116860974230803549289703e-07))) - _1541)))) + (cross(_1490, _1487) * ((_1553 > 0.0) ? _1562 : ((0.5 * rsqrt(precise::max(1.0 - (_1553 * _1553), 1.0000000116860974230803549289703e-07))) - _1562)));
                                float _1574 = length(_1573);
                                float3x3 _1592 = _1435 * _933;
                                float3 _1593 = _904 * _1592;
                                float3 _1594 = _1438 * _1592;
                                float3 _1596 = _1442 * _1592;
                                float3 _1639;
                                if (_894)
                                {
                                    float3 _1599 = _1594 - _1593;
                                    float3 _1600 = _1596 - _1593;
                                    float3 _1601 = cross(_1599, _1600);
                                    float _1602 = dot(_1601, _1601);
                                    float _1603 = dot(_1601, _1593);
                                    float3 _1607 = ((_1601 * _1603) / float3(_1602)) - _1593;
                                    float _1608 = dot(_1599, _1600);
                                    float _1610 = 1.0 / dot(_1599, _1599);
                                    float3 _1613 = _1600 - ((_1599 * _1608) * _1610);
                                    float _1616 = dot(_1613, _1607) / dot(_1613, _1613);
                                    float3 _1631 = float3(float2(0.125) + (float2((dot(_1599, _1607) * _1610) - ((_1608 * _1610) * _1616), _1616) * 0.75), _869);
                                    _1639 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1631.xy, uint(rint(_1631.z)), level(log(2048.0 * (abs(_1603) / powr(_1602, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1639 = float3(1.0);
                                }
                                float3 _1640 = fast::normalize(_1593);
                                float3 _1641 = fast::normalize(_1594);
                                float3 _1642 = fast::normalize(_1440 * _1592);
                                float3 _1643 = fast::normalize(_1596);
                                float _1644 = dot(_1640, _1641);
                                float _1645 = abs(_1644);
                                float _1653 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1645)) * _1645)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1645) * _1645));
                                float _1664 = dot(_1641, _1642);
                                float _1665 = abs(_1664);
                                float _1673 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1665)) * _1665)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1665) * _1665));
                                float _1685 = dot(_1642, _1643);
                                float _1686 = abs(_1685);
                                float _1694 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1686)) * _1686)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1686) * _1686));
                                float _1706 = dot(_1643, _1640);
                                float _1707 = abs(_1706);
                                float _1715 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1707)) * _1707)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1707) * _1707));
                                float3 _1726 = (((cross(_1640, _1641) * ((_1644 > 0.0) ? _1653 : ((0.5 * rsqrt(precise::max(1.0 - (_1644 * _1644), 1.0000000116860974230803549289703e-07))) - _1653))) + (cross(_1641, _1642) * ((_1664 > 0.0) ? _1673 : ((0.5 * rsqrt(precise::max(1.0 - (_1664 * _1664), 1.0000000116860974230803549289703e-07))) - _1673)))) + (cross(_1642, _1643) * ((_1685 > 0.0) ? _1694 : ((0.5 * rsqrt(precise::max(1.0 - (_1685 * _1685), 1.0000000116860974230803549289703e-07))) - _1694)))) + (cross(_1643, _1640) * ((_1706 > 0.0) ? _1715 : ((0.5 * rsqrt(precise::max(1.0 - (_1706 * _1706), 1.0000000116860974230803549289703e-07))) - _1715)));
                                float _1727 = length(_1726);
                                float _1728 = _1726.z;
                                _1745 = float3(_1574 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_906 ? (-_1573.z) : _1573.z) / _1574) * 0.5) + 0.5, _1574) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1486;
                                _1746 = float3(_1727 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_906 ? (-_1728) : _1728) / _1727) * 0.5) + 0.5, _1727) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1639;
                            }
                            else
                            {
                                float3 _1433;
                                float3 _1434;
                                if (_890 == 2u)
                                {
                                    float3 _956;
                                    float3 _958;
                                    float3 _960;
                                    float3 _1195;
                                    do
                                    {
                                        float3x3 _949 = float3x3(_936, _937, _263);
                                        float3 _950 = _904 * _949;
                                        float3 _952 = (_880 - in.in_var_TEXCOORD3.xyz) * _949;
                                        float3 _954 = (_884 - in.in_var_TEXCOORD3.xyz) * _949;
                                        _956 = (_950 + _954) * 0.5;
                                        _958 = (_952 - _954) * 0.5;
                                        _960 = (_952 - _950) * 0.5;
                                        float3 _961 = _956 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _962 = _958 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _963 = _960 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _965 = dot(cross(_962, _963), _961);
                                        bool _966 = _965 < 9.9999999747524270787835121154785e-07;
                                        if (_907 && _966)
                                        {
                                            _1195 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_892 && _966) && (_965 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1195 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _976 = dot(_962, _962);
                                        float _977 = dot(_963, _963);
                                        float _978 = dot(_962, _963);
                                        float _980 = _976 * _977;
                                        float _1033;
                                        float _1034;
                                        float3 _1035;
                                        float3 _1036;
                                        if ((abs(_978) / sqrt(_980)) > 0.001000000047497451305389404296875)
                                        {
                                            float _993 = _976 + _977;
                                            float _998 = 2.0 * sqrt(((-_978) * _978) + _980);
                                            float _1001 = 0.5 * sqrt(_993 - _998);
                                            float _1004 = 0.5 * sqrt(_993 + _998);
                                            float _1005 = _1001 + _1004;
                                            float _1006 = _1001 - _1004;
                                            float _1007 = _1005 * _1005;
                                            float _1008 = _1006 * _1006;
                                            float3 _1027;
                                            float3 _1028;
                                            if (_976 > _977)
                                            {
                                                float3 _1020 = _962 * _978;
                                                _1027 = _1020 + (_963 * (_1008 - _976));
                                                _1028 = _1020 + (_963 * (_1007 - _976));
                                            }
                                            else
                                            {
                                                float3 _1013 = _963 * _978;
                                                _1027 = _1013 + (_962 * (_1008 - _977));
                                                _1028 = _1013 + (_962 * (_1007 - _977));
                                            }
                                            _1033 = 1.0 / _1008;
                                            _1034 = 1.0 / _1007;
                                            _1035 = fast::normalize(_1027);
                                            _1036 = fast::normalize(_1028);
                                        }
                                        else
                                        {
                                            float _987 = 1.0 / _976;
                                            float _988 = 1.0 / _977;
                                            _1033 = _988;
                                            _1034 = _987;
                                            _1035 = _963 * sqrt(_988);
                                            _1036 = _962 * sqrt(_987);
                                        }
                                        float3 _1037 = cross(_1036, _1035);
                                        float3 _1043;
                                        if (dot(_961, _1037) < 0.0)
                                        {
                                            _1043 = _1037 * (-1.0);
                                        }
                                        else
                                        {
                                            _1043 = _1037;
                                        }
                                        float _1044 = dot(_1043, _961);
                                        float _1046 = dot(_1036, _961) / _1044;
                                        float _1048 = dot(_1035, _961) / _1044;
                                        float _1049 = _1044 * _1044;
                                        float _1050 = _1034 * _1049;
                                        float _1051 = _1033 * _1049;
                                        float _1052 = _1050 * _1051;
                                        float _1054 = 1.0 + (_1046 * _1046);
                                        float _1055 = _1048 * _1048;
                                        float4 _1065 = float4(_1052, ((_1052 * (_1054 + _1055)) - _1050) - _1051, (1.0 - (_1050 * _1054)) - (_1051 * (1.0 + _1055)), 1.0);
                                        float2 _1067 = _1065.yz * float2(0.3333333432674407958984375);
                                        float _1069 = _1067.y;
                                        float _1070 = _1067.x;
                                        float _1071 = -_1069;
                                        float _1073 = (_1071 * _1069) + _1070;
                                        float _1074 = -_1070;
                                        float _1076 = (_1074 * _1069) + _1052;
                                        float _1079 = dot(float2(_1069, _1074), float4(_1065.x, _1067.x, _1067.y, _1065.w).xy);
                                        float _1089 = sqrt(dot(float2(4.0 * _1073, -_1076), float3(_1073, _1076, _1079).zy));
                                        float _1092 = precise::atan2(_1089, -((((-2.0) * _1069) * _1073) + _1076)) * 0.3333333432674407958984375;
                                        float _1095 = 2.0 * sqrt(-_1073);
                                        float _1097 = _1095 * cos(_1092);
                                        float _1100 = _1095 * cos(_1092 + 2.0943334102630615234375);
                                        float _1105 = (((_1097 + _1100) > (2.0 * _1069)) ? _1097 : _1100) - _1069;
                                        float _1106 = -_1052;
                                        float _1108 = 2.0 * _1070;
                                        float _1114 = precise::atan2(_1052 * _1089, -((_1106 * _1076) + (_1108 * _1079))) * 0.3333333432674407958984375;
                                        float _1117 = 2.0 * sqrt(-_1079);
                                        float _1119 = _1117 * cos(_1114);
                                        float _1122 = _1117 * cos(_1114 + 2.0943334102630615234375);
                                        float _1126 = (((_1119 + _1122) < _1108) ? _1119 : _1122) + _1070;
                                        float _1129 = ((-_1105) * _1126) - _1106;
                                        float _1137 = _1106 / _1126;
                                        float _1138 = ((_1070 * _1129) - (_1069 * (_1105 * _1106))) / ((_1071 * _1129) + (_1070 * _1126));
                                        float3 _1139 = float3(_1137, _1138, _1105);
                                        float3 _1154;
                                        if ((_1137 < _1138) && (_1137 < _1105))
                                        {
                                            _1154 = _1139.yxz;
                                        }
                                        else
                                        {
                                            float3 _1152;
                                            if ((_1105 < _1137) && (_1105 < _1138))
                                            {
                                                _1152 = _1139.xzy;
                                            }
                                            else
                                            {
                                                _1152 = _1139;
                                            }
                                            _1154 = _1152;
                                        }
                                        float _1169 = -_1154.y;
                                        float _1171 = sqrt(_1169 / _1154.z);
                                        float _1173 = sqrt(_1169 / _1154.x);
                                        float _1181 = (_1171 * _1173) * rsqrt((1.0 + (_1171 * _1171)) * (1.0 + (_1173 * _1173)));
                                        _1195 = float3(_1181 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1050 * _1046) / (_1050 - _1154.y), (_1051 * _1048) / (_1051 - _1154.y), 1.0) * transpose(float3x3(_1036, _1035, _1043))).z * 0.5) + 0.5, _1181) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1432;
                                    do
                                    {
                                        float3 _1198 = _956 * _933;
                                        float3 _1199 = _958 * _933;
                                        float3 _1200 = _960 * _933;
                                        float _1202 = dot(cross(_1199, _1200), _1198);
                                        bool _1203 = _1202 < 9.9999999747524270787835121154785e-07;
                                        if (_907 && _1203)
                                        {
                                            _1432 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_892 && _1203) && (_1202 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1432 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1213 = dot(_1199, _1199);
                                        float _1214 = dot(_1200, _1200);
                                        float _1215 = dot(_1199, _1200);
                                        float _1217 = _1213 * _1214;
                                        float _1270;
                                        float _1271;
                                        float3 _1272;
                                        float3 _1273;
                                        if ((abs(_1215) / sqrt(_1217)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1230 = _1213 + _1214;
                                            float _1235 = 2.0 * sqrt(((-_1215) * _1215) + _1217);
                                            float _1238 = 0.5 * sqrt(_1230 - _1235);
                                            float _1241 = 0.5 * sqrt(_1230 + _1235);
                                            float _1242 = _1238 + _1241;
                                            float _1243 = _1238 - _1241;
                                            float _1244 = _1242 * _1242;
                                            float _1245 = _1243 * _1243;
                                            float3 _1264;
                                            float3 _1265;
                                            if (_1213 > _1214)
                                            {
                                                float3 _1257 = _1199 * _1215;
                                                _1264 = _1257 + (_1200 * (_1245 - _1213));
                                                _1265 = _1257 + (_1200 * (_1244 - _1213));
                                            }
                                            else
                                            {
                                                float3 _1250 = _1200 * _1215;
                                                _1264 = _1250 + (_1199 * (_1245 - _1214));
                                                _1265 = _1250 + (_1199 * (_1244 - _1214));
                                            }
                                            _1270 = 1.0 / _1245;
                                            _1271 = 1.0 / _1244;
                                            _1272 = fast::normalize(_1264);
                                            _1273 = fast::normalize(_1265);
                                        }
                                        else
                                        {
                                            float _1224 = 1.0 / _1213;
                                            float _1225 = 1.0 / _1214;
                                            _1270 = _1225;
                                            _1271 = _1224;
                                            _1272 = _1200 * sqrt(_1225);
                                            _1273 = _1199 * sqrt(_1224);
                                        }
                                        float3 _1274 = cross(_1273, _1272);
                                        float3 _1280;
                                        if (dot(_1198, _1274) < 0.0)
                                        {
                                            _1280 = _1274 * (-1.0);
                                        }
                                        else
                                        {
                                            _1280 = _1274;
                                        }
                                        float _1281 = dot(_1280, _1198);
                                        float _1283 = dot(_1273, _1198) / _1281;
                                        float _1285 = dot(_1272, _1198) / _1281;
                                        float _1286 = _1281 * _1281;
                                        float _1287 = _1271 * _1286;
                                        float _1288 = _1270 * _1286;
                                        float _1289 = _1287 * _1288;
                                        float _1291 = 1.0 + (_1283 * _1283);
                                        float _1292 = _1285 * _1285;
                                        float4 _1302 = float4(_1289, ((_1289 * (_1291 + _1292)) - _1287) - _1288, (1.0 - (_1287 * _1291)) - (_1288 * (1.0 + _1292)), 1.0);
                                        float2 _1304 = _1302.yz * float2(0.3333333432674407958984375);
                                        float _1306 = _1304.y;
                                        float _1307 = _1304.x;
                                        float _1308 = -_1306;
                                        float _1310 = (_1308 * _1306) + _1307;
                                        float _1311 = -_1307;
                                        float _1313 = (_1311 * _1306) + _1289;
                                        float _1316 = dot(float2(_1306, _1311), float4(_1302.x, _1304.x, _1304.y, _1302.w).xy);
                                        float _1326 = sqrt(dot(float2(4.0 * _1310, -_1313), float3(_1310, _1313, _1316).zy));
                                        float _1329 = precise::atan2(_1326, -((((-2.0) * _1306) * _1310) + _1313)) * 0.3333333432674407958984375;
                                        float _1332 = 2.0 * sqrt(-_1310);
                                        float _1334 = _1332 * cos(_1329);
                                        float _1337 = _1332 * cos(_1329 + 2.0943334102630615234375);
                                        float _1342 = (((_1334 + _1337) > (2.0 * _1306)) ? _1334 : _1337) - _1306;
                                        float _1343 = -_1289;
                                        float _1345 = 2.0 * _1307;
                                        float _1351 = precise::atan2(_1289 * _1326, -((_1343 * _1313) + (_1345 * _1316))) * 0.3333333432674407958984375;
                                        float _1354 = 2.0 * sqrt(-_1316);
                                        float _1356 = _1354 * cos(_1351);
                                        float _1359 = _1354 * cos(_1351 + 2.0943334102630615234375);
                                        float _1363 = (((_1356 + _1359) < _1345) ? _1356 : _1359) + _1307;
                                        float _1366 = ((-_1342) * _1363) - _1343;
                                        float _1374 = _1343 / _1363;
                                        float _1375 = ((_1307 * _1366) - (_1306 * (_1342 * _1343))) / ((_1308 * _1366) + (_1307 * _1363));
                                        float3 _1376 = float3(_1374, _1375, _1342);
                                        float3 _1391;
                                        if ((_1374 < _1375) && (_1374 < _1342))
                                        {
                                            _1391 = _1376.yxz;
                                        }
                                        else
                                        {
                                            float3 _1389;
                                            if ((_1342 < _1374) && (_1342 < _1375))
                                            {
                                                _1389 = _1376.xzy;
                                            }
                                            else
                                            {
                                                _1389 = _1376;
                                            }
                                            _1391 = _1389;
                                        }
                                        float _1406 = -_1391.y;
                                        float _1408 = sqrt(_1406 / _1391.z);
                                        float _1410 = sqrt(_1406 / _1391.x);
                                        float _1418 = (_1408 * _1410) * rsqrt((1.0 + (_1408 * _1408)) * (1.0 + (_1410 * _1410)));
                                        _1432 = float3(_1418 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1287 * _1283) / (_1287 - _1391.y), (_1288 * _1285) / (_1288 - _1391.y), 1.0) * transpose(float3x3(_1273, _1272, _1280))).z * 0.5) + 0.5, _1418) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1433 = _1195;
                                    _1434 = _1432;
                                }
                                else
                                {
                                    _1433 = float3(0.0);
                                    _1434 = float3(0.0);
                                }
                                _1745 = _1433;
                                _1746 = _1434;
                            }
                            _1755 = _1745;
                            _1756 = _1746 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_650].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _263), 0.0, 1.0)) * _926.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _926.y));
                            break;
                        } while(false);
                        _1757 = _1755;
                        _1758 = _1756;
                    }
                    else
                    {
                        float3 _819 = fast::normalize(_292 + _674);
                        float3 _822 = float3(_813);
                        float3 _823 = float3(fast::clamp(dot(_292, _819), 0.0, 1.0));
                        float3 _827 = _311 + (((_823 * 2.0) * _823) * _297);
                        float _828 = _827.x;
                        float3 _829 = float3(1.0) - _822;
                        float _830 = _829.x;
                        float3 _841;
                        _841.x = (_822 * ((mix(1.0, _828, (((_830 * _830) * _830) * _830) * _830) * mix(1.0, _828, _329)) * _310)).x;
                        float _843 = fast::clamp(dot(_263, _819), 0.0, 1.0);
                        float _847 = (((_843 * _338) - _843) * _843) + 1.0;
                        _1757 = _841;
                        _1758 = (mix(PER_MATERIAL.MatSpecColor.xyz, _367, float3(powr(1.0 - fast::clamp(dot(_674, _819), 0.0, 1.0), 5.0))) * ((_338 / (_847 * _847)) * (0.5 / ((_813 * _352) + (_304 * sqrt(((((-_813) * _338) + _813) * _813) + _338)))))) * _813;
                    }
                    _1764 = _626 + (_1758 * _806);
                    _1765 = _628 + (_806 * _1757.x);
                }
                else
                {
                    _1764 = _626;
                    _1765 = _628;
                }
                _627 = _1764;
                _629 = _1765;
            }
            else
            {
                _627 = _626;
                _629 = _628;
            }
            _624 = _623;
            _631 = _630;
            int _1768;
            uint _1770;
            uint _1771;
            int _1767 = _632;
            for (;;)
            {
                if (_631 < 8u)
                {
                    _1768 = int(spvFindLSB(_624 & uint((_1767 < 31) ? (~((1 << ((_1767 + 1) & 31)) - 1)) : 0)));
                    if (_1768 >= 0)
                    {
                        _633 = _1768;
                        break;
                    }
                    _1771 = _631 + 1u;
                    _1770 = Fwd_TileLightMask.read(uint((_1771 + _394))).x;
                    _1767 = _1768;
                    _624 = _1770;
                    _631 = _1771;
                    continue;
                }
                else
                {
                    _633 = _1767;
                    break;
                }
            }
            _623 = _624;
            _626 = _627;
            _628 = _629;
            _630 = _631;
            _632 = _633;
            continue;
        }
        float3 _644 = ((_628 * (((PER_MATERIAL.MatDifColor.xyz * _254.xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _626) + _201;
        float4 _645 = float4(_644.x, _644.y, _644.z, float4(0.0).w);
        _645.w = 1.0;
        _1791 = float4(_645.x, _645.y, _645.z, _645.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1791;
    return out;
}

