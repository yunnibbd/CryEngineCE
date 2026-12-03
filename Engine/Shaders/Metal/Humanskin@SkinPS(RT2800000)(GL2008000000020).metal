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
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float3 _0Melanin_1SSSIndex_2TranslucencyMultiplier_3;
    float2 _0_1WrinklesBlend_2_3;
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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
    float4 CD_SkinningInfo;
    float4 CD_WrinklesMask0;
    float4 CD_WrinklesMask1;
    float4 CD_WrinklesMask2;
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

constant float3 _177 = {};
constant float3 _178 = {};

struct SkinPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SkinPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment SkinPS_out SkinPS(SkinPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> customSecondaryTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> specularTex [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(6)]], texture2d<float> LTCTex_1 [[texture(7)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(8)]], texture2d_array<float> Fwd_SpotTexArray [[texture(9)]], texture2d<float> customTex [[texture(10)]], texture2d<float> Fwd_RandomRotations [[texture(11)]], texture2d<float> diffuseTex [[texture(12)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(13)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssPointClamp [[sampler(3)]], sampler ssMaterialAnisoHigh [[sampler(4)]])
{
    SkinPS_out out = {};
    float4 _195 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _196 = float3(_195.y, _195.x, _177.z);
    float2 _197 = _195.yx;
    _196.z = sqrt(fast::clamp(1.0 + dot(_197, -_197), 0.0, 1.0));
    float4 _207 = customSecondaryTex.sample(ssPointClamp, in.in_var_TEXCOORD0.xy);
    float4 _208 = _207 * 3.400000095367431640625;
    float4 _237 = customTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float2 _242 = _196.xy + (_237.yx * fast::clamp(((dot(fast::clamp(_208, float4(0.0), float4(1.0)) * float4(_207 < float4(0.3333333432674407958984375)), CBPerDraw.CD_WrinklesMask0) + dot(fast::clamp(_208 + float4(-1.26666676998138427734375), float4(0.0), float4(1.0)) * float4(_207 < float4(0.68627452850341796875)), CBPerDraw.CD_WrinklesMask1)) + dot(fast::clamp(_208 + float4(-2.400000095367431640625), float4(0.0), float4(1.0)), CBPerDraw.CD_WrinklesMask2)) * PER_MATERIAL._0_1WrinklesBlend_2_3.y, 0.0, 1.0));
    float3 _247 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * fast::normalize(float3(_242.x, _242.y, _196.z)));
    float4 _254 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _256 = PER_MATERIAL.MatSpecColor.w * _254.x;
    float4 _260 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _265 = _260.xyz * PER_MATERIAL.MatDifColor.xyz;
    float4 _278 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _280 = PER_MATERIAL.MatSpecColor.xyz * _278.xyz;
    float2 _285 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
    float2 _290 = _285 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _293 = int(_290.x);
    int _294 = int(_290.y);
    int3 _296 = int4(_293, _294, 0, 0).xyz;
    float3 _307 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_296.xy), uint(_296.z), 0).x);
    float3 _309 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _311 = fast::clamp(dot(_247, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _313 = 1.0 - precise::min(_256, 1.0);
    float _314 = _313 * _313;
    float3 _316 = fast::normalize(_309 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _320 = abs(dot(_247, _309));
    float _321 = _320 + 9.9999997473787516355514526367188e-06;
    float3 _322 = float3(_311);
    float3 _324 = float3(fast::clamp(dot(_309, _316), 0.0, 1.0));
    float _327 = mix(1.0, 0.662251651287078857421875, _314);
    float3 _328 = float3(0.5 * _314);
    float3 _332 = _328 + (((_324 * 2.0) * _324) * _314);
    float _333 = _332.x;
    float3 _334 = float3(1.0) - _322;
    float _335 = _334.x;
    float3 _341 = float3(1.0) - precise::max(float3(_321), float3(0.100000001490116119384765625));
    float _342 = _341.x;
    float _346 = (((_342 * _342) * _342) * _342) * _342;
    float _352 = 1.0 - _256;
    float _353 = _352 * _352;
    float _354 = precise::max(_353, 0.001000000047497451305389404296875);
    float _355 = _354 * _354;
    float _357 = fast::clamp(dot(_247, _316), 0.0, 1.0);
    float _361 = (((_357 * _355) - _357) * _357) + 1.0;
    float _369 = sqrt((((((-9.9999997473787516355514526367188e-06) - _320) * _355) + _321) * _321) + _355);
    float3 _384 = float3(fast::clamp(dot(_280, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    uint2 _398 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _400 = _398.x;
    uint _411 = ((uint(_285.y * float(_398.y)) * _400) + uint(_285.x * float(_400))) * 8u;
    float3 _412 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _413 = -_412;
    float _415 = 6.0 - (_256 * 6.0);
    float _417 = fast::clamp(dot(_413, _247), 0.0, 1.0);
    float4 _421 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_417, _256), level(0.0));
    float3 _424 = mix(_421.xxx, _421.yyy, _280);
    float4 _427 = Fwd_RandomRotations.read(uint2(uint2(_290)), 0u);
    float _428 = _427.w;
    float _430 = fast::clamp(1.0 - _428, 0.0, 1.0);
    float _433 = fast::clamp(1.0 - (_428 * 1.5), 0.0, 1.0);
    float _434 = _430 * _430;
    float _436 = precise::max(_433 * _433, 0.300000011920928955078125);
    float _441 = fast::clamp((powr(_417 + _436, _256) - 1.0) + _436, 0.0, 1.0);
    float3 _445;
    float3 _448;
    _445 = ((mix(_280, _384, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _316), 0.0, 1.0), 5.0))) * ((_355 / (_361 * _361)) * (0.5 / ((_311 * _369) + (_321 * sqrt(((((-_311) * _355) + _311) * _311) + _355)))))) * _311) * _307;
    _448 = _307 * (_322 * ((mix(1.0, _333, (((_335 * _335) * _335) * _335) * _335) * mix(1.0, _333, _346)) * _327)).x;
    float3 _446;
    float3 _449;
    float _451;
    int _453;
    uint _455;
    uint _457;
    int _460;
    float _450 = 0.0;
    int _452 = -1;
    uint _454 = Fwd_TileLightMask._m0[_411];
    uint _456 = 0u;
    for (;;)
    {
        _460 = _452;
        _455 = _454;
        _457 = _456;
        int _461;
        uint _463;
        uint _464;
        for (;;)
        {
            if (_457 < 8u)
            {
                _461 = int(spvFindLSB(_455 & uint((_460 < 31) ? (~((1 << ((_460 + 1) & 31)) - 1)) : 0)));
                if (_461 >= 0)
                {
                    _453 = _461;
                    break;
                }
                _464 = _457 + 1u;
                _463 = Fwd_TileLightMask._m0[_464 + _411];
                _460 = _461;
                _455 = _463;
                _457 = _464;
                continue;
            }
            else
            {
                _453 = _460;
                break;
            }
        }
        uint _485 = uint(_453) + (_457 * 32u);
        int _488 = int(Fwd_TiledLightsShadeInfo._m0[_485].lightType);
        if ((_453 < 0) || (_488 > 4))
        {
            break;
        }
        if (((_488 == 1) && (_450 < 1.0)) && true)
        {
            float3 _511 = Fwd_TiledLightsShadeInfo._m0[_485].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _515 = dot(Fwd_TiledLightsShadeInfo._m0[_485].projectorMatrix[0u].xyz, _511);
            float _519 = dot(Fwd_TiledLightsShadeInfo._m0[_485].projectorMatrix[1u].xyz, _511);
            float _523 = dot(Fwd_TiledLightsShadeInfo._m0[_485].projectorMatrix[2u].xyz, _511);
            float3 _524 = float3(_515, _519, _523);
            float3 _635;
            float3 _636;
            float _637;
            if (((abs(_515) < 1.0) && (abs(_519) < 1.0)) && (abs(_523) < 1.0))
            {
                float3 _535 = _524 * _524;
                float3 _536 = _535.yzx;
                float3 _537 = _535.zxy;
                float3 _550 = (_524 * sqrt((float3(1.0) - ((_536 + _537) * 0.5)) + ((_536 * _537) * 0.3333333432674407958984375))) * 1.0;
                float _556 = fast::clamp(fast::clamp(1.0 + dot(_550, -_550), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_485].attenuationParams)[1], 0.0, 1.0);
                float _572 = (1.0 - _450) * (((_556 * _556) * (3.0 - (2.0 * _556))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_485].attenuationParams)[0]);
                float _574 = float(Fwd_TiledLightsShadeInfo._m0[_485].resIndex & 65535u);
                float4 _578 = float4(_247, _574);
                float3 _588 = Fwd_TiledLightsShadeInfo._m0[_485].color.xyz * _572;
                float3 _599 = fast::normalize(reflect(_412, _247));
                float3 _605 = select((_511 + Fwd_TiledLightsShadeInfo._m0[_485].shadowMatrix[0u].xyz) / _599, (_511 + Fwd_TiledLightsShadeInfo._m0[_485].shadowMatrix[1u].xyz) / _599, _599 > float3(0.0));
                float3 _613 = (-_511) + (_599 * precise::min(precise::min(_605.x, _605.y), _605.z));
                float4 _618 = float4(_613, _574);
                _635 = _445 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _618.xyz, uint(rint(_618.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_485].resIndex >> 24u) & 255u), _415))).xyz) * _424).xyz * _588) * _441) * Fwd_TiledLightsShadeInfo._m0[_485].color.w);
                _636 = _448 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _578.xyz, uint(rint(_578.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_485].resIndex >> 16u) & 255u))).xyz).xyz * _588) * _434);
                _637 = _450 + _572;
            }
            else
            {
                _635 = _445;
                _636 = _448;
                _637 = _450;
            }
            _446 = _635;
            _449 = _636;
            _451 = _637;
        }
        else
        {
            _446 = _445;
            _449 = _448;
            _451 = _450;
        }
        _445 = _446;
        _448 = _449;
        _450 = _451;
        _452 = _453;
        _454 = _455;
        _456 = _457;
        continue;
    }
    float3 _641;
    float3 _643;
    _641 = _445;
    _643 = _448;
    uint _639;
    float3 _642;
    float3 _644;
    uint _646;
    int _648;
    uint _638 = _455;
    uint _645 = _457;
    int _647 = _453;
    for (;;)
    {
        if (_647 < 0)
        {
            break;
        }
        uint _662 = uint(_647) + (_645 * 32u);
        int _665 = int(Fwd_TiledLightsShadeInfo._m0[_662].lightType);
        float3 _676 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _677 = Fwd_TiledLightsShadeInfo._m0[_662].posRad.xyz - _676;
        float _680 = length(_677);
        if ((true && (_665 > 4)) && (_680 < Fwd_TiledLightsShadeInfo._m0[_662].posRad.w))
        {
            float3 _686 = fast::normalize(_677);
            float _695 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_662].posRad.w - _680) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_662].posRad.w), 0.0, 1.0);
            float _699 = 1.0 + (precise::max(_680 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_662].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_662].attenuationParams)[0]);
            float _702 = (_695 * _695) / (_699 * _699);
            float3 _703 = Fwd_TiledLightsShadeInfo._m0[_662].color.xyz * _702;
            float3 _800;
            bool _801;
            bool _802;
            if (_665 == 6)
            {
                float3 _797;
                bool _798;
                bool _799;
                if (_702 > 0.0)
                {
                    float4 _761 = float4(_676, 1.0) * Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix;
                    float _762 = _761.w;
                    float2 _765 = _761.xy / float2(_762);
                    float _767 = _765.x;
                    float _768 = _765.y;
                    bool _774 = ((_762 < 0.0) || (precise::min(_767, _768) < 0.0)) || (precise::max(_767, _768) > 1.0);
                    float3 _791;
                    if (_774)
                    {
                        _791 = _703;
                    }
                    else
                    {
                        float3 _785 = float3(_767, _768, float(Fwd_TiledLightsShadeInfo._m0[_662].resIndex & 65535u));
                        _791 = _703 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _785.xy, uint(rint(_785.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_662].resIndex >> 16u) & 255u))).xxx;
                    }
                    _797 = _791;
                    _798 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_662].shadowParams)[0] > 0.0) ? true : false;
                    _799 = _774 ? true : false;
                }
                else
                {
                    _797 = _703;
                    _798 = false;
                    _799 = false;
                }
                _800 = _797;
                _801 = _798;
                _802 = _799;
            }
            else
            {
                bool _708 = _665 == 7;
                bool _750;
                if (_708)
                {
                    float3 _711 = abs(_677);
                    float _712 = _711.x;
                    float _713 = _711.y;
                    float _715 = _711.z;
                    _750 = Fwd_TiledLightsShadeInfo._m0[_662].resIndex != uint((((int(_712 > _713) * int(_712 > _715)) * int(_677.x == _712)) + ((int(_712 <= _713) * int(_713 > _715)) * (2 + int(_677.y == _713)))) + ((int(_712 <= _715) * int(_713 <= _715)) * (4 + int(_677.z == _715))));
                }
                else
                {
                    _750 = false;
                }
                _800 = _703;
                _801 = _708 ? true : false;
                _802 = _750;
            }
            float3 _1776;
            float3 _1777;
            if (!_802)
            {
                float _817;
                if (_801)
                {
                    uint3 _812 = uint3(int3(_293, _294, int(Fwd_TiledLightsShadeInfo._m0[_662].shadowMaskIndex)));
                    _817 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_812.xy), uint(_812.z), 0u)).x;
                }
                else
                {
                    _817 = 1.0;
                }
                float3 _818 = _800 * _817;
                float _825 = fast::clamp(dot(_247, _686), 0.0, 1.0);
                float3 _1769;
                float3 _1770;
                if (_665 == 8)
                {
                    float _881 = float(Fwd_TiledLightsShadeInfo._m0[_662].resIndex & 65535u);
                    float3 _1767;
                    float3 _1768;
                    do
                    {
                        float3 _888 = float3(Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[0].z);
                        float3 _892 = float3(Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[1].z);
                        float3 _896 = float3(Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[2].z);
                        float3 _900 = float3(Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[3].z);
                        uint _902 = uint(Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[0].w);
                        bool _904 = Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[1].w != 0.0;
                        bool _906 = Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[2].w != 0.0;
                        float3 _916 = _888 - in.in_var_TEXCOORD3.xyz;
                        bool _918 = dot(_916, cross(_892 - _888, _900 - _888)) < 0.0;
                        bool _919 = !_904;
                        if (_918 && _919)
                        {
                            _1767 = float3(0.0);
                            _1768 = float3(0.0);
                            break;
                        }
                        float _925 = fast::clamp(dot(_247, _413), 0.0, 1.0);
                        float2 _930 = (float2(precise::max(_353, 0.0199999995529651641845703125), sqrt(1.0 - _925)) * 0.984375) + float2(0.0078125);
                        float4 _934 = LTCTex_1.sample(SampStateTrilinearClamp, _930, level(0.0));
                        float4 _938 = LTCTex_2.sample(SampStateTrilinearClamp, _930, level(0.0));
                        float3x3 _945 = float3x3(float3(_934.x, 0.0, _934.z), float3(0.0, 1.0, 0.0), float3(_934.y, 0.0, _934.w));
                        float3 _948 = fast::normalize(_413 - (_247 * _925));
                        float3 _949 = cross(_247, _948);
                        float3 _1757;
                        float3 _1758;
                        if (_902 == 1u)
                        {
                            float3x3 _1447 = float3x3(_948, _949, _247);
                            float3x3 _1448 = _1447 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1449 = _916 * _1448;
                            float3 _1450 = _892 - in.in_var_TEXCOORD3.xyz;
                            float3 _1451 = _1450 * _1448;
                            float3 _1452 = _896 - in.in_var_TEXCOORD3.xyz;
                            float3 _1454 = _900 - in.in_var_TEXCOORD3.xyz;
                            float3 _1455 = _1454 * _1448;
                            float3 _1498;
                            if (_906)
                            {
                                float3 _1458 = _1451 - _1449;
                                float3 _1459 = _1455 - _1449;
                                float3 _1460 = cross(_1458, _1459);
                                float _1461 = dot(_1460, _1460);
                                float _1462 = dot(_1460, _1449);
                                float3 _1466 = ((_1460 * _1462) / float3(_1461)) - _1449;
                                float _1467 = dot(_1458, _1459);
                                float _1469 = 1.0 / dot(_1458, _1458);
                                float3 _1472 = _1459 - ((_1458 * _1467) * _1469);
                                float _1475 = dot(_1472, _1466) / dot(_1472, _1472);
                                float3 _1490 = float3(float2(0.125) + (float2((dot(_1458, _1466) * _1469) - ((_1467 * _1469) * _1475), _1475) * 0.75), _881);
                                _1498 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1490.xy, uint(rint(_1490.z)), level(log(2048.0 * (abs(_1462) / powr(_1461, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1498 = float3(1.0);
                            }
                            float3 _1499 = fast::normalize(_1449);
                            float3 _1500 = fast::normalize(_1451);
                            float3 _1501 = fast::normalize(_1452 * _1448);
                            float3 _1502 = fast::normalize(_1455);
                            float _1503 = dot(_1499, _1500);
                            float _1504 = abs(_1503);
                            float _1512 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1504)) * _1504)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1504) * _1504));
                            float _1523 = dot(_1500, _1501);
                            float _1524 = abs(_1523);
                            float _1532 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1524)) * _1524)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1524) * _1524));
                            float _1544 = dot(_1501, _1502);
                            float _1545 = abs(_1544);
                            float _1553 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1545)) * _1545)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1545) * _1545));
                            float _1565 = dot(_1502, _1499);
                            float _1566 = abs(_1565);
                            float _1574 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1566)) * _1566)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1566) * _1566));
                            float3 _1585 = (((cross(_1499, _1500) * ((_1503 > 0.0) ? _1512 : ((0.5 * rsqrt(precise::max(1.0 - (_1503 * _1503), 1.0000000116860974230803549289703e-07))) - _1512))) + (cross(_1500, _1501) * ((_1523 > 0.0) ? _1532 : ((0.5 * rsqrt(precise::max(1.0 - (_1523 * _1523), 1.0000000116860974230803549289703e-07))) - _1532)))) + (cross(_1501, _1502) * ((_1544 > 0.0) ? _1553 : ((0.5 * rsqrt(precise::max(1.0 - (_1544 * _1544), 1.0000000116860974230803549289703e-07))) - _1553)))) + (cross(_1502, _1499) * ((_1565 > 0.0) ? _1574 : ((0.5 * rsqrt(precise::max(1.0 - (_1565 * _1565), 1.0000000116860974230803549289703e-07))) - _1574)));
                            float _1586 = length(_1585);
                            float _1587 = _1585.z;
                            float3x3 _1604 = _1447 * _945;
                            float3 _1605 = _916 * _1604;
                            float3 _1606 = _1450 * _1604;
                            float3 _1608 = _1454 * _1604;
                            float3 _1651;
                            if (_906)
                            {
                                float3 _1611 = _1606 - _1605;
                                float3 _1612 = _1608 - _1605;
                                float3 _1613 = cross(_1611, _1612);
                                float _1614 = dot(_1613, _1613);
                                float _1615 = dot(_1613, _1605);
                                float3 _1619 = ((_1613 * _1615) / float3(_1614)) - _1605;
                                float _1620 = dot(_1611, _1612);
                                float _1622 = 1.0 / dot(_1611, _1611);
                                float3 _1625 = _1612 - ((_1611 * _1620) * _1622);
                                float _1628 = dot(_1625, _1619) / dot(_1625, _1625);
                                float3 _1643 = float3(float2(0.125) + (float2((dot(_1611, _1619) * _1622) - ((_1620 * _1622) * _1628), _1628) * 0.75), _881);
                                _1651 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1643.xy, uint(rint(_1643.z)), level(log(2048.0 * (abs(_1615) / powr(_1614, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1651 = float3(1.0);
                            }
                            float3 _1652 = fast::normalize(_1605);
                            float3 _1653 = fast::normalize(_1606);
                            float3 _1654 = fast::normalize(_1452 * _1604);
                            float3 _1655 = fast::normalize(_1608);
                            float _1656 = dot(_1652, _1653);
                            float _1657 = abs(_1656);
                            float _1665 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1657)) * _1657)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1657) * _1657));
                            float _1676 = dot(_1653, _1654);
                            float _1677 = abs(_1676);
                            float _1685 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1677)) * _1677)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1677) * _1677));
                            float _1697 = dot(_1654, _1655);
                            float _1698 = abs(_1697);
                            float _1706 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1698)) * _1698)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1698) * _1698));
                            float _1718 = dot(_1655, _1652);
                            float _1719 = abs(_1718);
                            float _1727 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1719)) * _1719)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1719) * _1719));
                            float3 _1738 = (((cross(_1652, _1653) * ((_1656 > 0.0) ? _1665 : ((0.5 * rsqrt(precise::max(1.0 - (_1656 * _1656), 1.0000000116860974230803549289703e-07))) - _1665))) + (cross(_1653, _1654) * ((_1676 > 0.0) ? _1685 : ((0.5 * rsqrt(precise::max(1.0 - (_1676 * _1676), 1.0000000116860974230803549289703e-07))) - _1685)))) + (cross(_1654, _1655) * ((_1697 > 0.0) ? _1706 : ((0.5 * rsqrt(precise::max(1.0 - (_1697 * _1697), 1.0000000116860974230803549289703e-07))) - _1706)))) + (cross(_1655, _1652) * ((_1718 > 0.0) ? _1727 : ((0.5 * rsqrt(precise::max(1.0 - (_1718 * _1718), 1.0000000116860974230803549289703e-07))) - _1727)));
                            float _1739 = length(_1738);
                            float _1740 = _1738.z;
                            _1757 = float3(_1586 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_918 ? (-_1587) : _1587) / _1586) * 0.5) + 0.5, _1586) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1498;
                            _1758 = float3(_1739 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_918 ? (-_1740) : _1740) / _1739) * 0.5) + 0.5, _1739) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1651;
                        }
                        else
                        {
                            float3 _1445;
                            float3 _1446;
                            if (_902 == 2u)
                            {
                                float3 _968;
                                float3 _970;
                                float3 _972;
                                float3 _1207;
                                do
                                {
                                    float3x3 _961 = float3x3(_948, _949, _247);
                                    float3 _962 = _916 * _961;
                                    float3 _964 = (_892 - in.in_var_TEXCOORD3.xyz) * _961;
                                    float3 _966 = (_896 - in.in_var_TEXCOORD3.xyz) * _961;
                                    _968 = (_962 + _966) * 0.5;
                                    _970 = (_964 - _966) * 0.5;
                                    _972 = (_964 - _962) * 0.5;
                                    float3 _973 = _968 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _974 = _970 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _975 = _972 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _977 = dot(cross(_974, _975), _973);
                                    bool _978 = _977 < 9.9999999747524270787835121154785e-07;
                                    if (_919 && _978)
                                    {
                                        _1207 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_904 && _978) && (_977 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1207 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _988 = dot(_974, _974);
                                    float _989 = dot(_975, _975);
                                    float _990 = dot(_974, _975);
                                    float _992 = _988 * _989;
                                    float _1045;
                                    float _1046;
                                    float3 _1047;
                                    float3 _1048;
                                    if ((abs(_990) / sqrt(_992)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1005 = _988 + _989;
                                        float _1010 = 2.0 * sqrt(((-_990) * _990) + _992);
                                        float _1013 = 0.5 * sqrt(_1005 - _1010);
                                        float _1016 = 0.5 * sqrt(_1005 + _1010);
                                        float _1017 = _1013 + _1016;
                                        float _1018 = _1013 - _1016;
                                        float _1019 = _1017 * _1017;
                                        float _1020 = _1018 * _1018;
                                        float3 _1039;
                                        float3 _1040;
                                        if (_988 > _989)
                                        {
                                            float3 _1032 = _974 * _990;
                                            _1039 = _1032 + (_975 * (_1020 - _988));
                                            _1040 = _1032 + (_975 * (_1019 - _988));
                                        }
                                        else
                                        {
                                            float3 _1025 = _975 * _990;
                                            _1039 = _1025 + (_974 * (_1020 - _989));
                                            _1040 = _1025 + (_974 * (_1019 - _989));
                                        }
                                        _1045 = 1.0 / _1020;
                                        _1046 = 1.0 / _1019;
                                        _1047 = fast::normalize(_1039);
                                        _1048 = fast::normalize(_1040);
                                    }
                                    else
                                    {
                                        float _999 = 1.0 / _988;
                                        float _1000 = 1.0 / _989;
                                        _1045 = _1000;
                                        _1046 = _999;
                                        _1047 = _975 * sqrt(_1000);
                                        _1048 = _974 * sqrt(_999);
                                    }
                                    float3 _1049 = cross(_1048, _1047);
                                    float3 _1055;
                                    if (dot(_973, _1049) < 0.0)
                                    {
                                        _1055 = _1049 * (-1.0);
                                    }
                                    else
                                    {
                                        _1055 = _1049;
                                    }
                                    float _1056 = dot(_1055, _973);
                                    float _1058 = dot(_1048, _973) / _1056;
                                    float _1060 = dot(_1047, _973) / _1056;
                                    float _1061 = _1056 * _1056;
                                    float _1062 = _1046 * _1061;
                                    float _1063 = _1045 * _1061;
                                    float _1064 = _1062 * _1063;
                                    float _1066 = 1.0 + (_1058 * _1058);
                                    float _1067 = _1060 * _1060;
                                    float4 _1077 = float4(_1064, ((_1064 * (_1066 + _1067)) - _1062) - _1063, (1.0 - (_1062 * _1066)) - (_1063 * (1.0 + _1067)), 1.0);
                                    float2 _1079 = _1077.yz * float2(0.3333333432674407958984375);
                                    float _1081 = _1079.y;
                                    float _1082 = _1079.x;
                                    float _1083 = -_1081;
                                    float _1085 = (_1083 * _1081) + _1082;
                                    float _1086 = -_1082;
                                    float _1088 = (_1086 * _1081) + _1064;
                                    float _1091 = dot(float2(_1081, _1086), float4(_1077.x, _1079.x, _1079.y, _1077.w).xy);
                                    float _1101 = sqrt(dot(float2(4.0 * _1085, -_1088), float3(_1085, _1088, _1091).zy));
                                    float _1104 = precise::atan2(_1101, -((((-2.0) * _1081) * _1085) + _1088)) * 0.3333333432674407958984375;
                                    float _1107 = 2.0 * sqrt(-_1085);
                                    float _1109 = _1107 * cos(_1104);
                                    float _1112 = _1107 * cos(_1104 + 2.0943334102630615234375);
                                    float _1117 = (((_1109 + _1112) > (2.0 * _1081)) ? _1109 : _1112) - _1081;
                                    float _1118 = -_1064;
                                    float _1120 = 2.0 * _1082;
                                    float _1126 = precise::atan2(_1064 * _1101, -((_1118 * _1088) + (_1120 * _1091))) * 0.3333333432674407958984375;
                                    float _1129 = 2.0 * sqrt(-_1091);
                                    float _1131 = _1129 * cos(_1126);
                                    float _1134 = _1129 * cos(_1126 + 2.0943334102630615234375);
                                    float _1138 = (((_1131 + _1134) < _1120) ? _1131 : _1134) + _1082;
                                    float _1141 = ((-_1117) * _1138) - _1118;
                                    float _1149 = _1118 / _1138;
                                    float _1150 = ((_1082 * _1141) - (_1081 * (_1117 * _1118))) / ((_1083 * _1141) + (_1082 * _1138));
                                    float3 _1151 = float3(_1149, _1150, _1117);
                                    float3 _1166;
                                    if ((_1149 < _1150) && (_1149 < _1117))
                                    {
                                        _1166 = _1151.yxz;
                                    }
                                    else
                                    {
                                        float3 _1164;
                                        if ((_1117 < _1149) && (_1117 < _1150))
                                        {
                                            _1164 = _1151.xzy;
                                        }
                                        else
                                        {
                                            _1164 = _1151;
                                        }
                                        _1166 = _1164;
                                    }
                                    float _1181 = -_1166.y;
                                    float _1183 = sqrt(_1181 / _1166.z);
                                    float _1185 = sqrt(_1181 / _1166.x);
                                    float _1193 = (_1183 * _1185) * rsqrt((1.0 + (_1183 * _1183)) * (1.0 + (_1185 * _1185)));
                                    _1207 = float3(_1193 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1062 * _1058) / (_1062 - _1166.y), (_1063 * _1060) / (_1063 - _1166.y), 1.0) * transpose(float3x3(_1048, _1047, _1055))).z * 0.5) + 0.5, _1193) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1444;
                                do
                                {
                                    float3 _1210 = _968 * _945;
                                    float3 _1211 = _970 * _945;
                                    float3 _1212 = _972 * _945;
                                    float _1214 = dot(cross(_1211, _1212), _1210);
                                    bool _1215 = _1214 < 9.9999999747524270787835121154785e-07;
                                    if (_919 && _1215)
                                    {
                                        _1444 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_904 && _1215) && (_1214 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1444 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1225 = dot(_1211, _1211);
                                    float _1226 = dot(_1212, _1212);
                                    float _1227 = dot(_1211, _1212);
                                    float _1229 = _1225 * _1226;
                                    float _1282;
                                    float _1283;
                                    float3 _1284;
                                    float3 _1285;
                                    if ((abs(_1227) / sqrt(_1229)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1242 = _1225 + _1226;
                                        float _1247 = 2.0 * sqrt(((-_1227) * _1227) + _1229);
                                        float _1250 = 0.5 * sqrt(_1242 - _1247);
                                        float _1253 = 0.5 * sqrt(_1242 + _1247);
                                        float _1254 = _1250 + _1253;
                                        float _1255 = _1250 - _1253;
                                        float _1256 = _1254 * _1254;
                                        float _1257 = _1255 * _1255;
                                        float3 _1276;
                                        float3 _1277;
                                        if (_1225 > _1226)
                                        {
                                            float3 _1269 = _1211 * _1227;
                                            _1276 = _1269 + (_1212 * (_1257 - _1225));
                                            _1277 = _1269 + (_1212 * (_1256 - _1225));
                                        }
                                        else
                                        {
                                            float3 _1262 = _1212 * _1227;
                                            _1276 = _1262 + (_1211 * (_1257 - _1226));
                                            _1277 = _1262 + (_1211 * (_1256 - _1226));
                                        }
                                        _1282 = 1.0 / _1257;
                                        _1283 = 1.0 / _1256;
                                        _1284 = fast::normalize(_1276);
                                        _1285 = fast::normalize(_1277);
                                    }
                                    else
                                    {
                                        float _1236 = 1.0 / _1225;
                                        float _1237 = 1.0 / _1226;
                                        _1282 = _1237;
                                        _1283 = _1236;
                                        _1284 = _1212 * sqrt(_1237);
                                        _1285 = _1211 * sqrt(_1236);
                                    }
                                    float3 _1286 = cross(_1285, _1284);
                                    float3 _1292;
                                    if (dot(_1210, _1286) < 0.0)
                                    {
                                        _1292 = _1286 * (-1.0);
                                    }
                                    else
                                    {
                                        _1292 = _1286;
                                    }
                                    float _1293 = dot(_1292, _1210);
                                    float _1295 = dot(_1285, _1210) / _1293;
                                    float _1297 = dot(_1284, _1210) / _1293;
                                    float _1298 = _1293 * _1293;
                                    float _1299 = _1283 * _1298;
                                    float _1300 = _1282 * _1298;
                                    float _1301 = _1299 * _1300;
                                    float _1303 = 1.0 + (_1295 * _1295);
                                    float _1304 = _1297 * _1297;
                                    float4 _1314 = float4(_1301, ((_1301 * (_1303 + _1304)) - _1299) - _1300, (1.0 - (_1299 * _1303)) - (_1300 * (1.0 + _1304)), 1.0);
                                    float2 _1316 = _1314.yz * float2(0.3333333432674407958984375);
                                    float _1318 = _1316.y;
                                    float _1319 = _1316.x;
                                    float _1320 = -_1318;
                                    float _1322 = (_1320 * _1318) + _1319;
                                    float _1323 = -_1319;
                                    float _1325 = (_1323 * _1318) + _1301;
                                    float _1328 = dot(float2(_1318, _1323), float4(_1314.x, _1316.x, _1316.y, _1314.w).xy);
                                    float _1338 = sqrt(dot(float2(4.0 * _1322, -_1325), float3(_1322, _1325, _1328).zy));
                                    float _1341 = precise::atan2(_1338, -((((-2.0) * _1318) * _1322) + _1325)) * 0.3333333432674407958984375;
                                    float _1344 = 2.0 * sqrt(-_1322);
                                    float _1346 = _1344 * cos(_1341);
                                    float _1349 = _1344 * cos(_1341 + 2.0943334102630615234375);
                                    float _1354 = (((_1346 + _1349) > (2.0 * _1318)) ? _1346 : _1349) - _1318;
                                    float _1355 = -_1301;
                                    float _1357 = 2.0 * _1319;
                                    float _1363 = precise::atan2(_1301 * _1338, -((_1355 * _1325) + (_1357 * _1328))) * 0.3333333432674407958984375;
                                    float _1366 = 2.0 * sqrt(-_1328);
                                    float _1368 = _1366 * cos(_1363);
                                    float _1371 = _1366 * cos(_1363 + 2.0943334102630615234375);
                                    float _1375 = (((_1368 + _1371) < _1357) ? _1368 : _1371) + _1319;
                                    float _1378 = ((-_1354) * _1375) - _1355;
                                    float _1386 = _1355 / _1375;
                                    float _1387 = ((_1319 * _1378) - (_1318 * (_1354 * _1355))) / ((_1320 * _1378) + (_1319 * _1375));
                                    float3 _1388 = float3(_1386, _1387, _1354);
                                    float3 _1403;
                                    if ((_1386 < _1387) && (_1386 < _1354))
                                    {
                                        _1403 = _1388.yxz;
                                    }
                                    else
                                    {
                                        float3 _1401;
                                        if ((_1354 < _1386) && (_1354 < _1387))
                                        {
                                            _1401 = _1388.xzy;
                                        }
                                        else
                                        {
                                            _1401 = _1388;
                                        }
                                        _1403 = _1401;
                                    }
                                    float _1418 = -_1403.y;
                                    float _1420 = sqrt(_1418 / _1403.z);
                                    float _1422 = sqrt(_1418 / _1403.x);
                                    float _1430 = (_1420 * _1422) * rsqrt((1.0 + (_1420 * _1420)) * (1.0 + (_1422 * _1422)));
                                    _1444 = float3(_1430 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1299 * _1295) / (_1299 - _1403.y), (_1300 * _1297) / (_1300 - _1403.y), 1.0) * transpose(float3x3(_1285, _1284, _1292))).z * 0.5) + 0.5, _1430) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1445 = _1207;
                                _1446 = _1444;
                            }
                            else
                            {
                                _1445 = float3(0.0);
                                _1446 = float3(0.0);
                            }
                            _1757 = _1445;
                            _1758 = _1446;
                        }
                        _1767 = _1757;
                        _1768 = _1758 * (((_280 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_662].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _247), 0.0, 1.0)) * _938.x) + ((float3(1.0) - _280) * _938.y));
                        break;
                    } while(false);
                    _1769 = _1767;
                    _1770 = _1768;
                }
                else
                {
                    float3 _831 = fast::normalize(_309 + _686);
                    float3 _834 = float3(_825);
                    float3 _835 = float3(fast::clamp(dot(_309, _831), 0.0, 1.0));
                    float3 _839 = _328 + (((_835 * 2.0) * _835) * _314);
                    float _840 = _839.x;
                    float3 _841 = float3(1.0) - _834;
                    float _842 = _841.x;
                    float3 _853;
                    _853.x = (_834 * ((mix(1.0, _840, (((_842 * _842) * _842) * _842) * _842) * mix(1.0, _840, _346)) * _327)).x;
                    float _855 = fast::clamp(dot(_247, _831), 0.0, 1.0);
                    float _859 = (((_855 * _355) - _855) * _855) + 1.0;
                    _1769 = _853;
                    _1770 = (mix(_280, _384, float3(powr(1.0 - fast::clamp(dot(_686, _831), 0.0, 1.0), 5.0))) * ((_355 / (_859 * _859)) * (0.5 / ((_825 * _369) + (_321 * sqrt(((((-_825) * _355) + _825) * _825) + _355)))))) * _825;
                }
                _1776 = _641 + (_1770 * _818);
                _1777 = _643 + (_818 * _1769.x);
            }
            else
            {
                _1776 = _641;
                _1777 = _643;
            }
            _642 = _1776;
            _644 = _1777;
        }
        else
        {
            _642 = _641;
            _644 = _643;
        }
        _639 = _638;
        _646 = _645;
        int _1780;
        uint _1782;
        uint _1783;
        int _1779 = _647;
        for (;;)
        {
            if (_646 < 8u)
            {
                _1780 = int(spvFindLSB(_639 & uint((_1779 < 31) ? (~((1 << ((_1779 + 1) & 31)) - 1)) : 0)));
                if (_1780 >= 0)
                {
                    _648 = _1780;
                    break;
                }
                _1783 = _646 + 1u;
                _1782 = Fwd_TileLightMask._m0[_1783 + _411];
                _1779 = _1780;
                _639 = _1782;
                _646 = _1783;
                continue;
            }
            else
            {
                _648 = _1779;
                break;
            }
        }
        _638 = _639;
        _641 = _642;
        _643 = _644;
        _645 = _646;
        _647 = _648;
        continue;
    }
    float3 _658 = (_643 * ((_265 * mix(float3(1.0), _265 * dot(_265, float3(0.3300000131130218505859375, 0.589999973773956298828125, 0.10999999940395355224609375)), float3(PER_MATERIAL._0Melanin_1SSSIndex_2TranslucencyMultiplier_3.x))) * fast::clamp(1.0 - dot(_280, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _641;
    out.out_var_SV_Target0 = float4(_658.x, _658.y, _658.z, float4(0.0).w);
    return out;
}

