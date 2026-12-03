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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> detailTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(6)]], texture2d<float> LTCTex_1 [[texture(7)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(8)]], texture2d_array<float> Fwd_SpotTexArray [[texture(9)]], texture2d<float> Fwd_RandomRotations [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1804;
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
            _1804 = float4(_200.x, _200.y, _200.z, float4(0.0).w);
            break;
        }
        float4 _219 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _220 = float3(_219.y, _219.x, _158.z);
        float2 _221 = _219.yx;
        _220.z = sqrt(fast::clamp(1.0 + dot(_221, -_221), 0.0, 1.0));
        float4 _234 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _236 = PER_MATERIAL.MatSpecColor.w * _234.x;
        float4 _242 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _244 = PER_MATERIAL.MatDifColor.xyz * _242.xyz;
        float4 _261 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _266 = ((_261.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _269 = _220.xy + _266.xy;
        float _273 = _236 + (_236 * _266.w);
        float3 _279 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_269.x, _269.y, _220.z));
        float2 _284 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _289 = _284 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _292 = int(_289.x);
        int _293 = int(_289.y);
        int3 _295 = int4(_292, _293, 0, 0).xyz;
        float3 _306 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_295.xy), uint(_295.z), 0).x);
        float3 _308 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _310 = fast::clamp(dot(_279, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _312 = 1.0 - precise::min(_273, 1.0);
        float _313 = _312 * _312;
        float3 _315 = fast::normalize(_308 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _319 = abs(dot(_279, _308));
        float _320 = _319 + 9.9999997473787516355514526367188e-06;
        float3 _321 = float3(_310);
        float3 _323 = float3(fast::clamp(dot(_308, _315), 0.0, 1.0));
        float _326 = mix(1.0, 0.662251651287078857421875, _313);
        float3 _327 = float3(0.5 * _313);
        float3 _331 = _327 + (((_323 * 2.0) * _323) * _313);
        float _332 = _331.x;
        float3 _333 = float3(1.0) - _321;
        float _334 = _333.x;
        float3 _340 = float3(1.0) - precise::max(float3(_320), float3(0.100000001490116119384765625));
        float _341 = _340.x;
        float _345 = (((_341 * _341) * _341) * _341) * _341;
        float _351 = 1.0 - _273;
        float _352 = _351 * _351;
        float _353 = precise::max(_352, 0.001000000047497451305389404296875);
        float _354 = _353 * _353;
        float _356 = fast::clamp(dot(_279, _315), 0.0, 1.0);
        float _360 = (((_356 * _354) - _356) * _356) + 1.0;
        float _368 = sqrt((((((-9.9999997473787516355514526367188e-06) - _319) * _354) + _320) * _320) + _354);
        float3 _383 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _397 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _399 = _397.x;
        uint _410 = ((uint(_284.y * float(_397.y)) * _399) + uint(_284.x * float(_399))) * 8u;
        float3 _411 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _412 = -_411;
        float _414 = 6.0 - (_273 * 6.0);
        float _416 = fast::clamp(dot(_412, _279), 0.0, 1.0);
        float4 _420 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_416, _273), level(0.0));
        float3 _423 = mix(_420.xxx, _420.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _426 = Fwd_RandomRotations.read(uint2(uint2(_289)), 0u);
        float _427 = _426.w;
        float _429 = fast::clamp(1.0 - _427, 0.0, 1.0);
        float _432 = fast::clamp(1.0 - (_427 * 1.5), 0.0, 1.0);
        float _433 = _429 * _429;
        float _435 = precise::max(_432 * _432, 0.300000011920928955078125);
        float _440 = fast::clamp((powr(_416 + _435, _273) - 1.0) + _435, 0.0, 1.0);
        float3 _444;
        float3 _447;
        _444 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _383, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _315), 0.0, 1.0), 5.0))) * ((_354 / (_360 * _360)) * (0.5 / ((_310 * _368) + (_320 * sqrt(((((-_310) * _354) + _310) * _310) + _354)))))) * _310) * _306;
        _447 = _306 * (_321 * ((mix(1.0, _332, (((_334 * _334) * _334) * _334) * _334) * mix(1.0, _332, _345)) * _326)).x;
        float3 _445;
        float3 _448;
        float _450;
        int _452;
        uint _454;
        uint _456;
        int _459;
        float _449 = 0.0;
        int _451 = -1;
        uint _453 = Fwd_TileLightMask._m0[_410];
        uint _455 = 0u;
        for (;;)
        {
            _459 = _451;
            _454 = _453;
            _456 = _455;
            int _460;
            uint _462;
            uint _463;
            for (;;)
            {
                if (_456 < 8u)
                {
                    _460 = int(spvFindLSB(_454 & uint((_459 < 31) ? (~((1 << ((_459 + 1) & 31)) - 1)) : 0)));
                    if (_460 >= 0)
                    {
                        _452 = _460;
                        break;
                    }
                    _463 = _456 + 1u;
                    _462 = Fwd_TileLightMask._m0[_463 + _410];
                    _459 = _460;
                    _454 = _462;
                    _456 = _463;
                    continue;
                }
                else
                {
                    _452 = _459;
                    break;
                }
            }
            uint _484 = uint(_452) + (_456 * 32u);
            int _487 = int(Fwd_TiledLightsShadeInfo._m0[_484].lightType);
            if ((_452 < 0) || (_487 > 4))
            {
                break;
            }
            if (((_487 == 1) && (_449 < 1.0)) && true)
            {
                float3 _510 = Fwd_TiledLightsShadeInfo._m0[_484].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _514 = dot(Fwd_TiledLightsShadeInfo._m0[_484].projectorMatrix[0u].xyz, _510);
                float _518 = dot(Fwd_TiledLightsShadeInfo._m0[_484].projectorMatrix[1u].xyz, _510);
                float _522 = dot(Fwd_TiledLightsShadeInfo._m0[_484].projectorMatrix[2u].xyz, _510);
                float3 _523 = float3(_514, _518, _522);
                float3 _634;
                float3 _635;
                float _636;
                if (((abs(_514) < 1.0) && (abs(_518) < 1.0)) && (abs(_522) < 1.0))
                {
                    float3 _534 = _523 * _523;
                    float3 _535 = _534.yzx;
                    float3 _536 = _534.zxy;
                    float3 _549 = (_523 * sqrt((float3(1.0) - ((_535 + _536) * 0.5)) + ((_535 * _536) * 0.3333333432674407958984375))) * 1.0;
                    float _555 = fast::clamp(fast::clamp(1.0 + dot(_549, -_549), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_484].attenuationParams)[1], 0.0, 1.0);
                    float _571 = (1.0 - _449) * (((_555 * _555) * (3.0 - (2.0 * _555))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_484].attenuationParams)[0]);
                    float _573 = float(Fwd_TiledLightsShadeInfo._m0[_484].resIndex & 65535u);
                    float4 _577 = float4(_279, _573);
                    float3 _587 = Fwd_TiledLightsShadeInfo._m0[_484].color.xyz * _571;
                    float3 _598 = fast::normalize(reflect(_411, _279));
                    float3 _604 = select((_510 + Fwd_TiledLightsShadeInfo._m0[_484].shadowMatrix[0u].xyz) / _598, (_510 + Fwd_TiledLightsShadeInfo._m0[_484].shadowMatrix[1u].xyz) / _598, _598 > float3(0.0));
                    float4 _617 = float4((-_510) + (_598 * precise::min(precise::min(_604.x, _604.y), _604.z)), _573);
                    _634 = _444 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _617.xyz, uint(rint(_617.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_484].resIndex >> 24u) & 255u), _414))).xyz) * _423).xyz * _587) * _440) * Fwd_TiledLightsShadeInfo._m0[_484].color.w);
                    _635 = _447 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _577.xyz, uint(rint(_577.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_484].resIndex >> 16u) & 255u))).xyz).xyz * _587) * _433);
                    _636 = _449 + _571;
                }
                else
                {
                    _634 = _444;
                    _635 = _447;
                    _636 = _449;
                }
                _445 = _634;
                _448 = _635;
                _450 = _636;
            }
            else
            {
                _445 = _444;
                _448 = _447;
                _450 = _449;
            }
            _444 = _445;
            _447 = _448;
            _449 = _450;
            _451 = _452;
            _453 = _454;
            _455 = _456;
            continue;
        }
        float3 _640;
        float3 _642;
        _640 = _444;
        _642 = _447;
        uint _638;
        float3 _641;
        float3 _643;
        uint _645;
        int _647;
        uint _637 = _454;
        uint _644 = _456;
        int _646 = _452;
        for (;;)
        {
            if (_646 < 0)
            {
                break;
            }
            uint _664 = uint(_646) + (_644 * 32u);
            int _667 = int(Fwd_TiledLightsShadeInfo._m0[_664].lightType);
            float3 _678 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _679 = Fwd_TiledLightsShadeInfo._m0[_664].posRad.xyz - _678;
            float _682 = length(_679);
            if ((true && (_667 > 4)) && (_682 < Fwd_TiledLightsShadeInfo._m0[_664].posRad.w))
            {
                float3 _688 = fast::normalize(_679);
                float _697 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_664].posRad.w - _682) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_664].posRad.w), 0.0, 1.0);
                float _701 = 1.0 + (precise::max(_682 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_664].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_664].attenuationParams)[0]);
                float _704 = (_697 * _697) / (_701 * _701);
                float3 _705 = Fwd_TiledLightsShadeInfo._m0[_664].color.xyz * _704;
                float3 _802;
                bool _803;
                bool _804;
                if (_667 == 6)
                {
                    float3 _799;
                    bool _800;
                    bool _801;
                    if (_704 > 0.0)
                    {
                        float4 _763 = float4(_678, 1.0) * Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix;
                        float _764 = _763.w;
                        float2 _767 = _763.xy / float2(_764);
                        float _769 = _767.x;
                        float _770 = _767.y;
                        bool _776 = ((_764 < 0.0) || (precise::min(_769, _770) < 0.0)) || (precise::max(_769, _770) > 1.0);
                        float3 _793;
                        if (_776)
                        {
                            _793 = _705;
                        }
                        else
                        {
                            float3 _787 = float3(_769, _770, float(Fwd_TiledLightsShadeInfo._m0[_664].resIndex & 65535u));
                            _793 = _705 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _787.xy, uint(rint(_787.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_664].resIndex >> 16u) & 255u))).xxx;
                        }
                        _799 = _793;
                        _800 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_664].shadowParams)[0] > 0.0) ? true : false;
                        _801 = _776 ? true : false;
                    }
                    else
                    {
                        _799 = _705;
                        _800 = false;
                        _801 = false;
                    }
                    _802 = _799;
                    _803 = _800;
                    _804 = _801;
                }
                else
                {
                    bool _710 = _667 == 7;
                    bool _752;
                    if (_710)
                    {
                        float3 _713 = abs(_679);
                        float _714 = _713.x;
                        float _715 = _713.y;
                        float _717 = _713.z;
                        _752 = Fwd_TiledLightsShadeInfo._m0[_664].resIndex != uint((((int(_714 > _715) * int(_714 > _717)) * int(_679.x == _714)) + ((int(_714 <= _715) * int(_715 > _717)) * (2 + int(_679.y == _715)))) + ((int(_714 <= _717) * int(_715 <= _717)) * (4 + int(_679.z == _717))));
                    }
                    else
                    {
                        _752 = false;
                    }
                    _802 = _705;
                    _803 = _710 ? true : false;
                    _804 = _752;
                }
                float3 _1778;
                float3 _1779;
                if (!_804)
                {
                    float _819;
                    if (_803)
                    {
                        uint3 _814 = uint3(int3(_292, _293, int(Fwd_TiledLightsShadeInfo._m0[_664].shadowMaskIndex)));
                        _819 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_814.xy), uint(_814.z), 0u)).x;
                    }
                    else
                    {
                        _819 = 1.0;
                    }
                    float3 _820 = _802 * _819;
                    float _827 = fast::clamp(dot(_279, _688), 0.0, 1.0);
                    float3 _1771;
                    float3 _1772;
                    if (_667 == 8)
                    {
                        float _883 = float(Fwd_TiledLightsShadeInfo._m0[_664].resIndex & 65535u);
                        float3 _1769;
                        float3 _1770;
                        do
                        {
                            float3 _890 = float3(Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[0].z);
                            float3 _894 = float3(Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[1].z);
                            float3 _898 = float3(Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[2].z);
                            float3 _902 = float3(Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[3].z);
                            uint _904 = uint(Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[0].w);
                            bool _906 = Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[1].w != 0.0;
                            bool _908 = Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[2].w != 0.0;
                            float3 _918 = _890 - in.in_var_TEXCOORD3.xyz;
                            bool _920 = dot(_918, cross(_894 - _890, _902 - _890)) < 0.0;
                            bool _921 = !_906;
                            if (_920 && _921)
                            {
                                _1769 = float3(0.0);
                                _1770 = float3(0.0);
                                break;
                            }
                            float _927 = fast::clamp(dot(_279, _412), 0.0, 1.0);
                            float2 _932 = (float2(precise::max(_352, 0.0199999995529651641845703125), sqrt(1.0 - _927)) * 0.984375) + float2(0.0078125);
                            float4 _936 = LTCTex_1.sample(SampStateTrilinearClamp, _932, level(0.0));
                            float4 _940 = LTCTex_2.sample(SampStateTrilinearClamp, _932, level(0.0));
                            float3x3 _947 = float3x3(float3(_936.x, 0.0, _936.z), float3(0.0, 1.0, 0.0), float3(_936.y, 0.0, _936.w));
                            float3 _950 = fast::normalize(_412 - (_279 * _927));
                            float3 _951 = cross(_279, _950);
                            float3 _1759;
                            float3 _1760;
                            if (_904 == 1u)
                            {
                                float3x3 _1449 = float3x3(_950, _951, _279);
                                float3x3 _1450 = _1449 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1451 = _918 * _1450;
                                float3 _1452 = _894 - in.in_var_TEXCOORD3.xyz;
                                float3 _1453 = _1452 * _1450;
                                float3 _1454 = _898 - in.in_var_TEXCOORD3.xyz;
                                float3 _1456 = _902 - in.in_var_TEXCOORD3.xyz;
                                float3 _1457 = _1456 * _1450;
                                float3 _1500;
                                if (_908)
                                {
                                    float3 _1460 = _1453 - _1451;
                                    float3 _1461 = _1457 - _1451;
                                    float3 _1462 = cross(_1460, _1461);
                                    float _1463 = dot(_1462, _1462);
                                    float _1464 = dot(_1462, _1451);
                                    float3 _1468 = ((_1462 * _1464) / float3(_1463)) - _1451;
                                    float _1469 = dot(_1460, _1461);
                                    float _1471 = 1.0 / dot(_1460, _1460);
                                    float3 _1474 = _1461 - ((_1460 * _1469) * _1471);
                                    float _1477 = dot(_1474, _1468) / dot(_1474, _1474);
                                    float3 _1492 = float3(float2(0.125) + (float2((dot(_1460, _1468) * _1471) - ((_1469 * _1471) * _1477), _1477) * 0.75), _883);
                                    _1500 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1492.xy, uint(rint(_1492.z)), level(log(2048.0 * (abs(_1464) / powr(_1463, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1500 = float3(1.0);
                                }
                                float3 _1501 = fast::normalize(_1451);
                                float3 _1502 = fast::normalize(_1453);
                                float3 _1503 = fast::normalize(_1454 * _1450);
                                float3 _1504 = fast::normalize(_1457);
                                float _1505 = dot(_1501, _1502);
                                float _1506 = abs(_1505);
                                float _1514 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1506)) * _1506)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1506) * _1506));
                                float _1525 = dot(_1502, _1503);
                                float _1526 = abs(_1525);
                                float _1534 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1526)) * _1526)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1526) * _1526));
                                float _1546 = dot(_1503, _1504);
                                float _1547 = abs(_1546);
                                float _1555 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1547)) * _1547)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1547) * _1547));
                                float _1567 = dot(_1504, _1501);
                                float _1568 = abs(_1567);
                                float _1576 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1568)) * _1568)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1568) * _1568));
                                float3 _1587 = (((cross(_1501, _1502) * ((_1505 > 0.0) ? _1514 : ((0.5 * rsqrt(precise::max(1.0 - (_1505 * _1505), 1.0000000116860974230803549289703e-07))) - _1514))) + (cross(_1502, _1503) * ((_1525 > 0.0) ? _1534 : ((0.5 * rsqrt(precise::max(1.0 - (_1525 * _1525), 1.0000000116860974230803549289703e-07))) - _1534)))) + (cross(_1503, _1504) * ((_1546 > 0.0) ? _1555 : ((0.5 * rsqrt(precise::max(1.0 - (_1546 * _1546), 1.0000000116860974230803549289703e-07))) - _1555)))) + (cross(_1504, _1501) * ((_1567 > 0.0) ? _1576 : ((0.5 * rsqrt(precise::max(1.0 - (_1567 * _1567), 1.0000000116860974230803549289703e-07))) - _1576)));
                                float _1588 = length(_1587);
                                float _1589 = _1587.z;
                                float3x3 _1606 = _1449 * _947;
                                float3 _1607 = _918 * _1606;
                                float3 _1608 = _1452 * _1606;
                                float3 _1610 = _1456 * _1606;
                                float3 _1653;
                                if (_908)
                                {
                                    float3 _1613 = _1608 - _1607;
                                    float3 _1614 = _1610 - _1607;
                                    float3 _1615 = cross(_1613, _1614);
                                    float _1616 = dot(_1615, _1615);
                                    float _1617 = dot(_1615, _1607);
                                    float3 _1621 = ((_1615 * _1617) / float3(_1616)) - _1607;
                                    float _1622 = dot(_1613, _1614);
                                    float _1624 = 1.0 / dot(_1613, _1613);
                                    float3 _1627 = _1614 - ((_1613 * _1622) * _1624);
                                    float _1630 = dot(_1627, _1621) / dot(_1627, _1627);
                                    float3 _1645 = float3(float2(0.125) + (float2((dot(_1613, _1621) * _1624) - ((_1622 * _1624) * _1630), _1630) * 0.75), _883);
                                    _1653 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1645.xy, uint(rint(_1645.z)), level(log(2048.0 * (abs(_1617) / powr(_1616, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1653 = float3(1.0);
                                }
                                float3 _1654 = fast::normalize(_1607);
                                float3 _1655 = fast::normalize(_1608);
                                float3 _1656 = fast::normalize(_1454 * _1606);
                                float3 _1657 = fast::normalize(_1610);
                                float _1658 = dot(_1654, _1655);
                                float _1659 = abs(_1658);
                                float _1667 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1659)) * _1659)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1659) * _1659));
                                float _1678 = dot(_1655, _1656);
                                float _1679 = abs(_1678);
                                float _1687 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1679)) * _1679)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1679) * _1679));
                                float _1699 = dot(_1656, _1657);
                                float _1700 = abs(_1699);
                                float _1708 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1700)) * _1700)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1700) * _1700));
                                float _1720 = dot(_1657, _1654);
                                float _1721 = abs(_1720);
                                float _1729 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1721)) * _1721)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1721) * _1721));
                                float3 _1740 = (((cross(_1654, _1655) * ((_1658 > 0.0) ? _1667 : ((0.5 * rsqrt(precise::max(1.0 - (_1658 * _1658), 1.0000000116860974230803549289703e-07))) - _1667))) + (cross(_1655, _1656) * ((_1678 > 0.0) ? _1687 : ((0.5 * rsqrt(precise::max(1.0 - (_1678 * _1678), 1.0000000116860974230803549289703e-07))) - _1687)))) + (cross(_1656, _1657) * ((_1699 > 0.0) ? _1708 : ((0.5 * rsqrt(precise::max(1.0 - (_1699 * _1699), 1.0000000116860974230803549289703e-07))) - _1708)))) + (cross(_1657, _1654) * ((_1720 > 0.0) ? _1729 : ((0.5 * rsqrt(precise::max(1.0 - (_1720 * _1720), 1.0000000116860974230803549289703e-07))) - _1729)));
                                float _1741 = length(_1740);
                                float _1742 = _1740.z;
                                _1759 = float3(_1588 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_920 ? (-_1589) : _1589) / _1588) * 0.5) + 0.5, _1588) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1500;
                                _1760 = float3(_1741 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_920 ? (-_1742) : _1742) / _1741) * 0.5) + 0.5, _1741) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1653;
                            }
                            else
                            {
                                float3 _1447;
                                float3 _1448;
                                if (_904 == 2u)
                                {
                                    float3 _970;
                                    float3 _972;
                                    float3 _974;
                                    float3 _1209;
                                    do
                                    {
                                        float3x3 _963 = float3x3(_950, _951, _279);
                                        float3 _964 = _918 * _963;
                                        float3 _966 = (_894 - in.in_var_TEXCOORD3.xyz) * _963;
                                        float3 _968 = (_898 - in.in_var_TEXCOORD3.xyz) * _963;
                                        _970 = (_964 + _968) * 0.5;
                                        _972 = (_966 - _968) * 0.5;
                                        _974 = (_966 - _964) * 0.5;
                                        float3 _975 = _970 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _976 = _972 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _977 = _974 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _979 = dot(cross(_976, _977), _975);
                                        bool _980 = _979 < 9.9999999747524270787835121154785e-07;
                                        if (_921 && _980)
                                        {
                                            _1209 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_906 && _980) && (_979 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1209 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _990 = dot(_976, _976);
                                        float _991 = dot(_977, _977);
                                        float _992 = dot(_976, _977);
                                        float _994 = _990 * _991;
                                        float _1047;
                                        float _1048;
                                        float3 _1049;
                                        float3 _1050;
                                        if ((abs(_992) / sqrt(_994)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1007 = _990 + _991;
                                            float _1012 = 2.0 * sqrt(((-_992) * _992) + _994);
                                            float _1015 = 0.5 * sqrt(_1007 - _1012);
                                            float _1018 = 0.5 * sqrt(_1007 + _1012);
                                            float _1019 = _1015 + _1018;
                                            float _1020 = _1015 - _1018;
                                            float _1021 = _1019 * _1019;
                                            float _1022 = _1020 * _1020;
                                            float3 _1041;
                                            float3 _1042;
                                            if (_990 > _991)
                                            {
                                                float3 _1034 = _976 * _992;
                                                _1041 = _1034 + (_977 * (_1022 - _990));
                                                _1042 = _1034 + (_977 * (_1021 - _990));
                                            }
                                            else
                                            {
                                                float3 _1027 = _977 * _992;
                                                _1041 = _1027 + (_976 * (_1022 - _991));
                                                _1042 = _1027 + (_976 * (_1021 - _991));
                                            }
                                            _1047 = 1.0 / _1022;
                                            _1048 = 1.0 / _1021;
                                            _1049 = fast::normalize(_1041);
                                            _1050 = fast::normalize(_1042);
                                        }
                                        else
                                        {
                                            float _1001 = 1.0 / _990;
                                            float _1002 = 1.0 / _991;
                                            _1047 = _1002;
                                            _1048 = _1001;
                                            _1049 = _977 * sqrt(_1002);
                                            _1050 = _976 * sqrt(_1001);
                                        }
                                        float3 _1051 = cross(_1050, _1049);
                                        float3 _1057;
                                        if (dot(_975, _1051) < 0.0)
                                        {
                                            _1057 = _1051 * (-1.0);
                                        }
                                        else
                                        {
                                            _1057 = _1051;
                                        }
                                        float _1058 = dot(_1057, _975);
                                        float _1060 = dot(_1050, _975) / _1058;
                                        float _1062 = dot(_1049, _975) / _1058;
                                        float _1063 = _1058 * _1058;
                                        float _1064 = _1048 * _1063;
                                        float _1065 = _1047 * _1063;
                                        float _1066 = _1064 * _1065;
                                        float _1068 = 1.0 + (_1060 * _1060);
                                        float _1069 = _1062 * _1062;
                                        float4 _1079 = float4(_1066, ((_1066 * (_1068 + _1069)) - _1064) - _1065, (1.0 - (_1064 * _1068)) - (_1065 * (1.0 + _1069)), 1.0);
                                        float2 _1081 = _1079.yz * float2(0.3333333432674407958984375);
                                        float _1083 = _1081.y;
                                        float _1084 = _1081.x;
                                        float _1085 = -_1083;
                                        float _1087 = (_1085 * _1083) + _1084;
                                        float _1088 = -_1084;
                                        float _1090 = (_1088 * _1083) + _1066;
                                        float _1093 = dot(float2(_1083, _1088), float4(_1079.x, _1081.x, _1081.y, _1079.w).xy);
                                        float _1103 = sqrt(dot(float2(4.0 * _1087, -_1090), float3(_1087, _1090, _1093).zy));
                                        float _1106 = precise::atan2(_1103, -((((-2.0) * _1083) * _1087) + _1090)) * 0.3333333432674407958984375;
                                        float _1109 = 2.0 * sqrt(-_1087);
                                        float _1111 = _1109 * cos(_1106);
                                        float _1114 = _1109 * cos(_1106 + 2.0943334102630615234375);
                                        float _1119 = (((_1111 + _1114) > (2.0 * _1083)) ? _1111 : _1114) - _1083;
                                        float _1120 = -_1066;
                                        float _1122 = 2.0 * _1084;
                                        float _1128 = precise::atan2(_1066 * _1103, -((_1120 * _1090) + (_1122 * _1093))) * 0.3333333432674407958984375;
                                        float _1131 = 2.0 * sqrt(-_1093);
                                        float _1133 = _1131 * cos(_1128);
                                        float _1136 = _1131 * cos(_1128 + 2.0943334102630615234375);
                                        float _1140 = (((_1133 + _1136) < _1122) ? _1133 : _1136) + _1084;
                                        float _1143 = ((-_1119) * _1140) - _1120;
                                        float _1151 = _1120 / _1140;
                                        float _1152 = ((_1084 * _1143) - (_1083 * (_1119 * _1120))) / ((_1085 * _1143) + (_1084 * _1140));
                                        float3 _1153 = float3(_1151, _1152, _1119);
                                        float3 _1168;
                                        if ((_1151 < _1152) && (_1151 < _1119))
                                        {
                                            _1168 = _1153.yxz;
                                        }
                                        else
                                        {
                                            float3 _1166;
                                            if ((_1119 < _1151) && (_1119 < _1152))
                                            {
                                                _1166 = _1153.xzy;
                                            }
                                            else
                                            {
                                                _1166 = _1153;
                                            }
                                            _1168 = _1166;
                                        }
                                        float _1183 = -_1168.y;
                                        float _1185 = sqrt(_1183 / _1168.z);
                                        float _1187 = sqrt(_1183 / _1168.x);
                                        float _1195 = (_1185 * _1187) * rsqrt((1.0 + (_1185 * _1185)) * (1.0 + (_1187 * _1187)));
                                        _1209 = float3(_1195 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1064 * _1060) / (_1064 - _1168.y), (_1065 * _1062) / (_1065 - _1168.y), 1.0) * transpose(float3x3(_1050, _1049, _1057))).z * 0.5) + 0.5, _1195) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1446;
                                    do
                                    {
                                        float3 _1212 = _970 * _947;
                                        float3 _1213 = _972 * _947;
                                        float3 _1214 = _974 * _947;
                                        float _1216 = dot(cross(_1213, _1214), _1212);
                                        bool _1217 = _1216 < 9.9999999747524270787835121154785e-07;
                                        if (_921 && _1217)
                                        {
                                            _1446 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_906 && _1217) && (_1216 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1446 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1227 = dot(_1213, _1213);
                                        float _1228 = dot(_1214, _1214);
                                        float _1229 = dot(_1213, _1214);
                                        float _1231 = _1227 * _1228;
                                        float _1284;
                                        float _1285;
                                        float3 _1286;
                                        float3 _1287;
                                        if ((abs(_1229) / sqrt(_1231)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1244 = _1227 + _1228;
                                            float _1249 = 2.0 * sqrt(((-_1229) * _1229) + _1231);
                                            float _1252 = 0.5 * sqrt(_1244 - _1249);
                                            float _1255 = 0.5 * sqrt(_1244 + _1249);
                                            float _1256 = _1252 + _1255;
                                            float _1257 = _1252 - _1255;
                                            float _1258 = _1256 * _1256;
                                            float _1259 = _1257 * _1257;
                                            float3 _1278;
                                            float3 _1279;
                                            if (_1227 > _1228)
                                            {
                                                float3 _1271 = _1213 * _1229;
                                                _1278 = _1271 + (_1214 * (_1259 - _1227));
                                                _1279 = _1271 + (_1214 * (_1258 - _1227));
                                            }
                                            else
                                            {
                                                float3 _1264 = _1214 * _1229;
                                                _1278 = _1264 + (_1213 * (_1259 - _1228));
                                                _1279 = _1264 + (_1213 * (_1258 - _1228));
                                            }
                                            _1284 = 1.0 / _1259;
                                            _1285 = 1.0 / _1258;
                                            _1286 = fast::normalize(_1278);
                                            _1287 = fast::normalize(_1279);
                                        }
                                        else
                                        {
                                            float _1238 = 1.0 / _1227;
                                            float _1239 = 1.0 / _1228;
                                            _1284 = _1239;
                                            _1285 = _1238;
                                            _1286 = _1214 * sqrt(_1239);
                                            _1287 = _1213 * sqrt(_1238);
                                        }
                                        float3 _1288 = cross(_1287, _1286);
                                        float3 _1294;
                                        if (dot(_1212, _1288) < 0.0)
                                        {
                                            _1294 = _1288 * (-1.0);
                                        }
                                        else
                                        {
                                            _1294 = _1288;
                                        }
                                        float _1295 = dot(_1294, _1212);
                                        float _1297 = dot(_1287, _1212) / _1295;
                                        float _1299 = dot(_1286, _1212) / _1295;
                                        float _1300 = _1295 * _1295;
                                        float _1301 = _1285 * _1300;
                                        float _1302 = _1284 * _1300;
                                        float _1303 = _1301 * _1302;
                                        float _1305 = 1.0 + (_1297 * _1297);
                                        float _1306 = _1299 * _1299;
                                        float4 _1316 = float4(_1303, ((_1303 * (_1305 + _1306)) - _1301) - _1302, (1.0 - (_1301 * _1305)) - (_1302 * (1.0 + _1306)), 1.0);
                                        float2 _1318 = _1316.yz * float2(0.3333333432674407958984375);
                                        float _1320 = _1318.y;
                                        float _1321 = _1318.x;
                                        float _1322 = -_1320;
                                        float _1324 = (_1322 * _1320) + _1321;
                                        float _1325 = -_1321;
                                        float _1327 = (_1325 * _1320) + _1303;
                                        float _1330 = dot(float2(_1320, _1325), float4(_1316.x, _1318.x, _1318.y, _1316.w).xy);
                                        float _1340 = sqrt(dot(float2(4.0 * _1324, -_1327), float3(_1324, _1327, _1330).zy));
                                        float _1343 = precise::atan2(_1340, -((((-2.0) * _1320) * _1324) + _1327)) * 0.3333333432674407958984375;
                                        float _1346 = 2.0 * sqrt(-_1324);
                                        float _1348 = _1346 * cos(_1343);
                                        float _1351 = _1346 * cos(_1343 + 2.0943334102630615234375);
                                        float _1356 = (((_1348 + _1351) > (2.0 * _1320)) ? _1348 : _1351) - _1320;
                                        float _1357 = -_1303;
                                        float _1359 = 2.0 * _1321;
                                        float _1365 = precise::atan2(_1303 * _1340, -((_1357 * _1327) + (_1359 * _1330))) * 0.3333333432674407958984375;
                                        float _1368 = 2.0 * sqrt(-_1330);
                                        float _1370 = _1368 * cos(_1365);
                                        float _1373 = _1368 * cos(_1365 + 2.0943334102630615234375);
                                        float _1377 = (((_1370 + _1373) < _1359) ? _1370 : _1373) + _1321;
                                        float _1380 = ((-_1356) * _1377) - _1357;
                                        float _1388 = _1357 / _1377;
                                        float _1389 = ((_1321 * _1380) - (_1320 * (_1356 * _1357))) / ((_1322 * _1380) + (_1321 * _1377));
                                        float3 _1390 = float3(_1388, _1389, _1356);
                                        float3 _1405;
                                        if ((_1388 < _1389) && (_1388 < _1356))
                                        {
                                            _1405 = _1390.yxz;
                                        }
                                        else
                                        {
                                            float3 _1403;
                                            if ((_1356 < _1388) && (_1356 < _1389))
                                            {
                                                _1403 = _1390.xzy;
                                            }
                                            else
                                            {
                                                _1403 = _1390;
                                            }
                                            _1405 = _1403;
                                        }
                                        float _1420 = -_1405.y;
                                        float _1422 = sqrt(_1420 / _1405.z);
                                        float _1424 = sqrt(_1420 / _1405.x);
                                        float _1432 = (_1422 * _1424) * rsqrt((1.0 + (_1422 * _1422)) * (1.0 + (_1424 * _1424)));
                                        _1446 = float3(_1432 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1301 * _1297) / (_1301 - _1405.y), (_1302 * _1299) / (_1302 - _1405.y), 1.0) * transpose(float3x3(_1287, _1286, _1294))).z * 0.5) + 0.5, _1432) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1447 = _1209;
                                    _1448 = _1446;
                                }
                                else
                                {
                                    _1447 = float3(0.0);
                                    _1448 = float3(0.0);
                                }
                                _1759 = _1447;
                                _1760 = _1448;
                            }
                            _1769 = _1759;
                            _1770 = _1760 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _279), 0.0, 1.0)) * _940.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _940.y));
                            break;
                        } while(false);
                        _1771 = _1769;
                        _1772 = _1770;
                    }
                    else
                    {
                        float3 _833 = fast::normalize(_308 + _688);
                        float3 _836 = float3(_827);
                        float3 _837 = float3(fast::clamp(dot(_308, _833), 0.0, 1.0));
                        float3 _841 = _327 + (((_837 * 2.0) * _837) * _313);
                        float _842 = _841.x;
                        float3 _843 = float3(1.0) - _836;
                        float _844 = _843.x;
                        float3 _855;
                        _855.x = (_836 * ((mix(1.0, _842, (((_844 * _844) * _844) * _844) * _844) * mix(1.0, _842, _345)) * _326)).x;
                        float _857 = fast::clamp(dot(_279, _833), 0.0, 1.0);
                        float _861 = (((_857 * _354) - _857) * _857) + 1.0;
                        _1771 = _855;
                        _1772 = (mix(PER_MATERIAL.MatSpecColor.xyz, _383, float3(powr(1.0 - fast::clamp(dot(_688, _833), 0.0, 1.0), 5.0))) * ((_354 / (_861 * _861)) * (0.5 / ((_827 * _368) + (_320 * sqrt(((((-_827) * _354) + _827) * _827) + _354)))))) * _827;
                    }
                    _1778 = _640 + (_1772 * _820);
                    _1779 = _642 + (_820 * _1771.x);
                }
                else
                {
                    _1778 = _640;
                    _1779 = _642;
                }
                _641 = _1778;
                _643 = _1779;
            }
            else
            {
                _641 = _640;
                _643 = _642;
            }
            _638 = _637;
            _645 = _644;
            int _1782;
            uint _1784;
            uint _1785;
            int _1781 = _646;
            for (;;)
            {
                if (_645 < 8u)
                {
                    _1782 = int(spvFindLSB(_638 & uint((_1781 < 31) ? (~((1 << ((_1781 + 1) & 31)) - 1)) : 0)));
                    if (_1782 >= 0)
                    {
                        _647 = _1782;
                        break;
                    }
                    _1785 = _645 + 1u;
                    _1784 = Fwd_TileLightMask._m0[_1785 + _410];
                    _1781 = _1782;
                    _638 = _1784;
                    _645 = _1785;
                    continue;
                }
                else
                {
                    _647 = _1781;
                    break;
                }
            }
            _637 = _638;
            _640 = _641;
            _642 = _643;
            _644 = _645;
            _646 = _647;
            continue;
        }
        float3 _658 = ((_642 * ((_244 + (_244 * _266.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _640) + _200;
        float4 _659 = float4(_658.x, _658.y, _658.z, float4(0.0).w);
        _659.w = 1.0;
        _1804 = float4(_659.x, _659.y, _659.z, _659.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1804;
    return out;
}

