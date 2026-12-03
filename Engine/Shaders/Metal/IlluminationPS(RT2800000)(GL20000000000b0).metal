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
    char _m7_pad[32];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

constant float3 _164 = {};
constant float3 _165 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> LTCTex_2 [[texture(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(3)]], texture2d<float> specularTex [[texture(4)]], texture2d<float> normalsTex [[texture(5)]], texture2d<float> detailTex [[texture(6)]], texture2d<float> Bump2Tex [[texture(7)]], texture2d<float> smoothnessTex [[texture(8)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(9)]], texture2d<float> BlendTex [[texture(10)]], texture2d<float> LTCTex_1 [[texture(11)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(12)]], texture2d_array<float> Fwd_SpotTexArray [[texture(13)]], texture2d<float> smoothness2Tex [[texture(14)]], texture2d<float> Fwd_RandomRotations [[texture(15)]], texture2d<float> diffuseTex [[texture(16)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(17)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1871;
    do
    {
        float3 _180 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _182 = dot(_180, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _206;
        if (_182)
        {
            float4 _191 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _192 = _191.xyz;
            _206 = _180 * precise::max((_192 * powr(precise::max(dot(_192, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _191.w, float3(0.0)).xyz;
        }
        else
        {
            _206 = _180;
        }
        if (_182 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1871 = float4(_206.x, _206.y, _206.z, float4(0.0).w);
            break;
        }
        float4 _225 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _226 = float3(_225.y, _225.x, _164.z);
        float2 _227 = _225.yx;
        _226.z = sqrt(fast::clamp(1.0 + dot(_227, -_227), 0.0, 1.0));
        float4 _240 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float4 _248 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _256 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _271 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
        float _277 = fast::clamp(powr((in.in_var_COLOR0.w * _271.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
        float2 _281 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float4 _284 = Diffuse2Tex.sample(ssMaterialAnisoHigh, _281);
        float3 _289 = float3(_277);
        float3 _290 = mix(PER_MATERIAL.MatDifColor.xyz * _248.xyz, float3(_284.xyz), _289);
        float4 _294 = smoothness2Tex.sample(ssMaterialTrilinear, _281);
        float _296 = mix(PER_MATERIAL.MatSpecColor.w * _240.x, _294.x, _277);
        float3 _300 = mix(PER_MATERIAL.MatSpecColor.xyz * _256.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _289);
        float4 _304 = Bump2Tex.sample(ssMaterialAnisoHigh, _281);
        float3 _305 = float3(_304.y, _304.x, _164.z);
        float2 _306 = _304.yx;
        _305.z = sqrt(fast::clamp(1.0 + dot(_306, -_306), 0.0, 1.0));
        float3 _313 = mix(_226, _305, _289);
        float4 _328 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _333 = ((_328.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _336 = _313.xy + _333.xy;
        float _340 = _296 + (_296 * _333.w);
        float3 _346 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_336.x, _336.y, _313.z));
        float2 _351 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _356 = _351 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _359 = int(_356.x);
        int _360 = int(_356.y);
        int3 _362 = int4(_359, _360, 0, 0).xyz;
        float3 _373 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_362.xy), uint(_362.z), 0).x);
        float3 _375 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _377 = fast::clamp(dot(_346, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _379 = 1.0 - precise::min(_340, 1.0);
        float _380 = _379 * _379;
        float3 _382 = fast::normalize(_375 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _386 = abs(dot(_346, _375));
        float _387 = _386 + 9.9999997473787516355514526367188e-06;
        float3 _388 = float3(_377);
        float3 _390 = float3(fast::clamp(dot(_375, _382), 0.0, 1.0));
        float _393 = mix(1.0, 0.662251651287078857421875, _380);
        float3 _394 = float3(0.5 * _380);
        float3 _398 = _394 + (((_390 * 2.0) * _390) * _380);
        float _399 = _398.x;
        float3 _400 = float3(1.0) - _388;
        float _401 = _400.x;
        float3 _407 = float3(1.0) - precise::max(float3(_387), float3(0.100000001490116119384765625));
        float _408 = _407.x;
        float _412 = (((_408 * _408) * _408) * _408) * _408;
        float _418 = 1.0 - _340;
        float _419 = _418 * _418;
        float _420 = precise::max(_419, 0.001000000047497451305389404296875);
        float _421 = _420 * _420;
        float _423 = fast::clamp(dot(_346, _382), 0.0, 1.0);
        float _427 = (((_423 * _421) - _423) * _423) + 1.0;
        float _435 = sqrt((((((-9.9999997473787516355514526367188e-06) - _386) * _421) + _387) * _387) + _421);
        float3 _450 = float3(fast::clamp(dot(_300, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _464 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _466 = _464.x;
        uint _477 = ((uint(_351.y * float(_464.y)) * _466) + uint(_351.x * float(_466))) * 8u;
        float3 _478 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _479 = -_478;
        float _481 = 6.0 - (_340 * 6.0);
        float _483 = fast::clamp(dot(_479, _346), 0.0, 1.0);
        float4 _487 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_483, _340), level(0.0));
        float3 _490 = mix(_487.xxx, _487.yyy, _300);
        float4 _493 = Fwd_RandomRotations.read(uint2(uint2(_356)), 0u);
        float _494 = _493.w;
        float _496 = fast::clamp(1.0 - _494, 0.0, 1.0);
        float _499 = fast::clamp(1.0 - (_494 * 1.5), 0.0, 1.0);
        float _500 = _496 * _496;
        float _502 = precise::max(_499 * _499, 0.300000011920928955078125);
        float _507 = fast::clamp((powr(_483 + _502, _340) - 1.0) + _502, 0.0, 1.0);
        float3 _511;
        float3 _514;
        _511 = ((mix(_300, _450, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _382), 0.0, 1.0), 5.0))) * ((_421 / (_427 * _427)) * (0.5 / ((_377 * _435) + (_387 * sqrt(((((-_377) * _421) + _377) * _377) + _421)))))) * _377) * _373;
        _514 = _373 * (_388 * ((mix(1.0, _399, (((_401 * _401) * _401) * _401) * _401) * mix(1.0, _399, _412)) * _393)).x;
        float3 _512;
        float3 _515;
        float _517;
        int _519;
        uint _521;
        uint _523;
        int _526;
        float _516 = 0.0;
        int _518 = -1;
        uint _520 = Fwd_TileLightMask._m0[_477];
        uint _522 = 0u;
        for (;;)
        {
            _526 = _518;
            _521 = _520;
            _523 = _522;
            int _527;
            uint _529;
            uint _530;
            for (;;)
            {
                if (_523 < 8u)
                {
                    _527 = int(spvFindLSB(_521 & uint((_526 < 31) ? (~((1 << ((_526 + 1) & 31)) - 1)) : 0)));
                    if (_527 >= 0)
                    {
                        _519 = _527;
                        break;
                    }
                    _530 = _523 + 1u;
                    _529 = Fwd_TileLightMask._m0[_530 + _477];
                    _526 = _527;
                    _521 = _529;
                    _523 = _530;
                    continue;
                }
                else
                {
                    _519 = _526;
                    break;
                }
            }
            uint _551 = uint(_519) + (_523 * 32u);
            int _554 = int(Fwd_TiledLightsShadeInfo._m0[_551].lightType);
            if ((_519 < 0) || (_554 > 4))
            {
                break;
            }
            if (((_554 == 1) && (_516 < 1.0)) && true)
            {
                float3 _577 = Fwd_TiledLightsShadeInfo._m0[_551].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _581 = dot(Fwd_TiledLightsShadeInfo._m0[_551].projectorMatrix[0u].xyz, _577);
                float _585 = dot(Fwd_TiledLightsShadeInfo._m0[_551].projectorMatrix[1u].xyz, _577);
                float _589 = dot(Fwd_TiledLightsShadeInfo._m0[_551].projectorMatrix[2u].xyz, _577);
                float3 _590 = float3(_581, _585, _589);
                float3 _701;
                float3 _702;
                float _703;
                if (((abs(_581) < 1.0) && (abs(_585) < 1.0)) && (abs(_589) < 1.0))
                {
                    float3 _601 = _590 * _590;
                    float3 _602 = _601.yzx;
                    float3 _603 = _601.zxy;
                    float3 _616 = (_590 * sqrt((float3(1.0) - ((_602 + _603) * 0.5)) + ((_602 * _603) * 0.3333333432674407958984375))) * 1.0;
                    float _622 = fast::clamp(fast::clamp(1.0 + dot(_616, -_616), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_551].attenuationParams)[1], 0.0, 1.0);
                    float _638 = (1.0 - _516) * (((_622 * _622) * (3.0 - (2.0 * _622))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_551].attenuationParams)[0]);
                    float _640 = float(Fwd_TiledLightsShadeInfo._m0[_551].resIndex & 65535u);
                    float4 _644 = float4(_346, _640);
                    float3 _654 = Fwd_TiledLightsShadeInfo._m0[_551].color.xyz * _638;
                    float3 _665 = fast::normalize(reflect(_478, _346));
                    float3 _671 = select((_577 + Fwd_TiledLightsShadeInfo._m0[_551].shadowMatrix[0u].xyz) / _665, (_577 + Fwd_TiledLightsShadeInfo._m0[_551].shadowMatrix[1u].xyz) / _665, _665 > float3(0.0));
                    float4 _684 = float4((-_577) + (_665 * precise::min(precise::min(_671.x, _671.y), _671.z)), _640);
                    float4 _688 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _684.xyz, uint(rint(_684.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_551].resIndex >> 24u) & 255u), _481)));
                    _701 = _511 + ((((float3(_688.xyz) * _490).xyz * _654) * _507) * Fwd_TiledLightsShadeInfo._m0[_551].color.w);
                    _702 = _514 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _644.xyz, uint(rint(_644.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_551].resIndex >> 16u) & 255u))).xyz).xyz * _654) * _500);
                    _703 = _516 + _638;
                }
                else
                {
                    _701 = _511;
                    _702 = _514;
                    _703 = _516;
                }
                _512 = _701;
                _515 = _702;
                _517 = _703;
            }
            else
            {
                _512 = _511;
                _515 = _514;
                _517 = _516;
            }
            _511 = _512;
            _514 = _515;
            _516 = _517;
            _518 = _519;
            _520 = _521;
            _522 = _523;
            continue;
        }
        float3 _707;
        float3 _709;
        _707 = _511;
        _709 = _514;
        uint _705;
        float3 _708;
        float3 _710;
        uint _712;
        int _714;
        uint _704 = _521;
        uint _711 = _523;
        int _713 = _519;
        for (;;)
        {
            if (_713 < 0)
            {
                break;
            }
            uint _731 = uint(_713) + (_711 * 32u);
            int _734 = int(Fwd_TiledLightsShadeInfo._m0[_731].lightType);
            float3 _745 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _746 = Fwd_TiledLightsShadeInfo._m0[_731].posRad.xyz - _745;
            float _749 = length(_746);
            if ((true && (_734 > 4)) && (_749 < Fwd_TiledLightsShadeInfo._m0[_731].posRad.w))
            {
                float3 _755 = fast::normalize(_746);
                float _764 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_731].posRad.w - _749) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_731].posRad.w), 0.0, 1.0);
                float _768 = 1.0 + (precise::max(_749 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_731].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_731].attenuationParams)[0]);
                float _771 = (_764 * _764) / (_768 * _768);
                float3 _772 = Fwd_TiledLightsShadeInfo._m0[_731].color.xyz * _771;
                float3 _869;
                bool _870;
                bool _871;
                if (_734 == 6)
                {
                    float3 _866;
                    bool _867;
                    bool _868;
                    if (_771 > 0.0)
                    {
                        float4 _830 = float4(_745, 1.0) * Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix;
                        float _831 = _830.w;
                        float2 _834 = _830.xy / float2(_831);
                        float _836 = _834.x;
                        float _837 = _834.y;
                        bool _843 = ((_831 < 0.0) || (precise::min(_836, _837) < 0.0)) || (precise::max(_836, _837) > 1.0);
                        float3 _860;
                        if (_843)
                        {
                            _860 = _772;
                        }
                        else
                        {
                            float3 _854 = float3(_836, _837, float(Fwd_TiledLightsShadeInfo._m0[_731].resIndex & 65535u));
                            _860 = _772 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _854.xy, uint(rint(_854.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_731].resIndex >> 16u) & 255u))).xxx;
                        }
                        _866 = _860;
                        _867 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_731].shadowParams)[0] > 0.0) ? true : false;
                        _868 = _843 ? true : false;
                    }
                    else
                    {
                        _866 = _772;
                        _867 = false;
                        _868 = false;
                    }
                    _869 = _866;
                    _870 = _867;
                    _871 = _868;
                }
                else
                {
                    bool _777 = _734 == 7;
                    bool _819;
                    if (_777)
                    {
                        float3 _780 = abs(_746);
                        float _781 = _780.x;
                        float _782 = _780.y;
                        float _784 = _780.z;
                        _819 = Fwd_TiledLightsShadeInfo._m0[_731].resIndex != uint((((int(_781 > _782) * int(_781 > _784)) * int(_746.x == _781)) + ((int(_781 <= _782) * int(_782 > _784)) * (2 + int(_746.y == _782)))) + ((int(_781 <= _784) * int(_782 <= _784)) * (4 + int(_746.z == _784))));
                    }
                    else
                    {
                        _819 = false;
                    }
                    _869 = _772;
                    _870 = _777 ? true : false;
                    _871 = _819;
                }
                float3 _1845;
                float3 _1846;
                if (!_871)
                {
                    float _886;
                    if (_870)
                    {
                        uint3 _881 = uint3(int3(_359, _360, int(Fwd_TiledLightsShadeInfo._m0[_731].shadowMaskIndex)));
                        _886 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_881.xy), uint(_881.z), 0u)).x;
                    }
                    else
                    {
                        _886 = 1.0;
                    }
                    float3 _887 = _869 * _886;
                    float _894 = fast::clamp(dot(_346, _755), 0.0, 1.0);
                    float3 _1838;
                    float3 _1839;
                    if (_734 == 8)
                    {
                        float _950 = float(Fwd_TiledLightsShadeInfo._m0[_731].resIndex & 65535u);
                        float3 _1836;
                        float3 _1837;
                        do
                        {
                            float3 _957 = float3(Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[0].z);
                            float3 _961 = float3(Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[1].z);
                            float3 _965 = float3(Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[2].z);
                            float3 _969 = float3(Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[3].z);
                            uint _971 = uint(Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[0].w);
                            bool _973 = Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[1].w != 0.0;
                            bool _975 = Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[2].w != 0.0;
                            float3 _985 = _957 - in.in_var_TEXCOORD3.xyz;
                            bool _987 = dot(_985, cross(_961 - _957, _969 - _957)) < 0.0;
                            bool _988 = !_973;
                            if (_987 && _988)
                            {
                                _1836 = float3(0.0);
                                _1837 = float3(0.0);
                                break;
                            }
                            float _994 = fast::clamp(dot(_346, _479), 0.0, 1.0);
                            float2 _999 = (float2(precise::max(_419, 0.0199999995529651641845703125), sqrt(1.0 - _994)) * 0.984375) + float2(0.0078125);
                            float4 _1003 = LTCTex_1.sample(SampStateTrilinearClamp, _999, level(0.0));
                            float4 _1007 = LTCTex_2.sample(SampStateTrilinearClamp, _999, level(0.0));
                            float3x3 _1014 = float3x3(float3(_1003.x, 0.0, _1003.z), float3(0.0, 1.0, 0.0), float3(_1003.y, 0.0, _1003.w));
                            float3 _1017 = fast::normalize(_479 - (_346 * _994));
                            float3 _1018 = cross(_346, _1017);
                            float3 _1826;
                            float3 _1827;
                            if (_971 == 1u)
                            {
                                float3x3 _1516 = float3x3(_1017, _1018, _346);
                                float3x3 _1517 = _1516 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1518 = _985 * _1517;
                                float3 _1519 = _961 - in.in_var_TEXCOORD3.xyz;
                                float3 _1520 = _1519 * _1517;
                                float3 _1521 = _965 - in.in_var_TEXCOORD3.xyz;
                                float3 _1523 = _969 - in.in_var_TEXCOORD3.xyz;
                                float3 _1524 = _1523 * _1517;
                                float3 _1567;
                                if (_975)
                                {
                                    float3 _1527 = _1520 - _1518;
                                    float3 _1528 = _1524 - _1518;
                                    float3 _1529 = cross(_1527, _1528);
                                    float _1530 = dot(_1529, _1529);
                                    float _1531 = dot(_1529, _1518);
                                    float3 _1535 = ((_1529 * _1531) / float3(_1530)) - _1518;
                                    float _1536 = dot(_1527, _1528);
                                    float _1538 = 1.0 / dot(_1527, _1527);
                                    float3 _1541 = _1528 - ((_1527 * _1536) * _1538);
                                    float _1544 = dot(_1541, _1535) / dot(_1541, _1541);
                                    float3 _1559 = float3(float2(0.125) + (float2((dot(_1527, _1535) * _1538) - ((_1536 * _1538) * _1544), _1544) * 0.75), _950);
                                    _1567 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1559.xy, uint(rint(_1559.z)), level(log(2048.0 * (abs(_1531) / powr(_1530, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1567 = float3(1.0);
                                }
                                float3 _1568 = fast::normalize(_1518);
                                float3 _1569 = fast::normalize(_1520);
                                float3 _1570 = fast::normalize(_1521 * _1517);
                                float3 _1571 = fast::normalize(_1524);
                                float _1572 = dot(_1568, _1569);
                                float _1573 = abs(_1572);
                                float _1581 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1573)) * _1573)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1573) * _1573));
                                float _1592 = dot(_1569, _1570);
                                float _1593 = abs(_1592);
                                float _1601 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1593)) * _1593)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1593) * _1593));
                                float _1613 = dot(_1570, _1571);
                                float _1614 = abs(_1613);
                                float _1622 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1614)) * _1614)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1614) * _1614));
                                float _1634 = dot(_1571, _1568);
                                float _1635 = abs(_1634);
                                float _1643 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1635)) * _1635)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1635) * _1635));
                                float3 _1654 = (((cross(_1568, _1569) * ((_1572 > 0.0) ? _1581 : ((0.5 * rsqrt(precise::max(1.0 - (_1572 * _1572), 1.0000000116860974230803549289703e-07))) - _1581))) + (cross(_1569, _1570) * ((_1592 > 0.0) ? _1601 : ((0.5 * rsqrt(precise::max(1.0 - (_1592 * _1592), 1.0000000116860974230803549289703e-07))) - _1601)))) + (cross(_1570, _1571) * ((_1613 > 0.0) ? _1622 : ((0.5 * rsqrt(precise::max(1.0 - (_1613 * _1613), 1.0000000116860974230803549289703e-07))) - _1622)))) + (cross(_1571, _1568) * ((_1634 > 0.0) ? _1643 : ((0.5 * rsqrt(precise::max(1.0 - (_1634 * _1634), 1.0000000116860974230803549289703e-07))) - _1643)));
                                float _1655 = length(_1654);
                                float _1656 = _1654.z;
                                float3x3 _1673 = _1516 * _1014;
                                float3 _1674 = _985 * _1673;
                                float3 _1675 = _1519 * _1673;
                                float3 _1677 = _1523 * _1673;
                                float3 _1720;
                                if (_975)
                                {
                                    float3 _1680 = _1675 - _1674;
                                    float3 _1681 = _1677 - _1674;
                                    float3 _1682 = cross(_1680, _1681);
                                    float _1683 = dot(_1682, _1682);
                                    float _1684 = dot(_1682, _1674);
                                    float3 _1688 = ((_1682 * _1684) / float3(_1683)) - _1674;
                                    float _1689 = dot(_1680, _1681);
                                    float _1691 = 1.0 / dot(_1680, _1680);
                                    float3 _1694 = _1681 - ((_1680 * _1689) * _1691);
                                    float _1697 = dot(_1694, _1688) / dot(_1694, _1694);
                                    float3 _1712 = float3(float2(0.125) + (float2((dot(_1680, _1688) * _1691) - ((_1689 * _1691) * _1697), _1697) * 0.75), _950);
                                    _1720 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1712.xy, uint(rint(_1712.z)), level(log(2048.0 * (abs(_1684) / powr(_1683, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1720 = float3(1.0);
                                }
                                float3 _1721 = fast::normalize(_1674);
                                float3 _1722 = fast::normalize(_1675);
                                float3 _1723 = fast::normalize(_1521 * _1673);
                                float3 _1724 = fast::normalize(_1677);
                                float _1725 = dot(_1721, _1722);
                                float _1726 = abs(_1725);
                                float _1734 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1726)) * _1726)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1726) * _1726));
                                float _1745 = dot(_1722, _1723);
                                float _1746 = abs(_1745);
                                float _1754 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1746)) * _1746)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1746) * _1746));
                                float _1766 = dot(_1723, _1724);
                                float _1767 = abs(_1766);
                                float _1775 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1767)) * _1767)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1767) * _1767));
                                float _1787 = dot(_1724, _1721);
                                float _1788 = abs(_1787);
                                float _1796 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1788)) * _1788)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1788) * _1788));
                                float3 _1807 = (((cross(_1721, _1722) * ((_1725 > 0.0) ? _1734 : ((0.5 * rsqrt(precise::max(1.0 - (_1725 * _1725), 1.0000000116860974230803549289703e-07))) - _1734))) + (cross(_1722, _1723) * ((_1745 > 0.0) ? _1754 : ((0.5 * rsqrt(precise::max(1.0 - (_1745 * _1745), 1.0000000116860974230803549289703e-07))) - _1754)))) + (cross(_1723, _1724) * ((_1766 > 0.0) ? _1775 : ((0.5 * rsqrt(precise::max(1.0 - (_1766 * _1766), 1.0000000116860974230803549289703e-07))) - _1775)))) + (cross(_1724, _1721) * ((_1787 > 0.0) ? _1796 : ((0.5 * rsqrt(precise::max(1.0 - (_1787 * _1787), 1.0000000116860974230803549289703e-07))) - _1796)));
                                float _1808 = length(_1807);
                                float _1809 = _1807.z;
                                _1826 = float3(_1655 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_987 ? (-_1656) : _1656) / _1655) * 0.5) + 0.5, _1655) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1567;
                                _1827 = float3(_1808 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_987 ? (-_1809) : _1809) / _1808) * 0.5) + 0.5, _1808) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1720;
                            }
                            else
                            {
                                float3 _1514;
                                float3 _1515;
                                if (_971 == 2u)
                                {
                                    float3 _1037;
                                    float3 _1039;
                                    float3 _1041;
                                    float3 _1276;
                                    do
                                    {
                                        float3x3 _1030 = float3x3(_1017, _1018, _346);
                                        float3 _1031 = _985 * _1030;
                                        float3 _1033 = (_961 - in.in_var_TEXCOORD3.xyz) * _1030;
                                        float3 _1035 = (_965 - in.in_var_TEXCOORD3.xyz) * _1030;
                                        _1037 = (_1031 + _1035) * 0.5;
                                        _1039 = (_1033 - _1035) * 0.5;
                                        _1041 = (_1033 - _1031) * 0.5;
                                        float3 _1042 = _1037 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1043 = _1039 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1044 = _1041 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1046 = dot(cross(_1043, _1044), _1042);
                                        bool _1047 = _1046 < 9.9999999747524270787835121154785e-07;
                                        if (_988 && _1047)
                                        {
                                            _1276 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_973 && _1047) && (_1046 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1276 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1057 = dot(_1043, _1043);
                                        float _1058 = dot(_1044, _1044);
                                        float _1059 = dot(_1043, _1044);
                                        float _1061 = _1057 * _1058;
                                        float _1114;
                                        float _1115;
                                        float3 _1116;
                                        float3 _1117;
                                        if ((abs(_1059) / sqrt(_1061)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1074 = _1057 + _1058;
                                            float _1079 = 2.0 * sqrt(((-_1059) * _1059) + _1061);
                                            float _1082 = 0.5 * sqrt(_1074 - _1079);
                                            float _1085 = 0.5 * sqrt(_1074 + _1079);
                                            float _1086 = _1082 + _1085;
                                            float _1087 = _1082 - _1085;
                                            float _1088 = _1086 * _1086;
                                            float _1089 = _1087 * _1087;
                                            float3 _1108;
                                            float3 _1109;
                                            if (_1057 > _1058)
                                            {
                                                float3 _1101 = _1043 * _1059;
                                                _1108 = _1101 + (_1044 * (_1089 - _1057));
                                                _1109 = _1101 + (_1044 * (_1088 - _1057));
                                            }
                                            else
                                            {
                                                float3 _1094 = _1044 * _1059;
                                                _1108 = _1094 + (_1043 * (_1089 - _1058));
                                                _1109 = _1094 + (_1043 * (_1088 - _1058));
                                            }
                                            _1114 = 1.0 / _1089;
                                            _1115 = 1.0 / _1088;
                                            _1116 = fast::normalize(_1108);
                                            _1117 = fast::normalize(_1109);
                                        }
                                        else
                                        {
                                            float _1068 = 1.0 / _1057;
                                            float _1069 = 1.0 / _1058;
                                            _1114 = _1069;
                                            _1115 = _1068;
                                            _1116 = _1044 * sqrt(_1069);
                                            _1117 = _1043 * sqrt(_1068);
                                        }
                                        float3 _1118 = cross(_1117, _1116);
                                        float3 _1124;
                                        if (dot(_1042, _1118) < 0.0)
                                        {
                                            _1124 = _1118 * (-1.0);
                                        }
                                        else
                                        {
                                            _1124 = _1118;
                                        }
                                        float _1125 = dot(_1124, _1042);
                                        float _1127 = dot(_1117, _1042) / _1125;
                                        float _1129 = dot(_1116, _1042) / _1125;
                                        float _1130 = _1125 * _1125;
                                        float _1131 = _1115 * _1130;
                                        float _1132 = _1114 * _1130;
                                        float _1133 = _1131 * _1132;
                                        float _1135 = 1.0 + (_1127 * _1127);
                                        float _1136 = _1129 * _1129;
                                        float4 _1146 = float4(_1133, ((_1133 * (_1135 + _1136)) - _1131) - _1132, (1.0 - (_1131 * _1135)) - (_1132 * (1.0 + _1136)), 1.0);
                                        float2 _1148 = _1146.yz * float2(0.3333333432674407958984375);
                                        float _1150 = _1148.y;
                                        float _1151 = _1148.x;
                                        float _1152 = -_1150;
                                        float _1154 = (_1152 * _1150) + _1151;
                                        float _1155 = -_1151;
                                        float _1157 = (_1155 * _1150) + _1133;
                                        float _1160 = dot(float2(_1150, _1155), float4(_1146.x, _1148.x, _1148.y, _1146.w).xy);
                                        float _1170 = sqrt(dot(float2(4.0 * _1154, -_1157), float3(_1154, _1157, _1160).zy));
                                        float _1173 = precise::atan2(_1170, -((((-2.0) * _1150) * _1154) + _1157)) * 0.3333333432674407958984375;
                                        float _1176 = 2.0 * sqrt(-_1154);
                                        float _1178 = _1176 * cos(_1173);
                                        float _1181 = _1176 * cos(_1173 + 2.0943334102630615234375);
                                        float _1186 = (((_1178 + _1181) > (2.0 * _1150)) ? _1178 : _1181) - _1150;
                                        float _1187 = -_1133;
                                        float _1189 = 2.0 * _1151;
                                        float _1195 = precise::atan2(_1133 * _1170, -((_1187 * _1157) + (_1189 * _1160))) * 0.3333333432674407958984375;
                                        float _1198 = 2.0 * sqrt(-_1160);
                                        float _1200 = _1198 * cos(_1195);
                                        float _1203 = _1198 * cos(_1195 + 2.0943334102630615234375);
                                        float _1207 = (((_1200 + _1203) < _1189) ? _1200 : _1203) + _1151;
                                        float _1210 = ((-_1186) * _1207) - _1187;
                                        float _1218 = _1187 / _1207;
                                        float _1219 = ((_1151 * _1210) - (_1150 * (_1186 * _1187))) / ((_1152 * _1210) + (_1151 * _1207));
                                        float3 _1220 = float3(_1218, _1219, _1186);
                                        float3 _1235;
                                        if ((_1218 < _1219) && (_1218 < _1186))
                                        {
                                            _1235 = _1220.yxz;
                                        }
                                        else
                                        {
                                            float3 _1233;
                                            if ((_1186 < _1218) && (_1186 < _1219))
                                            {
                                                _1233 = _1220.xzy;
                                            }
                                            else
                                            {
                                                _1233 = _1220;
                                            }
                                            _1235 = _1233;
                                        }
                                        float _1250 = -_1235.y;
                                        float _1252 = sqrt(_1250 / _1235.z);
                                        float _1254 = sqrt(_1250 / _1235.x);
                                        float _1262 = (_1252 * _1254) * rsqrt((1.0 + (_1252 * _1252)) * (1.0 + (_1254 * _1254)));
                                        _1276 = float3(_1262 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1131 * _1127) / (_1131 - _1235.y), (_1132 * _1129) / (_1132 - _1235.y), 1.0) * transpose(float3x3(_1117, _1116, _1124))).z * 0.5) + 0.5, _1262) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1513;
                                    do
                                    {
                                        float3 _1279 = _1037 * _1014;
                                        float3 _1280 = _1039 * _1014;
                                        float3 _1281 = _1041 * _1014;
                                        float _1283 = dot(cross(_1280, _1281), _1279);
                                        bool _1284 = _1283 < 9.9999999747524270787835121154785e-07;
                                        if (_988 && _1284)
                                        {
                                            _1513 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_973 && _1284) && (_1283 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1513 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1294 = dot(_1280, _1280);
                                        float _1295 = dot(_1281, _1281);
                                        float _1296 = dot(_1280, _1281);
                                        float _1298 = _1294 * _1295;
                                        float _1351;
                                        float _1352;
                                        float3 _1353;
                                        float3 _1354;
                                        if ((abs(_1296) / sqrt(_1298)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1311 = _1294 + _1295;
                                            float _1316 = 2.0 * sqrt(((-_1296) * _1296) + _1298);
                                            float _1319 = 0.5 * sqrt(_1311 - _1316);
                                            float _1322 = 0.5 * sqrt(_1311 + _1316);
                                            float _1323 = _1319 + _1322;
                                            float _1324 = _1319 - _1322;
                                            float _1325 = _1323 * _1323;
                                            float _1326 = _1324 * _1324;
                                            float3 _1345;
                                            float3 _1346;
                                            if (_1294 > _1295)
                                            {
                                                float3 _1338 = _1280 * _1296;
                                                _1345 = _1338 + (_1281 * (_1326 - _1294));
                                                _1346 = _1338 + (_1281 * (_1325 - _1294));
                                            }
                                            else
                                            {
                                                float3 _1331 = _1281 * _1296;
                                                _1345 = _1331 + (_1280 * (_1326 - _1295));
                                                _1346 = _1331 + (_1280 * (_1325 - _1295));
                                            }
                                            _1351 = 1.0 / _1326;
                                            _1352 = 1.0 / _1325;
                                            _1353 = fast::normalize(_1345);
                                            _1354 = fast::normalize(_1346);
                                        }
                                        else
                                        {
                                            float _1305 = 1.0 / _1294;
                                            float _1306 = 1.0 / _1295;
                                            _1351 = _1306;
                                            _1352 = _1305;
                                            _1353 = _1281 * sqrt(_1306);
                                            _1354 = _1280 * sqrt(_1305);
                                        }
                                        float3 _1355 = cross(_1354, _1353);
                                        float3 _1361;
                                        if (dot(_1279, _1355) < 0.0)
                                        {
                                            _1361 = _1355 * (-1.0);
                                        }
                                        else
                                        {
                                            _1361 = _1355;
                                        }
                                        float _1362 = dot(_1361, _1279);
                                        float _1364 = dot(_1354, _1279) / _1362;
                                        float _1366 = dot(_1353, _1279) / _1362;
                                        float _1367 = _1362 * _1362;
                                        float _1368 = _1352 * _1367;
                                        float _1369 = _1351 * _1367;
                                        float _1370 = _1368 * _1369;
                                        float _1372 = 1.0 + (_1364 * _1364);
                                        float _1373 = _1366 * _1366;
                                        float4 _1383 = float4(_1370, ((_1370 * (_1372 + _1373)) - _1368) - _1369, (1.0 - (_1368 * _1372)) - (_1369 * (1.0 + _1373)), 1.0);
                                        float2 _1385 = _1383.yz * float2(0.3333333432674407958984375);
                                        float _1387 = _1385.y;
                                        float _1388 = _1385.x;
                                        float _1389 = -_1387;
                                        float _1391 = (_1389 * _1387) + _1388;
                                        float _1392 = -_1388;
                                        float _1394 = (_1392 * _1387) + _1370;
                                        float _1397 = dot(float2(_1387, _1392), float4(_1383.x, _1385.x, _1385.y, _1383.w).xy);
                                        float _1407 = sqrt(dot(float2(4.0 * _1391, -_1394), float3(_1391, _1394, _1397).zy));
                                        float _1410 = precise::atan2(_1407, -((((-2.0) * _1387) * _1391) + _1394)) * 0.3333333432674407958984375;
                                        float _1413 = 2.0 * sqrt(-_1391);
                                        float _1415 = _1413 * cos(_1410);
                                        float _1418 = _1413 * cos(_1410 + 2.0943334102630615234375);
                                        float _1423 = (((_1415 + _1418) > (2.0 * _1387)) ? _1415 : _1418) - _1387;
                                        float _1424 = -_1370;
                                        float _1426 = 2.0 * _1388;
                                        float _1432 = precise::atan2(_1370 * _1407, -((_1424 * _1394) + (_1426 * _1397))) * 0.3333333432674407958984375;
                                        float _1435 = 2.0 * sqrt(-_1397);
                                        float _1437 = _1435 * cos(_1432);
                                        float _1440 = _1435 * cos(_1432 + 2.0943334102630615234375);
                                        float _1444 = (((_1437 + _1440) < _1426) ? _1437 : _1440) + _1388;
                                        float _1447 = ((-_1423) * _1444) - _1424;
                                        float _1455 = _1424 / _1444;
                                        float _1456 = ((_1388 * _1447) - (_1387 * (_1423 * _1424))) / ((_1389 * _1447) + (_1388 * _1444));
                                        float3 _1457 = float3(_1455, _1456, _1423);
                                        float3 _1472;
                                        if ((_1455 < _1456) && (_1455 < _1423))
                                        {
                                            _1472 = _1457.yxz;
                                        }
                                        else
                                        {
                                            float3 _1470;
                                            if ((_1423 < _1455) && (_1423 < _1456))
                                            {
                                                _1470 = _1457.xzy;
                                            }
                                            else
                                            {
                                                _1470 = _1457;
                                            }
                                            _1472 = _1470;
                                        }
                                        float _1487 = -_1472.y;
                                        float _1489 = sqrt(_1487 / _1472.z);
                                        float _1491 = sqrt(_1487 / _1472.x);
                                        float _1499 = (_1489 * _1491) * rsqrt((1.0 + (_1489 * _1489)) * (1.0 + (_1491 * _1491)));
                                        _1513 = float3(_1499 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1368 * _1364) / (_1368 - _1472.y), (_1369 * _1366) / (_1369 - _1472.y), 1.0) * transpose(float3x3(_1354, _1353, _1361))).z * 0.5) + 0.5, _1499) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1514 = _1276;
                                    _1515 = _1513;
                                }
                                else
                                {
                                    _1514 = float3(0.0);
                                    _1515 = float3(0.0);
                                }
                                _1826 = _1514;
                                _1827 = _1515;
                            }
                            _1836 = _1826;
                            _1837 = _1827 * (((_300 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_731].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _346), 0.0, 1.0)) * _1007.x) + ((float3(1.0) - _300) * _1007.y));
                            break;
                        } while(false);
                        _1838 = _1836;
                        _1839 = _1837;
                    }
                    else
                    {
                        float3 _900 = fast::normalize(_375 + _755);
                        float3 _903 = float3(_894);
                        float3 _904 = float3(fast::clamp(dot(_375, _900), 0.0, 1.0));
                        float3 _908 = _394 + (((_904 * 2.0) * _904) * _380);
                        float _909 = _908.x;
                        float3 _910 = float3(1.0) - _903;
                        float _911 = _910.x;
                        float3 _922;
                        _922.x = (_903 * ((mix(1.0, _909, (((_911 * _911) * _911) * _911) * _911) * mix(1.0, _909, _412)) * _393)).x;
                        float _924 = fast::clamp(dot(_346, _900), 0.0, 1.0);
                        float _928 = (((_924 * _421) - _924) * _924) + 1.0;
                        _1838 = _922;
                        _1839 = (mix(_300, _450, float3(powr(1.0 - fast::clamp(dot(_755, _900), 0.0, 1.0), 5.0))) * ((_421 / (_928 * _928)) * (0.5 / ((_894 * _435) + (_387 * sqrt(((((-_894) * _421) + _894) * _894) + _421)))))) * _894;
                    }
                    _1845 = _707 + (_1839 * _887);
                    _1846 = _709 + (_887 * _1838.x);
                }
                else
                {
                    _1845 = _707;
                    _1846 = _709;
                }
                _708 = _1845;
                _710 = _1846;
            }
            else
            {
                _708 = _707;
                _710 = _709;
            }
            _705 = _704;
            _712 = _711;
            int _1849;
            uint _1851;
            uint _1852;
            int _1848 = _713;
            for (;;)
            {
                if (_712 < 8u)
                {
                    _1849 = int(spvFindLSB(_705 & uint((_1848 < 31) ? (~((1 << ((_1848 + 1) & 31)) - 1)) : 0)));
                    if (_1849 >= 0)
                    {
                        _714 = _1849;
                        break;
                    }
                    _1852 = _712 + 1u;
                    _1851 = Fwd_TileLightMask._m0[_1852 + _477];
                    _1848 = _1849;
                    _705 = _1851;
                    _712 = _1852;
                    continue;
                }
                else
                {
                    _714 = _1848;
                    break;
                }
            }
            _704 = _705;
            _707 = _708;
            _709 = _710;
            _711 = _712;
            _713 = _714;
            continue;
        }
        float3 _725 = ((_709 * ((_290 + (_290 * _333.z)) * fast::clamp(1.0 - dot(_300, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _707) + _206;
        float4 _726 = float4(_725.x, _725.y, _725.z, float4(0.0).w);
        _726.w = 1.0;
        _1871 = float4(_726.x, _726.y, _726.z, _726.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1871;
    return out;
}

