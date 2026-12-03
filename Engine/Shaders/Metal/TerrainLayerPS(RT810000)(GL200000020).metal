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
    float _0DetailTextureStrength_1_2_3;
    char _m4_pad[16];
    float4 _0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade;
    float3 _0_1_2NormalMapBumpiness_3;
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

constant float3 _162 = {};
constant float3 _163 = {};

struct TerrainLayerPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TerrainLayerPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
    float4 in_var_TEXCOORD6_centroid [[user(locn6)]];
};

fragment TerrainLayerPS_out TerrainLayerPS(TerrainLayerPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> LTCTex_2 [[texture(0)]], texture2d_array<float> Fwd_SunShadowMask [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texture2d<float> LTCTex_1 [[texture(5)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(6)]], texture2d_array<float> Fwd_SpotTexArray [[texture(7)]], texture2d<float> terrainBaseTex [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialBilinearClamp [[sampler(3)]], sampler ssMaterialAnisoHigh [[sampler(4)]])
{
    TerrainLayerPS_out out = {};
    float4 _180 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy);
    float4 _185 = terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float4 _200 = diffuseTex.sample(ssMaterialAnisoHigh, float4(in.in_var_TEXCOORD3.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z));
    float3 _205 = sqrt((_185 * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _217 = fast::clamp(_205 + ((_180.xyz - float3(_200.xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1_2_3), float3(PER_MATERIAL._0DetailTextureStrength_1_2_3), _205)), float3(0.0), float3(1.0));
    float4 _226 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy);
    float3 _227 = float3(_226.y, _226.x, _162.z);
    float2 _228 = _226.yx;
    _227.z = sqrt(fast::clamp(1.0 + dot(_228, -_228), 0.0, 1.0));
    float4 _241 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy);
    float _243 = PER_MATERIAL.MatSpecColor.w * _241.x;
    float3 _252 = fast::normalize(float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz) * mix(float3(0.0, 0.0, 1.0), _227, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z)));
    float2 _257 = in.in_var_TEXCOORD6_centroid.xy / float2(in.in_var_TEXCOORD6_centroid.w);
    float2 _262 = _257 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _265 = int(_262.x);
    int _266 = int(_262.y);
    int3 _268 = int4(_265, _266, 0, 0).xyz;
    float3 _279 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_268.xy), uint(_268.z), 0).x);
    float3 _281 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _283 = fast::clamp(dot(_252, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _285 = 1.0 - precise::min(_243, 1.0);
    float _286 = _285 * _285;
    float3 _288 = fast::normalize(_281 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _292 = abs(dot(_252, _281));
    float _293 = _292 + 9.9999997473787516355514526367188e-06;
    float3 _294 = float3(_283);
    float3 _296 = float3(fast::clamp(dot(_281, _288), 0.0, 1.0));
    float _299 = mix(1.0, 0.662251651287078857421875, _286);
    float3 _300 = float3(0.5 * _286);
    float3 _304 = _300 + (((_296 * 2.0) * _296) * _286);
    float _305 = _304.x;
    float3 _306 = float3(1.0) - _294;
    float _307 = _306.x;
    float3 _313 = float3(1.0) - precise::max(float3(_293), float3(0.100000001490116119384765625));
    float _314 = _313.x;
    float _318 = (((_314 * _314) * _314) * _314) * _314;
    float _324 = 1.0 - _243;
    float _325 = _324 * _324;
    float _326 = precise::max(_325, 0.001000000047497451305389404296875);
    float _327 = _326 * _326;
    float _329 = fast::clamp(dot(_252, _288), 0.0, 1.0);
    float _333 = (((_329 * _327) - _329) * _329) + 1.0;
    float _341 = sqrt((((((-9.9999997473787516355514526367188e-06) - _292) * _327) + _293) * _293) + _327);
    float3 _356 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    uint2 _370 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _372 = _370.x;
    uint _383 = ((uint(_257.y * float(_370.y)) * _372) + uint(_257.x * float(_372))) * 8u;
    float3 _384 = fast::normalize(in.in_var_TEXCOORD2.xyz);
    float3 _385 = -_384;
    float _387 = 6.0 - (_243 * 6.0);
    float _389 = fast::clamp(dot(_385, _252), 0.0, 1.0);
    float4 _393 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_389, _243), level(0.0));
    float3 _396 = mix(_393.xxx, _393.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _399 = Fwd_RandomRotations.read(uint2(uint2(_262)), 0u);
    float _400 = _399.w;
    float _402 = fast::clamp(1.0 - _400, 0.0, 1.0);
    float _405 = fast::clamp(1.0 - (_400 * 1.5), 0.0, 1.0);
    float _406 = _402 * _402;
    float _408 = precise::max(_405 * _405, 0.300000011920928955078125);
    float _413 = fast::clamp((powr(_389 + _408, _243) - 1.0) + _408, 0.0, 1.0);
    float3 _417;
    float3 _420;
    _417 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _356, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _288), 0.0, 1.0), 5.0))) * ((_327 / (_333 * _333)) * (0.5 / ((_283 * _341) + (_293 * sqrt(((((-_283) * _327) + _283) * _283) + _327)))))) * _283) * _279;
    _420 = _279 * (_294 * ((mix(1.0, _305, (((_307 * _307) * _307) * _307) * _307) * mix(1.0, _305, _318)) * _299)).x;
    float3 _418;
    float3 _421;
    float _423;
    int _425;
    uint _427;
    uint _429;
    int _432;
    float _422 = 0.0;
    int _424 = -1;
    uint _426 = Fwd_TileLightMask._m0[_383];
    uint _428 = 0u;
    for (;;)
    {
        _432 = _424;
        _427 = _426;
        _429 = _428;
        int _433;
        uint _435;
        uint _436;
        for (;;)
        {
            if (_429 < 8u)
            {
                _433 = int(spvFindLSB(_427 & uint((_432 < 31) ? (~((1 << ((_432 + 1) & 31)) - 1)) : 0)));
                if (_433 >= 0)
                {
                    _425 = _433;
                    break;
                }
                _436 = _429 + 1u;
                _435 = Fwd_TileLightMask._m0[_436 + _383];
                _432 = _433;
                _427 = _435;
                _429 = _436;
                continue;
            }
            else
            {
                _425 = _432;
                break;
            }
        }
        uint _457 = uint(_425) + (_429 * 32u);
        int _460 = int(Fwd_TiledLightsShadeInfo._m0[_457].lightType);
        if ((_425 < 0) || (_460 > 4))
        {
            break;
        }
        if (((_460 == 1) && (_422 < 1.0)) && true)
        {
            float3 _483 = Fwd_TiledLightsShadeInfo._m0[_457].posRad.xyz - (in.in_var_TEXCOORD2.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _487 = dot(Fwd_TiledLightsShadeInfo._m0[_457].projectorMatrix[0u].xyz, _483);
            float _491 = dot(Fwd_TiledLightsShadeInfo._m0[_457].projectorMatrix[1u].xyz, _483);
            float _495 = dot(Fwd_TiledLightsShadeInfo._m0[_457].projectorMatrix[2u].xyz, _483);
            float3 _496 = float3(_487, _491, _495);
            float3 _607;
            float3 _608;
            float _609;
            if (((abs(_487) < 1.0) && (abs(_491) < 1.0)) && (abs(_495) < 1.0))
            {
                float3 _507 = _496 * _496;
                float3 _508 = _507.yzx;
                float3 _509 = _507.zxy;
                float3 _522 = (_496 * sqrt((float3(1.0) - ((_508 + _509) * 0.5)) + ((_508 * _509) * 0.3333333432674407958984375))) * 1.0;
                float _528 = fast::clamp(fast::clamp(1.0 + dot(_522, -_522), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_457].attenuationParams)[1], 0.0, 1.0);
                float _544 = (1.0 - _422) * (((_528 * _528) * (3.0 - (2.0 * _528))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_457].attenuationParams)[0]);
                float _546 = float(Fwd_TiledLightsShadeInfo._m0[_457].resIndex & 65535u);
                float4 _550 = float4(_252, _546);
                float3 _560 = Fwd_TiledLightsShadeInfo._m0[_457].color.xyz * _544;
                float3 _571 = fast::normalize(reflect(_384, _252));
                float3 _577 = select((_483 + Fwd_TiledLightsShadeInfo._m0[_457].shadowMatrix[0u].xyz) / _571, (_483 + Fwd_TiledLightsShadeInfo._m0[_457].shadowMatrix[1u].xyz) / _571, _571 > float3(0.0));
                float4 _590 = float4((-_483) + (_571 * precise::min(precise::min(_577.x, _577.y), _577.z)), _546);
                float4 _594 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _590.xyz, uint(rint(_590.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_457].resIndex >> 24u) & 255u), _387)));
                _607 = _417 + ((((float3(_594.xyz) * _396).xyz * _560) * _413) * Fwd_TiledLightsShadeInfo._m0[_457].color.w);
                _608 = _420 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _550.xyz, uint(rint(_550.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_457].resIndex >> 16u) & 255u))).xyz).xyz * _560) * _406);
                _609 = _422 + _544;
            }
            else
            {
                _607 = _417;
                _608 = _420;
                _609 = _422;
            }
            _418 = _607;
            _421 = _608;
            _423 = _609;
        }
        else
        {
            _418 = _417;
            _421 = _420;
            _423 = _422;
        }
        _417 = _418;
        _420 = _421;
        _422 = _423;
        _424 = _425;
        _426 = _427;
        _428 = _429;
        continue;
    }
    float3 _613;
    float3 _615;
    _613 = _417;
    _615 = _420;
    uint _611;
    float3 _614;
    float3 _616;
    uint _618;
    int _620;
    uint _610 = _427;
    uint _617 = _429;
    int _619 = _425;
    for (;;)
    {
        if (_619 < 0)
        {
            break;
        }
        uint _641 = uint(_619) + (_617 * 32u);
        int _644 = int(Fwd_TiledLightsShadeInfo._m0[_641].lightType);
        float3 _655 = in.in_var_TEXCOORD2.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _656 = Fwd_TiledLightsShadeInfo._m0[_641].posRad.xyz - _655;
        float _659 = length(_656);
        if ((true && (_644 > 4)) && (_659 < Fwd_TiledLightsShadeInfo._m0[_641].posRad.w))
        {
            float3 _665 = fast::normalize(_656);
            float _674 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_641].posRad.w - _659) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_641].posRad.w), 0.0, 1.0);
            float _678 = 1.0 + (precise::max(_659 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_641].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_641].attenuationParams)[0]);
            float _681 = (_674 * _674) / (_678 * _678);
            float3 _682 = Fwd_TiledLightsShadeInfo._m0[_641].color.xyz * _681;
            float3 _779;
            bool _780;
            bool _781;
            if (_644 == 6)
            {
                float3 _776;
                bool _777;
                bool _778;
                if (_681 > 0.0)
                {
                    float4 _740 = float4(_655, 1.0) * Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix;
                    float _741 = _740.w;
                    float2 _744 = _740.xy / float2(_741);
                    float _746 = _744.x;
                    float _747 = _744.y;
                    bool _753 = ((_741 < 0.0) || (precise::min(_746, _747) < 0.0)) || (precise::max(_746, _747) > 1.0);
                    float3 _770;
                    if (_753)
                    {
                        _770 = _682;
                    }
                    else
                    {
                        float3 _764 = float3(_746, _747, float(Fwd_TiledLightsShadeInfo._m0[_641].resIndex & 65535u));
                        _770 = _682 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _764.xy, uint(rint(_764.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_641].resIndex >> 16u) & 255u))).xxx;
                    }
                    _776 = _770;
                    _777 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_641].shadowParams)[0] > 0.0) ? true : false;
                    _778 = _753 ? true : false;
                }
                else
                {
                    _776 = _682;
                    _777 = false;
                    _778 = false;
                }
                _779 = _776;
                _780 = _777;
                _781 = _778;
            }
            else
            {
                bool _687 = _644 == 7;
                bool _729;
                if (_687)
                {
                    float3 _690 = abs(_656);
                    float _691 = _690.x;
                    float _692 = _690.y;
                    float _694 = _690.z;
                    _729 = Fwd_TiledLightsShadeInfo._m0[_641].resIndex != uint((((int(_691 > _692) * int(_691 > _694)) * int(_656.x == _691)) + ((int(_691 <= _692) * int(_692 > _694)) * (2 + int(_656.y == _692)))) + ((int(_691 <= _694) * int(_692 <= _694)) * (4 + int(_656.z == _694))));
                }
                else
                {
                    _729 = false;
                }
                _779 = _682;
                _780 = _687 ? true : false;
                _781 = _729;
            }
            float3 _1755;
            float3 _1756;
            if (!_781)
            {
                float _796;
                if (_780)
                {
                    uint3 _791 = uint3(int3(_265, _266, int(Fwd_TiledLightsShadeInfo._m0[_641].shadowMaskIndex)));
                    _796 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_791.xy), uint(_791.z), 0u)).x;
                }
                else
                {
                    _796 = 1.0;
                }
                float3 _797 = _779 * _796;
                float _804 = fast::clamp(dot(_252, _665), 0.0, 1.0);
                float3 _1748;
                float3 _1749;
                if (_644 == 8)
                {
                    float _860 = float(Fwd_TiledLightsShadeInfo._m0[_641].resIndex & 65535u);
                    float3 _1746;
                    float3 _1747;
                    do
                    {
                        float3 _867 = float3(Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[0].z);
                        float3 _871 = float3(Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[1].z);
                        float3 _875 = float3(Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[2].z);
                        float3 _879 = float3(Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[3].z);
                        uint _881 = uint(Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[0].w);
                        bool _883 = Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[1].w != 0.0;
                        bool _885 = Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[2].w != 0.0;
                        float3 _895 = _867 - in.in_var_TEXCOORD2.xyz;
                        bool _897 = dot(_895, cross(_871 - _867, _879 - _867)) < 0.0;
                        bool _898 = !_883;
                        if (_897 && _898)
                        {
                            _1746 = float3(0.0);
                            _1747 = float3(0.0);
                            break;
                        }
                        float _904 = fast::clamp(dot(_252, _385), 0.0, 1.0);
                        float2 _909 = (float2(precise::max(_325, 0.0199999995529651641845703125), sqrt(1.0 - _904)) * 0.984375) + float2(0.0078125);
                        float4 _913 = LTCTex_1.sample(SampStateTrilinearClamp, _909, level(0.0));
                        float4 _917 = LTCTex_2.sample(SampStateTrilinearClamp, _909, level(0.0));
                        float3x3 _924 = float3x3(float3(_913.x, 0.0, _913.z), float3(0.0, 1.0, 0.0), float3(_913.y, 0.0, _913.w));
                        float3 _927 = fast::normalize(_385 - (_252 * _904));
                        float3 _928 = cross(_252, _927);
                        float3 _1736;
                        float3 _1737;
                        if (_881 == 1u)
                        {
                            float3x3 _1426 = float3x3(_927, _928, _252);
                            float3x3 _1427 = _1426 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1428 = _895 * _1427;
                            float3 _1429 = _871 - in.in_var_TEXCOORD2.xyz;
                            float3 _1430 = _1429 * _1427;
                            float3 _1431 = _875 - in.in_var_TEXCOORD2.xyz;
                            float3 _1433 = _879 - in.in_var_TEXCOORD2.xyz;
                            float3 _1434 = _1433 * _1427;
                            float3 _1477;
                            if (_885)
                            {
                                float3 _1437 = _1430 - _1428;
                                float3 _1438 = _1434 - _1428;
                                float3 _1439 = cross(_1437, _1438);
                                float _1440 = dot(_1439, _1439);
                                float _1441 = dot(_1439, _1428);
                                float3 _1445 = ((_1439 * _1441) / float3(_1440)) - _1428;
                                float _1446 = dot(_1437, _1438);
                                float _1448 = 1.0 / dot(_1437, _1437);
                                float3 _1451 = _1438 - ((_1437 * _1446) * _1448);
                                float _1454 = dot(_1451, _1445) / dot(_1451, _1451);
                                float3 _1469 = float3(float2(0.125) + (float2((dot(_1437, _1445) * _1448) - ((_1446 * _1448) * _1454), _1454) * 0.75), _860);
                                _1477 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1469.xy, uint(rint(_1469.z)), level(log(2048.0 * (abs(_1441) / powr(_1440, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1477 = float3(1.0);
                            }
                            float3 _1478 = fast::normalize(_1428);
                            float3 _1479 = fast::normalize(_1430);
                            float3 _1480 = fast::normalize(_1431 * _1427);
                            float3 _1481 = fast::normalize(_1434);
                            float _1482 = dot(_1478, _1479);
                            float _1483 = abs(_1482);
                            float _1491 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1483)) * _1483)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1483) * _1483));
                            float _1502 = dot(_1479, _1480);
                            float _1503 = abs(_1502);
                            float _1511 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1503)) * _1503)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1503) * _1503));
                            float _1523 = dot(_1480, _1481);
                            float _1524 = abs(_1523);
                            float _1532 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1524)) * _1524)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1524) * _1524));
                            float _1544 = dot(_1481, _1478);
                            float _1545 = abs(_1544);
                            float _1553 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1545)) * _1545)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1545) * _1545));
                            float3 _1564 = (((cross(_1478, _1479) * ((_1482 > 0.0) ? _1491 : ((0.5 * rsqrt(precise::max(1.0 - (_1482 * _1482), 1.0000000116860974230803549289703e-07))) - _1491))) + (cross(_1479, _1480) * ((_1502 > 0.0) ? _1511 : ((0.5 * rsqrt(precise::max(1.0 - (_1502 * _1502), 1.0000000116860974230803549289703e-07))) - _1511)))) + (cross(_1480, _1481) * ((_1523 > 0.0) ? _1532 : ((0.5 * rsqrt(precise::max(1.0 - (_1523 * _1523), 1.0000000116860974230803549289703e-07))) - _1532)))) + (cross(_1481, _1478) * ((_1544 > 0.0) ? _1553 : ((0.5 * rsqrt(precise::max(1.0 - (_1544 * _1544), 1.0000000116860974230803549289703e-07))) - _1553)));
                            float _1565 = length(_1564);
                            float _1566 = _1564.z;
                            float3x3 _1583 = _1426 * _924;
                            float3 _1584 = _895 * _1583;
                            float3 _1585 = _1429 * _1583;
                            float3 _1587 = _1433 * _1583;
                            float3 _1630;
                            if (_885)
                            {
                                float3 _1590 = _1585 - _1584;
                                float3 _1591 = _1587 - _1584;
                                float3 _1592 = cross(_1590, _1591);
                                float _1593 = dot(_1592, _1592);
                                float _1594 = dot(_1592, _1584);
                                float3 _1598 = ((_1592 * _1594) / float3(_1593)) - _1584;
                                float _1599 = dot(_1590, _1591);
                                float _1601 = 1.0 / dot(_1590, _1590);
                                float3 _1604 = _1591 - ((_1590 * _1599) * _1601);
                                float _1607 = dot(_1604, _1598) / dot(_1604, _1604);
                                float3 _1622 = float3(float2(0.125) + (float2((dot(_1590, _1598) * _1601) - ((_1599 * _1601) * _1607), _1607) * 0.75), _860);
                                _1630 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1622.xy, uint(rint(_1622.z)), level(log(2048.0 * (abs(_1594) / powr(_1593, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1630 = float3(1.0);
                            }
                            float3 _1631 = fast::normalize(_1584);
                            float3 _1632 = fast::normalize(_1585);
                            float3 _1633 = fast::normalize(_1431 * _1583);
                            float3 _1634 = fast::normalize(_1587);
                            float _1635 = dot(_1631, _1632);
                            float _1636 = abs(_1635);
                            float _1644 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1636)) * _1636)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1636) * _1636));
                            float _1655 = dot(_1632, _1633);
                            float _1656 = abs(_1655);
                            float _1664 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1656)) * _1656)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1656) * _1656));
                            float _1676 = dot(_1633, _1634);
                            float _1677 = abs(_1676);
                            float _1685 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1677)) * _1677)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1677) * _1677));
                            float _1697 = dot(_1634, _1631);
                            float _1698 = abs(_1697);
                            float _1706 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1698)) * _1698)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1698) * _1698));
                            float3 _1717 = (((cross(_1631, _1632) * ((_1635 > 0.0) ? _1644 : ((0.5 * rsqrt(precise::max(1.0 - (_1635 * _1635), 1.0000000116860974230803549289703e-07))) - _1644))) + (cross(_1632, _1633) * ((_1655 > 0.0) ? _1664 : ((0.5 * rsqrt(precise::max(1.0 - (_1655 * _1655), 1.0000000116860974230803549289703e-07))) - _1664)))) + (cross(_1633, _1634) * ((_1676 > 0.0) ? _1685 : ((0.5 * rsqrt(precise::max(1.0 - (_1676 * _1676), 1.0000000116860974230803549289703e-07))) - _1685)))) + (cross(_1634, _1631) * ((_1697 > 0.0) ? _1706 : ((0.5 * rsqrt(precise::max(1.0 - (_1697 * _1697), 1.0000000116860974230803549289703e-07))) - _1706)));
                            float _1718 = length(_1717);
                            float _1719 = _1717.z;
                            _1736 = float3(_1565 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_897 ? (-_1566) : _1566) / _1565) * 0.5) + 0.5, _1565) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1477;
                            _1737 = float3(_1718 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_897 ? (-_1719) : _1719) / _1718) * 0.5) + 0.5, _1718) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1630;
                        }
                        else
                        {
                            float3 _1424;
                            float3 _1425;
                            if (_881 == 2u)
                            {
                                float3 _947;
                                float3 _949;
                                float3 _951;
                                float3 _1186;
                                do
                                {
                                    float3x3 _940 = float3x3(_927, _928, _252);
                                    float3 _941 = _895 * _940;
                                    float3 _943 = (_871 - in.in_var_TEXCOORD2.xyz) * _940;
                                    float3 _945 = (_875 - in.in_var_TEXCOORD2.xyz) * _940;
                                    _947 = (_941 + _945) * 0.5;
                                    _949 = (_943 - _945) * 0.5;
                                    _951 = (_943 - _941) * 0.5;
                                    float3 _952 = _947 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _953 = _949 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _954 = _951 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _956 = dot(cross(_953, _954), _952);
                                    bool _957 = _956 < 9.9999999747524270787835121154785e-07;
                                    if (_898 && _957)
                                    {
                                        _1186 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_883 && _957) && (_956 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1186 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _967 = dot(_953, _953);
                                    float _968 = dot(_954, _954);
                                    float _969 = dot(_953, _954);
                                    float _971 = _967 * _968;
                                    float _1024;
                                    float _1025;
                                    float3 _1026;
                                    float3 _1027;
                                    if ((abs(_969) / sqrt(_971)) > 0.001000000047497451305389404296875)
                                    {
                                        float _984 = _967 + _968;
                                        float _989 = 2.0 * sqrt(((-_969) * _969) + _971);
                                        float _992 = 0.5 * sqrt(_984 - _989);
                                        float _995 = 0.5 * sqrt(_984 + _989);
                                        float _996 = _992 + _995;
                                        float _997 = _992 - _995;
                                        float _998 = _996 * _996;
                                        float _999 = _997 * _997;
                                        float3 _1018;
                                        float3 _1019;
                                        if (_967 > _968)
                                        {
                                            float3 _1011 = _953 * _969;
                                            _1018 = _1011 + (_954 * (_999 - _967));
                                            _1019 = _1011 + (_954 * (_998 - _967));
                                        }
                                        else
                                        {
                                            float3 _1004 = _954 * _969;
                                            _1018 = _1004 + (_953 * (_999 - _968));
                                            _1019 = _1004 + (_953 * (_998 - _968));
                                        }
                                        _1024 = 1.0 / _999;
                                        _1025 = 1.0 / _998;
                                        _1026 = fast::normalize(_1018);
                                        _1027 = fast::normalize(_1019);
                                    }
                                    else
                                    {
                                        float _978 = 1.0 / _967;
                                        float _979 = 1.0 / _968;
                                        _1024 = _979;
                                        _1025 = _978;
                                        _1026 = _954 * sqrt(_979);
                                        _1027 = _953 * sqrt(_978);
                                    }
                                    float3 _1028 = cross(_1027, _1026);
                                    float3 _1034;
                                    if (dot(_952, _1028) < 0.0)
                                    {
                                        _1034 = _1028 * (-1.0);
                                    }
                                    else
                                    {
                                        _1034 = _1028;
                                    }
                                    float _1035 = dot(_1034, _952);
                                    float _1037 = dot(_1027, _952) / _1035;
                                    float _1039 = dot(_1026, _952) / _1035;
                                    float _1040 = _1035 * _1035;
                                    float _1041 = _1025 * _1040;
                                    float _1042 = _1024 * _1040;
                                    float _1043 = _1041 * _1042;
                                    float _1045 = 1.0 + (_1037 * _1037);
                                    float _1046 = _1039 * _1039;
                                    float4 _1056 = float4(_1043, ((_1043 * (_1045 + _1046)) - _1041) - _1042, (1.0 - (_1041 * _1045)) - (_1042 * (1.0 + _1046)), 1.0);
                                    float2 _1058 = _1056.yz * float2(0.3333333432674407958984375);
                                    float _1060 = _1058.y;
                                    float _1061 = _1058.x;
                                    float _1062 = -_1060;
                                    float _1064 = (_1062 * _1060) + _1061;
                                    float _1065 = -_1061;
                                    float _1067 = (_1065 * _1060) + _1043;
                                    float _1070 = dot(float2(_1060, _1065), float4(_1056.x, _1058.x, _1058.y, _1056.w).xy);
                                    float _1080 = sqrt(dot(float2(4.0 * _1064, -_1067), float3(_1064, _1067, _1070).zy));
                                    float _1083 = precise::atan2(_1080, -((((-2.0) * _1060) * _1064) + _1067)) * 0.3333333432674407958984375;
                                    float _1086 = 2.0 * sqrt(-_1064);
                                    float _1088 = _1086 * cos(_1083);
                                    float _1091 = _1086 * cos(_1083 + 2.0943334102630615234375);
                                    float _1096 = (((_1088 + _1091) > (2.0 * _1060)) ? _1088 : _1091) - _1060;
                                    float _1097 = -_1043;
                                    float _1099 = 2.0 * _1061;
                                    float _1105 = precise::atan2(_1043 * _1080, -((_1097 * _1067) + (_1099 * _1070))) * 0.3333333432674407958984375;
                                    float _1108 = 2.0 * sqrt(-_1070);
                                    float _1110 = _1108 * cos(_1105);
                                    float _1113 = _1108 * cos(_1105 + 2.0943334102630615234375);
                                    float _1117 = (((_1110 + _1113) < _1099) ? _1110 : _1113) + _1061;
                                    float _1120 = ((-_1096) * _1117) - _1097;
                                    float _1128 = _1097 / _1117;
                                    float _1129 = ((_1061 * _1120) - (_1060 * (_1096 * _1097))) / ((_1062 * _1120) + (_1061 * _1117));
                                    float3 _1130 = float3(_1128, _1129, _1096);
                                    float3 _1145;
                                    if ((_1128 < _1129) && (_1128 < _1096))
                                    {
                                        _1145 = _1130.yxz;
                                    }
                                    else
                                    {
                                        float3 _1143;
                                        if ((_1096 < _1128) && (_1096 < _1129))
                                        {
                                            _1143 = _1130.xzy;
                                        }
                                        else
                                        {
                                            _1143 = _1130;
                                        }
                                        _1145 = _1143;
                                    }
                                    float _1160 = -_1145.y;
                                    float _1162 = sqrt(_1160 / _1145.z);
                                    float _1164 = sqrt(_1160 / _1145.x);
                                    float _1172 = (_1162 * _1164) * rsqrt((1.0 + (_1162 * _1162)) * (1.0 + (_1164 * _1164)));
                                    _1186 = float3(_1172 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1041 * _1037) / (_1041 - _1145.y), (_1042 * _1039) / (_1042 - _1145.y), 1.0) * transpose(float3x3(_1027, _1026, _1034))).z * 0.5) + 0.5, _1172) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1423;
                                do
                                {
                                    float3 _1189 = _947 * _924;
                                    float3 _1190 = _949 * _924;
                                    float3 _1191 = _951 * _924;
                                    float _1193 = dot(cross(_1190, _1191), _1189);
                                    bool _1194 = _1193 < 9.9999999747524270787835121154785e-07;
                                    if (_898 && _1194)
                                    {
                                        _1423 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_883 && _1194) && (_1193 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1423 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1204 = dot(_1190, _1190);
                                    float _1205 = dot(_1191, _1191);
                                    float _1206 = dot(_1190, _1191);
                                    float _1208 = _1204 * _1205;
                                    float _1261;
                                    float _1262;
                                    float3 _1263;
                                    float3 _1264;
                                    if ((abs(_1206) / sqrt(_1208)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1221 = _1204 + _1205;
                                        float _1226 = 2.0 * sqrt(((-_1206) * _1206) + _1208);
                                        float _1229 = 0.5 * sqrt(_1221 - _1226);
                                        float _1232 = 0.5 * sqrt(_1221 + _1226);
                                        float _1233 = _1229 + _1232;
                                        float _1234 = _1229 - _1232;
                                        float _1235 = _1233 * _1233;
                                        float _1236 = _1234 * _1234;
                                        float3 _1255;
                                        float3 _1256;
                                        if (_1204 > _1205)
                                        {
                                            float3 _1248 = _1190 * _1206;
                                            _1255 = _1248 + (_1191 * (_1236 - _1204));
                                            _1256 = _1248 + (_1191 * (_1235 - _1204));
                                        }
                                        else
                                        {
                                            float3 _1241 = _1191 * _1206;
                                            _1255 = _1241 + (_1190 * (_1236 - _1205));
                                            _1256 = _1241 + (_1190 * (_1235 - _1205));
                                        }
                                        _1261 = 1.0 / _1236;
                                        _1262 = 1.0 / _1235;
                                        _1263 = fast::normalize(_1255);
                                        _1264 = fast::normalize(_1256);
                                    }
                                    else
                                    {
                                        float _1215 = 1.0 / _1204;
                                        float _1216 = 1.0 / _1205;
                                        _1261 = _1216;
                                        _1262 = _1215;
                                        _1263 = _1191 * sqrt(_1216);
                                        _1264 = _1190 * sqrt(_1215);
                                    }
                                    float3 _1265 = cross(_1264, _1263);
                                    float3 _1271;
                                    if (dot(_1189, _1265) < 0.0)
                                    {
                                        _1271 = _1265 * (-1.0);
                                    }
                                    else
                                    {
                                        _1271 = _1265;
                                    }
                                    float _1272 = dot(_1271, _1189);
                                    float _1274 = dot(_1264, _1189) / _1272;
                                    float _1276 = dot(_1263, _1189) / _1272;
                                    float _1277 = _1272 * _1272;
                                    float _1278 = _1262 * _1277;
                                    float _1279 = _1261 * _1277;
                                    float _1280 = _1278 * _1279;
                                    float _1282 = 1.0 + (_1274 * _1274);
                                    float _1283 = _1276 * _1276;
                                    float4 _1293 = float4(_1280, ((_1280 * (_1282 + _1283)) - _1278) - _1279, (1.0 - (_1278 * _1282)) - (_1279 * (1.0 + _1283)), 1.0);
                                    float2 _1295 = _1293.yz * float2(0.3333333432674407958984375);
                                    float _1297 = _1295.y;
                                    float _1298 = _1295.x;
                                    float _1299 = -_1297;
                                    float _1301 = (_1299 * _1297) + _1298;
                                    float _1302 = -_1298;
                                    float _1304 = (_1302 * _1297) + _1280;
                                    float _1307 = dot(float2(_1297, _1302), float4(_1293.x, _1295.x, _1295.y, _1293.w).xy);
                                    float _1317 = sqrt(dot(float2(4.0 * _1301, -_1304), float3(_1301, _1304, _1307).zy));
                                    float _1320 = precise::atan2(_1317, -((((-2.0) * _1297) * _1301) + _1304)) * 0.3333333432674407958984375;
                                    float _1323 = 2.0 * sqrt(-_1301);
                                    float _1325 = _1323 * cos(_1320);
                                    float _1328 = _1323 * cos(_1320 + 2.0943334102630615234375);
                                    float _1333 = (((_1325 + _1328) > (2.0 * _1297)) ? _1325 : _1328) - _1297;
                                    float _1334 = -_1280;
                                    float _1336 = 2.0 * _1298;
                                    float _1342 = precise::atan2(_1280 * _1317, -((_1334 * _1304) + (_1336 * _1307))) * 0.3333333432674407958984375;
                                    float _1345 = 2.0 * sqrt(-_1307);
                                    float _1347 = _1345 * cos(_1342);
                                    float _1350 = _1345 * cos(_1342 + 2.0943334102630615234375);
                                    float _1354 = (((_1347 + _1350) < _1336) ? _1347 : _1350) + _1298;
                                    float _1357 = ((-_1333) * _1354) - _1334;
                                    float _1365 = _1334 / _1354;
                                    float _1366 = ((_1298 * _1357) - (_1297 * (_1333 * _1334))) / ((_1299 * _1357) + (_1298 * _1354));
                                    float3 _1367 = float3(_1365, _1366, _1333);
                                    float3 _1382;
                                    if ((_1365 < _1366) && (_1365 < _1333))
                                    {
                                        _1382 = _1367.yxz;
                                    }
                                    else
                                    {
                                        float3 _1380;
                                        if ((_1333 < _1365) && (_1333 < _1366))
                                        {
                                            _1380 = _1367.xzy;
                                        }
                                        else
                                        {
                                            _1380 = _1367;
                                        }
                                        _1382 = _1380;
                                    }
                                    float _1397 = -_1382.y;
                                    float _1399 = sqrt(_1397 / _1382.z);
                                    float _1401 = sqrt(_1397 / _1382.x);
                                    float _1409 = (_1399 * _1401) * rsqrt((1.0 + (_1399 * _1399)) * (1.0 + (_1401 * _1401)));
                                    _1423 = float3(_1409 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1278 * _1274) / (_1278 - _1382.y), (_1279 * _1276) / (_1279 - _1382.y), 1.0) * transpose(float3x3(_1264, _1263, _1271))).z * 0.5) + 0.5, _1409) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1424 = _1186;
                                _1425 = _1423;
                            }
                            else
                            {
                                _1424 = float3(0.0);
                                _1425 = float3(0.0);
                            }
                            _1736 = _1424;
                            _1737 = _1425;
                        }
                        _1746 = _1736;
                        _1747 = _1737 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_641].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD2.xyz, _252), 0.0, 1.0)) * _917.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _917.y));
                        break;
                    } while(false);
                    _1748 = _1746;
                    _1749 = _1747;
                }
                else
                {
                    float3 _810 = fast::normalize(_281 + _665);
                    float3 _813 = float3(_804);
                    float3 _814 = float3(fast::clamp(dot(_281, _810), 0.0, 1.0));
                    float3 _818 = _300 + (((_814 * 2.0) * _814) * _286);
                    float _819 = _818.x;
                    float3 _820 = float3(1.0) - _813;
                    float _821 = _820.x;
                    float3 _832;
                    _832.x = (_813 * ((mix(1.0, _819, (((_821 * _821) * _821) * _821) * _821) * mix(1.0, _819, _318)) * _299)).x;
                    float _834 = fast::clamp(dot(_252, _810), 0.0, 1.0);
                    float _838 = (((_834 * _327) - _834) * _834) + 1.0;
                    _1748 = _832;
                    _1749 = (mix(PER_MATERIAL.MatSpecColor.xyz, _356, float3(powr(1.0 - fast::clamp(dot(_665, _810), 0.0, 1.0), 5.0))) * ((_327 / (_838 * _838)) * (0.5 / ((_804 * _341) + (_293 * sqrt(((((-_804) * _327) + _804) * _804) + _327)))))) * _804;
                }
                _1755 = _613 + (_1749 * _797);
                _1756 = _615 + (_797 * _1748.x);
            }
            else
            {
                _1755 = _613;
                _1756 = _615;
            }
            _614 = _1755;
            _616 = _1756;
        }
        else
        {
            _614 = _613;
            _616 = _615;
        }
        _611 = _610;
        _618 = _617;
        int _1759;
        uint _1761;
        uint _1762;
        int _1758 = _619;
        for (;;)
        {
            if (_618 < 8u)
            {
                _1759 = int(spvFindLSB(_611 & uint((_1758 < 31) ? (~((1 << ((_1758 + 1) & 31)) - 1)) : 0)));
                if (_1759 >= 0)
                {
                    _620 = _1759;
                    break;
                }
                _1762 = _618 + 1u;
                _1761 = Fwd_TileLightMask._m0[_1762 + _383];
                _1758 = _1759;
                _611 = _1761;
                _618 = _1762;
                continue;
            }
            else
            {
                _620 = _1758;
                break;
            }
        }
        _610 = _611;
        _613 = _614;
        _615 = _616;
        _617 = _618;
        _619 = _620;
        continue;
    }
    float3 _630 = (_615 * (((_217 * _217) * PER_MATERIAL.MatDifColor.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _613;
    float4 _631 = float4(_630.x, _630.y, _630.z, float4(0.0).w);
    _631.w = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0)).x;
    out.out_var_SV_Target0 = float4(_631.x, _631.y, _631.z, _631.w);
    return out;
}

