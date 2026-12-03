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

constant float3 _159 = {};
constant float3 _160 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> specularTex [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> detailTex [[texture(5)]], texture2d<float> smoothnessTex [[texture(6)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(7)]], texture2d<float> LTCTex_1 [[texture(8)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(9)]], texture2d_array<float> Fwd_SpotTexArray [[texture(10)]], texture2d<float> Fwd_RandomRotations [[texture(11)]], texture2d<float> diffuseTex [[texture(12)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(13)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1822;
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
            _1822 = float4(_201.x, _201.y, _201.z, float4(0.0).w);
            break;
        }
        if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
        {
            discard_fragment();
        }
        float4 _232 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _233 = float3(_232.y, _232.x, _159.z);
        float2 _234 = _232.yx;
        _233.z = sqrt(fast::clamp(1.0 + dot(_234, -_234), 0.0, 1.0));
        float4 _247 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _249 = PER_MATERIAL.MatSpecColor.w * _247.x;
        float4 _255 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _257 = PER_MATERIAL.MatDifColor.xyz * _255.xyz;
        float4 _263 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _265 = PER_MATERIAL.MatSpecColor.xyz * _263.xyz;
        float4 _279 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _284 = ((_279.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _287 = _233.xy + _284.xy;
        float _291 = _249 + (_249 * _284.w);
        float3 _297 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_287.x, _287.y, _233.z));
        float2 _302 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _307 = _302 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _310 = int(_307.x);
        int _311 = int(_307.y);
        int3 _313 = int4(_310, _311, 0, 0).xyz;
        float3 _324 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_313.xy), uint(_313.z), 0).x);
        float3 _326 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _328 = fast::clamp(dot(_297, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _330 = 1.0 - precise::min(_291, 1.0);
        float _331 = _330 * _330;
        float3 _333 = fast::normalize(_326 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _337 = abs(dot(_297, _326));
        float _338 = _337 + 9.9999997473787516355514526367188e-06;
        float3 _339 = float3(_328);
        float3 _341 = float3(fast::clamp(dot(_326, _333), 0.0, 1.0));
        float _344 = mix(1.0, 0.662251651287078857421875, _331);
        float3 _345 = float3(0.5 * _331);
        float3 _349 = _345 + (((_341 * 2.0) * _341) * _331);
        float _350 = _349.x;
        float3 _351 = float3(1.0) - _339;
        float _352 = _351.x;
        float3 _358 = float3(1.0) - precise::max(float3(_338), float3(0.100000001490116119384765625));
        float _359 = _358.x;
        float _363 = (((_359 * _359) * _359) * _359) * _359;
        float _369 = 1.0 - _291;
        float _370 = _369 * _369;
        float _371 = precise::max(_370, 0.001000000047497451305389404296875);
        float _372 = _371 * _371;
        float _374 = fast::clamp(dot(_297, _333), 0.0, 1.0);
        float _378 = (((_374 * _372) - _374) * _374) + 1.0;
        float _386 = sqrt((((((-9.9999997473787516355514526367188e-06) - _337) * _372) + _338) * _338) + _372);
        float3 _401 = float3(fast::clamp(dot(_265, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _415 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _417 = _415.x;
        uint _428 = ((uint(_302.y * float(_415.y)) * _417) + uint(_302.x * float(_417))) * 8u;
        float3 _429 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _430 = -_429;
        float _432 = 6.0 - (_291 * 6.0);
        float _434 = fast::clamp(dot(_430, _297), 0.0, 1.0);
        float4 _438 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_434, _291), level(0.0));
        float3 _441 = mix(_438.xxx, _438.yyy, _265);
        float4 _444 = Fwd_RandomRotations.read(uint2(uint2(_307)), 0u);
        float _445 = _444.w;
        float _447 = fast::clamp(1.0 - _445, 0.0, 1.0);
        float _450 = fast::clamp(1.0 - (_445 * 1.5), 0.0, 1.0);
        float _451 = _447 * _447;
        float _453 = precise::max(_450 * _450, 0.300000011920928955078125);
        float _458 = fast::clamp((powr(_434 + _453, _291) - 1.0) + _453, 0.0, 1.0);
        float3 _462;
        float3 _465;
        _462 = ((mix(_265, _401, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _333), 0.0, 1.0), 5.0))) * ((_372 / (_378 * _378)) * (0.5 / ((_328 * _386) + (_338 * sqrt(((((-_328) * _372) + _328) * _328) + _372)))))) * _328) * _324;
        _465 = _324 * (_339 * ((mix(1.0, _350, (((_352 * _352) * _352) * _352) * _352) * mix(1.0, _350, _363)) * _344)).x;
        float3 _463;
        float3 _466;
        float _468;
        int _470;
        uint _472;
        uint _474;
        int _477;
        float _467 = 0.0;
        int _469 = -1;
        uint _471 = Fwd_TileLightMask._m0[_428];
        uint _473 = 0u;
        for (;;)
        {
            _477 = _469;
            _472 = _471;
            _474 = _473;
            int _478;
            uint _480;
            uint _481;
            for (;;)
            {
                if (_474 < 8u)
                {
                    _478 = int(spvFindLSB(_472 & uint((_477 < 31) ? (~((1 << ((_477 + 1) & 31)) - 1)) : 0)));
                    if (_478 >= 0)
                    {
                        _470 = _478;
                        break;
                    }
                    _481 = _474 + 1u;
                    _480 = Fwd_TileLightMask._m0[_481 + _428];
                    _477 = _478;
                    _472 = _480;
                    _474 = _481;
                    continue;
                }
                else
                {
                    _470 = _477;
                    break;
                }
            }
            uint _502 = uint(_470) + (_474 * 32u);
            int _505 = int(Fwd_TiledLightsShadeInfo._m0[_502].lightType);
            if ((_470 < 0) || (_505 > 4))
            {
                break;
            }
            if (((_505 == 1) && (_467 < 1.0)) && true)
            {
                float3 _528 = Fwd_TiledLightsShadeInfo._m0[_502].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _532 = dot(Fwd_TiledLightsShadeInfo._m0[_502].projectorMatrix[0u].xyz, _528);
                float _536 = dot(Fwd_TiledLightsShadeInfo._m0[_502].projectorMatrix[1u].xyz, _528);
                float _540 = dot(Fwd_TiledLightsShadeInfo._m0[_502].projectorMatrix[2u].xyz, _528);
                float3 _541 = float3(_532, _536, _540);
                float3 _652;
                float3 _653;
                float _654;
                if (((abs(_532) < 1.0) && (abs(_536) < 1.0)) && (abs(_540) < 1.0))
                {
                    float3 _552 = _541 * _541;
                    float3 _553 = _552.yzx;
                    float3 _554 = _552.zxy;
                    float3 _567 = (_541 * sqrt((float3(1.0) - ((_553 + _554) * 0.5)) + ((_553 * _554) * 0.3333333432674407958984375))) * 1.0;
                    float _573 = fast::clamp(fast::clamp(1.0 + dot(_567, -_567), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_502].attenuationParams)[1], 0.0, 1.0);
                    float _589 = (1.0 - _467) * (((_573 * _573) * (3.0 - (2.0 * _573))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_502].attenuationParams)[0]);
                    float _591 = float(Fwd_TiledLightsShadeInfo._m0[_502].resIndex & 65535u);
                    float4 _595 = float4(_297, _591);
                    float3 _605 = Fwd_TiledLightsShadeInfo._m0[_502].color.xyz * _589;
                    float3 _616 = fast::normalize(reflect(_429, _297));
                    float3 _622 = select((_528 + Fwd_TiledLightsShadeInfo._m0[_502].shadowMatrix[0u].xyz) / _616, (_528 + Fwd_TiledLightsShadeInfo._m0[_502].shadowMatrix[1u].xyz) / _616, _616 > float3(0.0));
                    float4 _635 = float4((-_528) + (_616 * precise::min(precise::min(_622.x, _622.y), _622.z)), _591);
                    _652 = _462 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _635.xyz, uint(rint(_635.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_502].resIndex >> 24u) & 255u), _432))).xyz) * _441).xyz * _605) * _458) * Fwd_TiledLightsShadeInfo._m0[_502].color.w);
                    _653 = _465 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _595.xyz, uint(rint(_595.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_502].resIndex >> 16u) & 255u))).xyz).xyz * _605) * _451);
                    _654 = _467 + _589;
                }
                else
                {
                    _652 = _462;
                    _653 = _465;
                    _654 = _467;
                }
                _463 = _652;
                _466 = _653;
                _468 = _654;
            }
            else
            {
                _463 = _462;
                _466 = _465;
                _468 = _467;
            }
            _462 = _463;
            _465 = _466;
            _467 = _468;
            _469 = _470;
            _471 = _472;
            _473 = _474;
            continue;
        }
        float3 _658;
        float3 _660;
        _658 = _462;
        _660 = _465;
        uint _656;
        float3 _659;
        float3 _661;
        uint _663;
        int _665;
        uint _655 = _472;
        uint _662 = _474;
        int _664 = _470;
        for (;;)
        {
            if (_664 < 0)
            {
                break;
            }
            uint _682 = uint(_664) + (_662 * 32u);
            int _685 = int(Fwd_TiledLightsShadeInfo._m0[_682].lightType);
            float3 _696 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _697 = Fwd_TiledLightsShadeInfo._m0[_682].posRad.xyz - _696;
            float _700 = length(_697);
            if ((true && (_685 > 4)) && (_700 < Fwd_TiledLightsShadeInfo._m0[_682].posRad.w))
            {
                float3 _706 = fast::normalize(_697);
                float _715 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_682].posRad.w - _700) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_682].posRad.w), 0.0, 1.0);
                float _719 = 1.0 + (precise::max(_700 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_682].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_682].attenuationParams)[0]);
                float _722 = (_715 * _715) / (_719 * _719);
                float3 _723 = Fwd_TiledLightsShadeInfo._m0[_682].color.xyz * _722;
                float3 _820;
                bool _821;
                bool _822;
                if (_685 == 6)
                {
                    float3 _817;
                    bool _818;
                    bool _819;
                    if (_722 > 0.0)
                    {
                        float4 _781 = float4(_696, 1.0) * Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix;
                        float _782 = _781.w;
                        float2 _785 = _781.xy / float2(_782);
                        float _787 = _785.x;
                        float _788 = _785.y;
                        bool _794 = ((_782 < 0.0) || (precise::min(_787, _788) < 0.0)) || (precise::max(_787, _788) > 1.0);
                        float3 _811;
                        if (_794)
                        {
                            _811 = _723;
                        }
                        else
                        {
                            float3 _805 = float3(_787, _788, float(Fwd_TiledLightsShadeInfo._m0[_682].resIndex & 65535u));
                            _811 = _723 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _805.xy, uint(rint(_805.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_682].resIndex >> 16u) & 255u))).xxx;
                        }
                        _817 = _811;
                        _818 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_682].shadowParams)[0] > 0.0) ? true : false;
                        _819 = _794 ? true : false;
                    }
                    else
                    {
                        _817 = _723;
                        _818 = false;
                        _819 = false;
                    }
                    _820 = _817;
                    _821 = _818;
                    _822 = _819;
                }
                else
                {
                    bool _728 = _685 == 7;
                    bool _770;
                    if (_728)
                    {
                        float3 _731 = abs(_697);
                        float _732 = _731.x;
                        float _733 = _731.y;
                        float _735 = _731.z;
                        _770 = Fwd_TiledLightsShadeInfo._m0[_682].resIndex != uint((((int(_732 > _733) * int(_732 > _735)) * int(_697.x == _732)) + ((int(_732 <= _733) * int(_733 > _735)) * (2 + int(_697.y == _733)))) + ((int(_732 <= _735) * int(_733 <= _735)) * (4 + int(_697.z == _735))));
                    }
                    else
                    {
                        _770 = false;
                    }
                    _820 = _723;
                    _821 = _728 ? true : false;
                    _822 = _770;
                }
                float3 _1796;
                float3 _1797;
                if (!_822)
                {
                    float _837;
                    if (_821)
                    {
                        uint3 _832 = uint3(int3(_310, _311, int(Fwd_TiledLightsShadeInfo._m0[_682].shadowMaskIndex)));
                        _837 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_832.xy), uint(_832.z), 0u)).x;
                    }
                    else
                    {
                        _837 = 1.0;
                    }
                    float3 _838 = _820 * _837;
                    float _845 = fast::clamp(dot(_297, _706), 0.0, 1.0);
                    float3 _1789;
                    float3 _1790;
                    if (_685 == 8)
                    {
                        float _901 = float(Fwd_TiledLightsShadeInfo._m0[_682].resIndex & 65535u);
                        float3 _1787;
                        float3 _1788;
                        do
                        {
                            float3 _908 = float3(Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[0].z);
                            float3 _912 = float3(Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[1].z);
                            float3 _916 = float3(Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[2].z);
                            float3 _920 = float3(Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[3].z);
                            uint _922 = uint(Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[0].w);
                            bool _924 = Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[1].w != 0.0;
                            bool _926 = Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[2].w != 0.0;
                            float3 _936 = _908 - in.in_var_TEXCOORD3.xyz;
                            bool _938 = dot(_936, cross(_912 - _908, _920 - _908)) < 0.0;
                            bool _939 = !_924;
                            if (_938 && _939)
                            {
                                _1787 = float3(0.0);
                                _1788 = float3(0.0);
                                break;
                            }
                            float _945 = fast::clamp(dot(_297, _430), 0.0, 1.0);
                            float2 _950 = (float2(precise::max(_370, 0.0199999995529651641845703125), sqrt(1.0 - _945)) * 0.984375) + float2(0.0078125);
                            float4 _954 = LTCTex_1.sample(SampStateTrilinearClamp, _950, level(0.0));
                            float4 _958 = LTCTex_2.sample(SampStateTrilinearClamp, _950, level(0.0));
                            float3x3 _965 = float3x3(float3(_954.x, 0.0, _954.z), float3(0.0, 1.0, 0.0), float3(_954.y, 0.0, _954.w));
                            float3 _968 = fast::normalize(_430 - (_297 * _945));
                            float3 _969 = cross(_297, _968);
                            float3 _1777;
                            float3 _1778;
                            if (_922 == 1u)
                            {
                                float3x3 _1467 = float3x3(_968, _969, _297);
                                float3x3 _1468 = _1467 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1469 = _936 * _1468;
                                float3 _1470 = _912 - in.in_var_TEXCOORD3.xyz;
                                float3 _1471 = _1470 * _1468;
                                float3 _1472 = _916 - in.in_var_TEXCOORD3.xyz;
                                float3 _1474 = _920 - in.in_var_TEXCOORD3.xyz;
                                float3 _1475 = _1474 * _1468;
                                float3 _1518;
                                if (_926)
                                {
                                    float3 _1478 = _1471 - _1469;
                                    float3 _1479 = _1475 - _1469;
                                    float3 _1480 = cross(_1478, _1479);
                                    float _1481 = dot(_1480, _1480);
                                    float _1482 = dot(_1480, _1469);
                                    float3 _1486 = ((_1480 * _1482) / float3(_1481)) - _1469;
                                    float _1487 = dot(_1478, _1479);
                                    float _1489 = 1.0 / dot(_1478, _1478);
                                    float3 _1492 = _1479 - ((_1478 * _1487) * _1489);
                                    float _1495 = dot(_1492, _1486) / dot(_1492, _1492);
                                    float3 _1510 = float3(float2(0.125) + (float2((dot(_1478, _1486) * _1489) - ((_1487 * _1489) * _1495), _1495) * 0.75), _901);
                                    _1518 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1510.xy, uint(rint(_1510.z)), level(log(2048.0 * (abs(_1482) / powr(_1481, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1518 = float3(1.0);
                                }
                                float3 _1519 = fast::normalize(_1469);
                                float3 _1520 = fast::normalize(_1471);
                                float3 _1521 = fast::normalize(_1472 * _1468);
                                float3 _1522 = fast::normalize(_1475);
                                float _1523 = dot(_1519, _1520);
                                float _1524 = abs(_1523);
                                float _1532 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1524)) * _1524)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1524) * _1524));
                                float _1543 = dot(_1520, _1521);
                                float _1544 = abs(_1543);
                                float _1552 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1544)) * _1544)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1544) * _1544));
                                float _1564 = dot(_1521, _1522);
                                float _1565 = abs(_1564);
                                float _1573 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1565)) * _1565)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1565) * _1565));
                                float _1585 = dot(_1522, _1519);
                                float _1586 = abs(_1585);
                                float _1594 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1586)) * _1586)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1586) * _1586));
                                float3 _1605 = (((cross(_1519, _1520) * ((_1523 > 0.0) ? _1532 : ((0.5 * rsqrt(precise::max(1.0 - (_1523 * _1523), 1.0000000116860974230803549289703e-07))) - _1532))) + (cross(_1520, _1521) * ((_1543 > 0.0) ? _1552 : ((0.5 * rsqrt(precise::max(1.0 - (_1543 * _1543), 1.0000000116860974230803549289703e-07))) - _1552)))) + (cross(_1521, _1522) * ((_1564 > 0.0) ? _1573 : ((0.5 * rsqrt(precise::max(1.0 - (_1564 * _1564), 1.0000000116860974230803549289703e-07))) - _1573)))) + (cross(_1522, _1519) * ((_1585 > 0.0) ? _1594 : ((0.5 * rsqrt(precise::max(1.0 - (_1585 * _1585), 1.0000000116860974230803549289703e-07))) - _1594)));
                                float _1606 = length(_1605);
                                float _1607 = _1605.z;
                                float3x3 _1624 = _1467 * _965;
                                float3 _1625 = _936 * _1624;
                                float3 _1626 = _1470 * _1624;
                                float3 _1628 = _1474 * _1624;
                                float3 _1671;
                                if (_926)
                                {
                                    float3 _1631 = _1626 - _1625;
                                    float3 _1632 = _1628 - _1625;
                                    float3 _1633 = cross(_1631, _1632);
                                    float _1634 = dot(_1633, _1633);
                                    float _1635 = dot(_1633, _1625);
                                    float3 _1639 = ((_1633 * _1635) / float3(_1634)) - _1625;
                                    float _1640 = dot(_1631, _1632);
                                    float _1642 = 1.0 / dot(_1631, _1631);
                                    float3 _1645 = _1632 - ((_1631 * _1640) * _1642);
                                    float _1648 = dot(_1645, _1639) / dot(_1645, _1645);
                                    float3 _1663 = float3(float2(0.125) + (float2((dot(_1631, _1639) * _1642) - ((_1640 * _1642) * _1648), _1648) * 0.75), _901);
                                    _1671 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1663.xy, uint(rint(_1663.z)), level(log(2048.0 * (abs(_1635) / powr(_1634, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1671 = float3(1.0);
                                }
                                float3 _1672 = fast::normalize(_1625);
                                float3 _1673 = fast::normalize(_1626);
                                float3 _1674 = fast::normalize(_1472 * _1624);
                                float3 _1675 = fast::normalize(_1628);
                                float _1676 = dot(_1672, _1673);
                                float _1677 = abs(_1676);
                                float _1685 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1677)) * _1677)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1677) * _1677));
                                float _1696 = dot(_1673, _1674);
                                float _1697 = abs(_1696);
                                float _1705 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1697)) * _1697)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1697) * _1697));
                                float _1717 = dot(_1674, _1675);
                                float _1718 = abs(_1717);
                                float _1726 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1718)) * _1718)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1718) * _1718));
                                float _1738 = dot(_1675, _1672);
                                float _1739 = abs(_1738);
                                float _1747 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1739)) * _1739)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1739) * _1739));
                                float3 _1758 = (((cross(_1672, _1673) * ((_1676 > 0.0) ? _1685 : ((0.5 * rsqrt(precise::max(1.0 - (_1676 * _1676), 1.0000000116860974230803549289703e-07))) - _1685))) + (cross(_1673, _1674) * ((_1696 > 0.0) ? _1705 : ((0.5 * rsqrt(precise::max(1.0 - (_1696 * _1696), 1.0000000116860974230803549289703e-07))) - _1705)))) + (cross(_1674, _1675) * ((_1717 > 0.0) ? _1726 : ((0.5 * rsqrt(precise::max(1.0 - (_1717 * _1717), 1.0000000116860974230803549289703e-07))) - _1726)))) + (cross(_1675, _1672) * ((_1738 > 0.0) ? _1747 : ((0.5 * rsqrt(precise::max(1.0 - (_1738 * _1738), 1.0000000116860974230803549289703e-07))) - _1747)));
                                float _1759 = length(_1758);
                                float _1760 = _1758.z;
                                _1777 = float3(_1606 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_938 ? (-_1607) : _1607) / _1606) * 0.5) + 0.5, _1606) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1518;
                                _1778 = float3(_1759 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_938 ? (-_1760) : _1760) / _1759) * 0.5) + 0.5, _1759) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1671;
                            }
                            else
                            {
                                float3 _1465;
                                float3 _1466;
                                if (_922 == 2u)
                                {
                                    float3 _988;
                                    float3 _990;
                                    float3 _992;
                                    float3 _1227;
                                    do
                                    {
                                        float3x3 _981 = float3x3(_968, _969, _297);
                                        float3 _982 = _936 * _981;
                                        float3 _984 = (_912 - in.in_var_TEXCOORD3.xyz) * _981;
                                        float3 _986 = (_916 - in.in_var_TEXCOORD3.xyz) * _981;
                                        _988 = (_982 + _986) * 0.5;
                                        _990 = (_984 - _986) * 0.5;
                                        _992 = (_984 - _982) * 0.5;
                                        float3 _993 = _988 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _994 = _990 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _995 = _992 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _997 = dot(cross(_994, _995), _993);
                                        bool _998 = _997 < 9.9999999747524270787835121154785e-07;
                                        if (_939 && _998)
                                        {
                                            _1227 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_924 && _998) && (_997 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1227 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1008 = dot(_994, _994);
                                        float _1009 = dot(_995, _995);
                                        float _1010 = dot(_994, _995);
                                        float _1012 = _1008 * _1009;
                                        float _1065;
                                        float _1066;
                                        float3 _1067;
                                        float3 _1068;
                                        if ((abs(_1010) / sqrt(_1012)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1025 = _1008 + _1009;
                                            float _1030 = 2.0 * sqrt(((-_1010) * _1010) + _1012);
                                            float _1033 = 0.5 * sqrt(_1025 - _1030);
                                            float _1036 = 0.5 * sqrt(_1025 + _1030);
                                            float _1037 = _1033 + _1036;
                                            float _1038 = _1033 - _1036;
                                            float _1039 = _1037 * _1037;
                                            float _1040 = _1038 * _1038;
                                            float3 _1059;
                                            float3 _1060;
                                            if (_1008 > _1009)
                                            {
                                                float3 _1052 = _994 * _1010;
                                                _1059 = _1052 + (_995 * (_1040 - _1008));
                                                _1060 = _1052 + (_995 * (_1039 - _1008));
                                            }
                                            else
                                            {
                                                float3 _1045 = _995 * _1010;
                                                _1059 = _1045 + (_994 * (_1040 - _1009));
                                                _1060 = _1045 + (_994 * (_1039 - _1009));
                                            }
                                            _1065 = 1.0 / _1040;
                                            _1066 = 1.0 / _1039;
                                            _1067 = fast::normalize(_1059);
                                            _1068 = fast::normalize(_1060);
                                        }
                                        else
                                        {
                                            float _1019 = 1.0 / _1008;
                                            float _1020 = 1.0 / _1009;
                                            _1065 = _1020;
                                            _1066 = _1019;
                                            _1067 = _995 * sqrt(_1020);
                                            _1068 = _994 * sqrt(_1019);
                                        }
                                        float3 _1069 = cross(_1068, _1067);
                                        float3 _1075;
                                        if (dot(_993, _1069) < 0.0)
                                        {
                                            _1075 = _1069 * (-1.0);
                                        }
                                        else
                                        {
                                            _1075 = _1069;
                                        }
                                        float _1076 = dot(_1075, _993);
                                        float _1078 = dot(_1068, _993) / _1076;
                                        float _1080 = dot(_1067, _993) / _1076;
                                        float _1081 = _1076 * _1076;
                                        float _1082 = _1066 * _1081;
                                        float _1083 = _1065 * _1081;
                                        float _1084 = _1082 * _1083;
                                        float _1086 = 1.0 + (_1078 * _1078);
                                        float _1087 = _1080 * _1080;
                                        float4 _1097 = float4(_1084, ((_1084 * (_1086 + _1087)) - _1082) - _1083, (1.0 - (_1082 * _1086)) - (_1083 * (1.0 + _1087)), 1.0);
                                        float2 _1099 = _1097.yz * float2(0.3333333432674407958984375);
                                        float _1101 = _1099.y;
                                        float _1102 = _1099.x;
                                        float _1103 = -_1101;
                                        float _1105 = (_1103 * _1101) + _1102;
                                        float _1106 = -_1102;
                                        float _1108 = (_1106 * _1101) + _1084;
                                        float _1111 = dot(float2(_1101, _1106), float4(_1097.x, _1099.x, _1099.y, _1097.w).xy);
                                        float _1121 = sqrt(dot(float2(4.0 * _1105, -_1108), float3(_1105, _1108, _1111).zy));
                                        float _1124 = precise::atan2(_1121, -((((-2.0) * _1101) * _1105) + _1108)) * 0.3333333432674407958984375;
                                        float _1127 = 2.0 * sqrt(-_1105);
                                        float _1129 = _1127 * cos(_1124);
                                        float _1132 = _1127 * cos(_1124 + 2.0943334102630615234375);
                                        float _1137 = (((_1129 + _1132) > (2.0 * _1101)) ? _1129 : _1132) - _1101;
                                        float _1138 = -_1084;
                                        float _1140 = 2.0 * _1102;
                                        float _1146 = precise::atan2(_1084 * _1121, -((_1138 * _1108) + (_1140 * _1111))) * 0.3333333432674407958984375;
                                        float _1149 = 2.0 * sqrt(-_1111);
                                        float _1151 = _1149 * cos(_1146);
                                        float _1154 = _1149 * cos(_1146 + 2.0943334102630615234375);
                                        float _1158 = (((_1151 + _1154) < _1140) ? _1151 : _1154) + _1102;
                                        float _1161 = ((-_1137) * _1158) - _1138;
                                        float _1169 = _1138 / _1158;
                                        float _1170 = ((_1102 * _1161) - (_1101 * (_1137 * _1138))) / ((_1103 * _1161) + (_1102 * _1158));
                                        float3 _1171 = float3(_1169, _1170, _1137);
                                        float3 _1186;
                                        if ((_1169 < _1170) && (_1169 < _1137))
                                        {
                                            _1186 = _1171.yxz;
                                        }
                                        else
                                        {
                                            float3 _1184;
                                            if ((_1137 < _1169) && (_1137 < _1170))
                                            {
                                                _1184 = _1171.xzy;
                                            }
                                            else
                                            {
                                                _1184 = _1171;
                                            }
                                            _1186 = _1184;
                                        }
                                        float _1201 = -_1186.y;
                                        float _1203 = sqrt(_1201 / _1186.z);
                                        float _1205 = sqrt(_1201 / _1186.x);
                                        float _1213 = (_1203 * _1205) * rsqrt((1.0 + (_1203 * _1203)) * (1.0 + (_1205 * _1205)));
                                        _1227 = float3(_1213 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1082 * _1078) / (_1082 - _1186.y), (_1083 * _1080) / (_1083 - _1186.y), 1.0) * transpose(float3x3(_1068, _1067, _1075))).z * 0.5) + 0.5, _1213) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1464;
                                    do
                                    {
                                        float3 _1230 = _988 * _965;
                                        float3 _1231 = _990 * _965;
                                        float3 _1232 = _992 * _965;
                                        float _1234 = dot(cross(_1231, _1232), _1230);
                                        bool _1235 = _1234 < 9.9999999747524270787835121154785e-07;
                                        if (_939 && _1235)
                                        {
                                            _1464 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_924 && _1235) && (_1234 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1464 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1245 = dot(_1231, _1231);
                                        float _1246 = dot(_1232, _1232);
                                        float _1247 = dot(_1231, _1232);
                                        float _1249 = _1245 * _1246;
                                        float _1302;
                                        float _1303;
                                        float3 _1304;
                                        float3 _1305;
                                        if ((abs(_1247) / sqrt(_1249)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1262 = _1245 + _1246;
                                            float _1267 = 2.0 * sqrt(((-_1247) * _1247) + _1249);
                                            float _1270 = 0.5 * sqrt(_1262 - _1267);
                                            float _1273 = 0.5 * sqrt(_1262 + _1267);
                                            float _1274 = _1270 + _1273;
                                            float _1275 = _1270 - _1273;
                                            float _1276 = _1274 * _1274;
                                            float _1277 = _1275 * _1275;
                                            float3 _1296;
                                            float3 _1297;
                                            if (_1245 > _1246)
                                            {
                                                float3 _1289 = _1231 * _1247;
                                                _1296 = _1289 + (_1232 * (_1277 - _1245));
                                                _1297 = _1289 + (_1232 * (_1276 - _1245));
                                            }
                                            else
                                            {
                                                float3 _1282 = _1232 * _1247;
                                                _1296 = _1282 + (_1231 * (_1277 - _1246));
                                                _1297 = _1282 + (_1231 * (_1276 - _1246));
                                            }
                                            _1302 = 1.0 / _1277;
                                            _1303 = 1.0 / _1276;
                                            _1304 = fast::normalize(_1296);
                                            _1305 = fast::normalize(_1297);
                                        }
                                        else
                                        {
                                            float _1256 = 1.0 / _1245;
                                            float _1257 = 1.0 / _1246;
                                            _1302 = _1257;
                                            _1303 = _1256;
                                            _1304 = _1232 * sqrt(_1257);
                                            _1305 = _1231 * sqrt(_1256);
                                        }
                                        float3 _1306 = cross(_1305, _1304);
                                        float3 _1312;
                                        if (dot(_1230, _1306) < 0.0)
                                        {
                                            _1312 = _1306 * (-1.0);
                                        }
                                        else
                                        {
                                            _1312 = _1306;
                                        }
                                        float _1313 = dot(_1312, _1230);
                                        float _1315 = dot(_1305, _1230) / _1313;
                                        float _1317 = dot(_1304, _1230) / _1313;
                                        float _1318 = _1313 * _1313;
                                        float _1319 = _1303 * _1318;
                                        float _1320 = _1302 * _1318;
                                        float _1321 = _1319 * _1320;
                                        float _1323 = 1.0 + (_1315 * _1315);
                                        float _1324 = _1317 * _1317;
                                        float4 _1334 = float4(_1321, ((_1321 * (_1323 + _1324)) - _1319) - _1320, (1.0 - (_1319 * _1323)) - (_1320 * (1.0 + _1324)), 1.0);
                                        float2 _1336 = _1334.yz * float2(0.3333333432674407958984375);
                                        float _1338 = _1336.y;
                                        float _1339 = _1336.x;
                                        float _1340 = -_1338;
                                        float _1342 = (_1340 * _1338) + _1339;
                                        float _1343 = -_1339;
                                        float _1345 = (_1343 * _1338) + _1321;
                                        float _1348 = dot(float2(_1338, _1343), float4(_1334.x, _1336.x, _1336.y, _1334.w).xy);
                                        float _1358 = sqrt(dot(float2(4.0 * _1342, -_1345), float3(_1342, _1345, _1348).zy));
                                        float _1361 = precise::atan2(_1358, -((((-2.0) * _1338) * _1342) + _1345)) * 0.3333333432674407958984375;
                                        float _1364 = 2.0 * sqrt(-_1342);
                                        float _1366 = _1364 * cos(_1361);
                                        float _1369 = _1364 * cos(_1361 + 2.0943334102630615234375);
                                        float _1374 = (((_1366 + _1369) > (2.0 * _1338)) ? _1366 : _1369) - _1338;
                                        float _1375 = -_1321;
                                        float _1377 = 2.0 * _1339;
                                        float _1383 = precise::atan2(_1321 * _1358, -((_1375 * _1345) + (_1377 * _1348))) * 0.3333333432674407958984375;
                                        float _1386 = 2.0 * sqrt(-_1348);
                                        float _1388 = _1386 * cos(_1383);
                                        float _1391 = _1386 * cos(_1383 + 2.0943334102630615234375);
                                        float _1395 = (((_1388 + _1391) < _1377) ? _1388 : _1391) + _1339;
                                        float _1398 = ((-_1374) * _1395) - _1375;
                                        float _1406 = _1375 / _1395;
                                        float _1407 = ((_1339 * _1398) - (_1338 * (_1374 * _1375))) / ((_1340 * _1398) + (_1339 * _1395));
                                        float3 _1408 = float3(_1406, _1407, _1374);
                                        float3 _1423;
                                        if ((_1406 < _1407) && (_1406 < _1374))
                                        {
                                            _1423 = _1408.yxz;
                                        }
                                        else
                                        {
                                            float3 _1421;
                                            if ((_1374 < _1406) && (_1374 < _1407))
                                            {
                                                _1421 = _1408.xzy;
                                            }
                                            else
                                            {
                                                _1421 = _1408;
                                            }
                                            _1423 = _1421;
                                        }
                                        float _1438 = -_1423.y;
                                        float _1440 = sqrt(_1438 / _1423.z);
                                        float _1442 = sqrt(_1438 / _1423.x);
                                        float _1450 = (_1440 * _1442) * rsqrt((1.0 + (_1440 * _1440)) * (1.0 + (_1442 * _1442)));
                                        _1464 = float3(_1450 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1319 * _1315) / (_1319 - _1423.y), (_1320 * _1317) / (_1320 - _1423.y), 1.0) * transpose(float3x3(_1305, _1304, _1312))).z * 0.5) + 0.5, _1450) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1465 = _1227;
                                    _1466 = _1464;
                                }
                                else
                                {
                                    _1465 = float3(0.0);
                                    _1466 = float3(0.0);
                                }
                                _1777 = _1465;
                                _1778 = _1466;
                            }
                            _1787 = _1777;
                            _1788 = _1778 * (((_265 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_682].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _297), 0.0, 1.0)) * _958.x) + ((float3(1.0) - _265) * _958.y));
                            break;
                        } while(false);
                        _1789 = _1787;
                        _1790 = _1788;
                    }
                    else
                    {
                        float3 _851 = fast::normalize(_326 + _706);
                        float3 _854 = float3(_845);
                        float3 _855 = float3(fast::clamp(dot(_326, _851), 0.0, 1.0));
                        float3 _859 = _345 + (((_855 * 2.0) * _855) * _331);
                        float _860 = _859.x;
                        float3 _861 = float3(1.0) - _854;
                        float _862 = _861.x;
                        float3 _873;
                        _873.x = (_854 * ((mix(1.0, _860, (((_862 * _862) * _862) * _862) * _862) * mix(1.0, _860, _363)) * _344)).x;
                        float _875 = fast::clamp(dot(_297, _851), 0.0, 1.0);
                        float _879 = (((_875 * _372) - _875) * _875) + 1.0;
                        _1789 = _873;
                        _1790 = (mix(_265, _401, float3(powr(1.0 - fast::clamp(dot(_706, _851), 0.0, 1.0), 5.0))) * ((_372 / (_879 * _879)) * (0.5 / ((_845 * _386) + (_338 * sqrt(((((-_845) * _372) + _845) * _845) + _372)))))) * _845;
                    }
                    _1796 = _658 + (_1790 * _838);
                    _1797 = _660 + (_838 * _1789.x);
                }
                else
                {
                    _1796 = _658;
                    _1797 = _660;
                }
                _659 = _1796;
                _661 = _1797;
            }
            else
            {
                _659 = _658;
                _661 = _660;
            }
            _656 = _655;
            _663 = _662;
            int _1800;
            uint _1802;
            uint _1803;
            int _1799 = _664;
            for (;;)
            {
                if (_663 < 8u)
                {
                    _1800 = int(spvFindLSB(_656 & uint((_1799 < 31) ? (~((1 << ((_1799 + 1) & 31)) - 1)) : 0)));
                    if (_1800 >= 0)
                    {
                        _665 = _1800;
                        break;
                    }
                    _1803 = _663 + 1u;
                    _1802 = Fwd_TileLightMask._m0[_1803 + _428];
                    _1799 = _1800;
                    _656 = _1802;
                    _663 = _1803;
                    continue;
                }
                else
                {
                    _665 = _1799;
                    break;
                }
            }
            _655 = _656;
            _658 = _659;
            _660 = _661;
            _662 = _663;
            _664 = _665;
            continue;
        }
        float3 _676 = ((_660 * ((_257 + (_257 * _284.z)) * fast::clamp(1.0 - dot(_265, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _658) + _201;
        float4 _677 = float4(_676.x, _676.y, _676.z, float4(0.0).w);
        _677.w = 1.0;
        _1822 = float4(_677.x, _677.y, _677.z, _677.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1822;
    return out;
}

