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

constant float3 _163 = {};
constant float3 _164 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> LTCTex_2 [[texture(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> detailTex [[texture(5)]], texture2d<float> Bump2Tex [[texture(6)]], texture2d<float> smoothnessTex [[texture(7)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(8)]], texture2d<float> BlendTex [[texture(9)]], texture2d<float> LTCTex_1 [[texture(10)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(11)]], texture2d_array<float> Fwd_SpotTexArray [[texture(12)]], texture2d<float> smoothness2Tex [[texture(13)]], texture2d<float> Fwd_RandomRotations [[texture(14)]], texture2d<float> diffuseTex [[texture(15)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(16)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1867;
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
            _1867 = float4(_206.x, _206.y, _206.z, float4(0.0).w);
            break;
        }
        float4 _225 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _226 = float3(_225.y, _225.x, _163.z);
        float2 _227 = _225.yx;
        _226.z = sqrt(fast::clamp(1.0 + dot(_227, -_227), 0.0, 1.0));
        float4 _240 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float4 _248 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _265 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
        float _271 = fast::clamp(powr((in.in_var_COLOR0.w * _265.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
        float2 _275 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float4 _278 = Diffuse2Tex.sample(ssMaterialAnisoHigh, _275);
        float3 _283 = float3(_271);
        float4 _288 = smoothness2Tex.sample(ssMaterialTrilinear, _275);
        float _290 = mix(PER_MATERIAL.MatSpecColor.w * _240.x, _288.x, _271);
        float3 _294 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _283);
        float4 _298 = Bump2Tex.sample(ssMaterialAnisoHigh, _275);
        float3 _299 = float3(_298.y, _298.x, _163.z);
        float2 _300 = _298.yx;
        _299.z = sqrt(fast::clamp(1.0 + dot(_300, -_300), 0.0, 1.0));
        float3 _307 = mix(_226, _299, _283);
        float3 _309 = mix(PER_MATERIAL.MatDifColor.xyz * _248.xyz, float3(_278.xyz), _283) * in.in_var_COLOR0.xyz;
        float4 _324 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _329 = ((_324.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _332 = _307.xy + _329.xy;
        float _336 = _290 + (_290 * _329.w);
        float3 _342 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_332.x, _332.y, _307.z));
        float2 _347 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _352 = _347 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _355 = int(_352.x);
        int _356 = int(_352.y);
        int3 _358 = int4(_355, _356, 0, 0).xyz;
        float3 _369 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_358.xy), uint(_358.z), 0).x);
        float3 _371 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _373 = fast::clamp(dot(_342, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _375 = 1.0 - precise::min(_336, 1.0);
        float _376 = _375 * _375;
        float3 _378 = fast::normalize(_371 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _382 = abs(dot(_342, _371));
        float _383 = _382 + 9.9999997473787516355514526367188e-06;
        float3 _384 = float3(_373);
        float3 _386 = float3(fast::clamp(dot(_371, _378), 0.0, 1.0));
        float _389 = mix(1.0, 0.662251651287078857421875, _376);
        float3 _390 = float3(0.5 * _376);
        float3 _394 = _390 + (((_386 * 2.0) * _386) * _376);
        float _395 = _394.x;
        float3 _396 = float3(1.0) - _384;
        float _397 = _396.x;
        float3 _403 = float3(1.0) - precise::max(float3(_383), float3(0.100000001490116119384765625));
        float _404 = _403.x;
        float _408 = (((_404 * _404) * _404) * _404) * _404;
        float _414 = 1.0 - _336;
        float _415 = _414 * _414;
        float _416 = precise::max(_415, 0.001000000047497451305389404296875);
        float _417 = _416 * _416;
        float _419 = fast::clamp(dot(_342, _378), 0.0, 1.0);
        float _423 = (((_419 * _417) - _419) * _419) + 1.0;
        float _431 = sqrt((((((-9.9999997473787516355514526367188e-06) - _382) * _417) + _383) * _383) + _417);
        float3 _446 = float3(fast::clamp(dot(_294, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _460 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _462 = _460.x;
        uint _473 = ((uint(_347.y * float(_460.y)) * _462) + uint(_347.x * float(_462))) * 8u;
        float3 _474 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _475 = -_474;
        float _477 = 6.0 - (_336 * 6.0);
        float _479 = fast::clamp(dot(_475, _342), 0.0, 1.0);
        float4 _483 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_479, _336), level(0.0));
        float3 _486 = mix(_483.xxx, _483.yyy, _294);
        float4 _489 = Fwd_RandomRotations.read(uint2(uint2(_352)), 0u);
        float _490 = _489.w;
        float _492 = fast::clamp(1.0 - _490, 0.0, 1.0);
        float _495 = fast::clamp(1.0 - (_490 * 1.5), 0.0, 1.0);
        float _496 = _492 * _492;
        float _498 = precise::max(_495 * _495, 0.300000011920928955078125);
        float _503 = fast::clamp((powr(_479 + _498, _336) - 1.0) + _498, 0.0, 1.0);
        float3 _507;
        float3 _510;
        _507 = ((mix(_294, _446, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _378), 0.0, 1.0), 5.0))) * ((_417 / (_423 * _423)) * (0.5 / ((_373 * _431) + (_383 * sqrt(((((-_373) * _417) + _373) * _373) + _417)))))) * _373) * _369;
        _510 = _369 * (_384 * ((mix(1.0, _395, (((_397 * _397) * _397) * _397) * _397) * mix(1.0, _395, _408)) * _389)).x;
        float3 _508;
        float3 _511;
        float _513;
        int _515;
        uint _517;
        uint _519;
        int _522;
        float _512 = 0.0;
        int _514 = -1;
        uint _516 = Fwd_TileLightMask._m0[_473];
        uint _518 = 0u;
        for (;;)
        {
            _522 = _514;
            _517 = _516;
            _519 = _518;
            int _523;
            uint _525;
            uint _526;
            for (;;)
            {
                if (_519 < 8u)
                {
                    _523 = int(spvFindLSB(_517 & uint((_522 < 31) ? (~((1 << ((_522 + 1) & 31)) - 1)) : 0)));
                    if (_523 >= 0)
                    {
                        _515 = _523;
                        break;
                    }
                    _526 = _519 + 1u;
                    _525 = Fwd_TileLightMask._m0[_526 + _473];
                    _522 = _523;
                    _517 = _525;
                    _519 = _526;
                    continue;
                }
                else
                {
                    _515 = _522;
                    break;
                }
            }
            uint _547 = uint(_515) + (_519 * 32u);
            int _550 = int(Fwd_TiledLightsShadeInfo._m0[_547].lightType);
            if ((_515 < 0) || (_550 > 4))
            {
                break;
            }
            if (((_550 == 1) && (_512 < 1.0)) && true)
            {
                float3 _573 = Fwd_TiledLightsShadeInfo._m0[_547].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _577 = dot(Fwd_TiledLightsShadeInfo._m0[_547].projectorMatrix[0u].xyz, _573);
                float _581 = dot(Fwd_TiledLightsShadeInfo._m0[_547].projectorMatrix[1u].xyz, _573);
                float _585 = dot(Fwd_TiledLightsShadeInfo._m0[_547].projectorMatrix[2u].xyz, _573);
                float3 _586 = float3(_577, _581, _585);
                float3 _697;
                float3 _698;
                float _699;
                if (((abs(_577) < 1.0) && (abs(_581) < 1.0)) && (abs(_585) < 1.0))
                {
                    float3 _597 = _586 * _586;
                    float3 _598 = _597.yzx;
                    float3 _599 = _597.zxy;
                    float3 _612 = (_586 * sqrt((float3(1.0) - ((_598 + _599) * 0.5)) + ((_598 * _599) * 0.3333333432674407958984375))) * 1.0;
                    float _618 = fast::clamp(fast::clamp(1.0 + dot(_612, -_612), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_547].attenuationParams)[1], 0.0, 1.0);
                    float _634 = (1.0 - _512) * (((_618 * _618) * (3.0 - (2.0 * _618))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_547].attenuationParams)[0]);
                    float _636 = float(Fwd_TiledLightsShadeInfo._m0[_547].resIndex & 65535u);
                    float4 _640 = float4(_342, _636);
                    float3 _650 = Fwd_TiledLightsShadeInfo._m0[_547].color.xyz * _634;
                    float3 _661 = fast::normalize(reflect(_474, _342));
                    float3 _667 = select((_573 + Fwd_TiledLightsShadeInfo._m0[_547].shadowMatrix[0u].xyz) / _661, (_573 + Fwd_TiledLightsShadeInfo._m0[_547].shadowMatrix[1u].xyz) / _661, _661 > float3(0.0));
                    float4 _680 = float4((-_573) + (_661 * precise::min(precise::min(_667.x, _667.y), _667.z)), _636);
                    float4 _684 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _680.xyz, uint(rint(_680.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_547].resIndex >> 24u) & 255u), _477)));
                    _697 = _507 + ((((float3(_684.xyz) * _486).xyz * _650) * _503) * Fwd_TiledLightsShadeInfo._m0[_547].color.w);
                    _698 = _510 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _640.xyz, uint(rint(_640.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_547].resIndex >> 16u) & 255u))).xyz).xyz * _650) * _496);
                    _699 = _512 + _634;
                }
                else
                {
                    _697 = _507;
                    _698 = _510;
                    _699 = _512;
                }
                _508 = _697;
                _511 = _698;
                _513 = _699;
            }
            else
            {
                _508 = _507;
                _511 = _510;
                _513 = _512;
            }
            _507 = _508;
            _510 = _511;
            _512 = _513;
            _514 = _515;
            _516 = _517;
            _518 = _519;
            continue;
        }
        float3 _703;
        float3 _705;
        _703 = _507;
        _705 = _510;
        uint _701;
        float3 _704;
        float3 _706;
        uint _708;
        int _710;
        uint _700 = _517;
        uint _707 = _519;
        int _709 = _515;
        for (;;)
        {
            if (_709 < 0)
            {
                break;
            }
            uint _727 = uint(_709) + (_707 * 32u);
            int _730 = int(Fwd_TiledLightsShadeInfo._m0[_727].lightType);
            float3 _741 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _742 = Fwd_TiledLightsShadeInfo._m0[_727].posRad.xyz - _741;
            float _745 = length(_742);
            if ((true && (_730 > 4)) && (_745 < Fwd_TiledLightsShadeInfo._m0[_727].posRad.w))
            {
                float3 _751 = fast::normalize(_742);
                float _760 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_727].posRad.w - _745) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_727].posRad.w), 0.0, 1.0);
                float _764 = 1.0 + (precise::max(_745 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_727].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_727].attenuationParams)[0]);
                float _767 = (_760 * _760) / (_764 * _764);
                float3 _768 = Fwd_TiledLightsShadeInfo._m0[_727].color.xyz * _767;
                float3 _865;
                bool _866;
                bool _867;
                if (_730 == 6)
                {
                    float3 _862;
                    bool _863;
                    bool _864;
                    if (_767 > 0.0)
                    {
                        float4 _826 = float4(_741, 1.0) * Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix;
                        float _827 = _826.w;
                        float2 _830 = _826.xy / float2(_827);
                        float _832 = _830.x;
                        float _833 = _830.y;
                        bool _839 = ((_827 < 0.0) || (precise::min(_832, _833) < 0.0)) || (precise::max(_832, _833) > 1.0);
                        float3 _856;
                        if (_839)
                        {
                            _856 = _768;
                        }
                        else
                        {
                            float3 _850 = float3(_832, _833, float(Fwd_TiledLightsShadeInfo._m0[_727].resIndex & 65535u));
                            _856 = _768 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _850.xy, uint(rint(_850.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_727].resIndex >> 16u) & 255u))).xxx;
                        }
                        _862 = _856;
                        _863 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_727].shadowParams)[0] > 0.0) ? true : false;
                        _864 = _839 ? true : false;
                    }
                    else
                    {
                        _862 = _768;
                        _863 = false;
                        _864 = false;
                    }
                    _865 = _862;
                    _866 = _863;
                    _867 = _864;
                }
                else
                {
                    bool _773 = _730 == 7;
                    bool _815;
                    if (_773)
                    {
                        float3 _776 = abs(_742);
                        float _777 = _776.x;
                        float _778 = _776.y;
                        float _780 = _776.z;
                        _815 = Fwd_TiledLightsShadeInfo._m0[_727].resIndex != uint((((int(_777 > _778) * int(_777 > _780)) * int(_742.x == _777)) + ((int(_777 <= _778) * int(_778 > _780)) * (2 + int(_742.y == _778)))) + ((int(_777 <= _780) * int(_778 <= _780)) * (4 + int(_742.z == _780))));
                    }
                    else
                    {
                        _815 = false;
                    }
                    _865 = _768;
                    _866 = _773 ? true : false;
                    _867 = _815;
                }
                float3 _1841;
                float3 _1842;
                if (!_867)
                {
                    float _882;
                    if (_866)
                    {
                        uint3 _877 = uint3(int3(_355, _356, int(Fwd_TiledLightsShadeInfo._m0[_727].shadowMaskIndex)));
                        _882 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_877.xy), uint(_877.z), 0u)).x;
                    }
                    else
                    {
                        _882 = 1.0;
                    }
                    float3 _883 = _865 * _882;
                    float _890 = fast::clamp(dot(_342, _751), 0.0, 1.0);
                    float3 _1834;
                    float3 _1835;
                    if (_730 == 8)
                    {
                        float _946 = float(Fwd_TiledLightsShadeInfo._m0[_727].resIndex & 65535u);
                        float3 _1832;
                        float3 _1833;
                        do
                        {
                            float3 _953 = float3(Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[0].z);
                            float3 _957 = float3(Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[1].z);
                            float3 _961 = float3(Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[2].z);
                            float3 _965 = float3(Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[3].z);
                            uint _967 = uint(Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[0].w);
                            bool _969 = Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[1].w != 0.0;
                            bool _971 = Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[2].w != 0.0;
                            float3 _981 = _953 - in.in_var_TEXCOORD3.xyz;
                            bool _983 = dot(_981, cross(_957 - _953, _965 - _953)) < 0.0;
                            bool _984 = !_969;
                            if (_983 && _984)
                            {
                                _1832 = float3(0.0);
                                _1833 = float3(0.0);
                                break;
                            }
                            float _990 = fast::clamp(dot(_342, _475), 0.0, 1.0);
                            float2 _995 = (float2(precise::max(_415, 0.0199999995529651641845703125), sqrt(1.0 - _990)) * 0.984375) + float2(0.0078125);
                            float4 _999 = LTCTex_1.sample(SampStateTrilinearClamp, _995, level(0.0));
                            float4 _1003 = LTCTex_2.sample(SampStateTrilinearClamp, _995, level(0.0));
                            float3x3 _1010 = float3x3(float3(_999.x, 0.0, _999.z), float3(0.0, 1.0, 0.0), float3(_999.y, 0.0, _999.w));
                            float3 _1013 = fast::normalize(_475 - (_342 * _990));
                            float3 _1014 = cross(_342, _1013);
                            float3 _1822;
                            float3 _1823;
                            if (_967 == 1u)
                            {
                                float3x3 _1512 = float3x3(_1013, _1014, _342);
                                float3x3 _1513 = _1512 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1514 = _981 * _1513;
                                float3 _1515 = _957 - in.in_var_TEXCOORD3.xyz;
                                float3 _1516 = _1515 * _1513;
                                float3 _1517 = _961 - in.in_var_TEXCOORD3.xyz;
                                float3 _1519 = _965 - in.in_var_TEXCOORD3.xyz;
                                float3 _1520 = _1519 * _1513;
                                float3 _1563;
                                if (_971)
                                {
                                    float3 _1523 = _1516 - _1514;
                                    float3 _1524 = _1520 - _1514;
                                    float3 _1525 = cross(_1523, _1524);
                                    float _1526 = dot(_1525, _1525);
                                    float _1527 = dot(_1525, _1514);
                                    float3 _1531 = ((_1525 * _1527) / float3(_1526)) - _1514;
                                    float _1532 = dot(_1523, _1524);
                                    float _1534 = 1.0 / dot(_1523, _1523);
                                    float3 _1537 = _1524 - ((_1523 * _1532) * _1534);
                                    float _1540 = dot(_1537, _1531) / dot(_1537, _1537);
                                    float3 _1555 = float3(float2(0.125) + (float2((dot(_1523, _1531) * _1534) - ((_1532 * _1534) * _1540), _1540) * 0.75), _946);
                                    _1563 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1555.xy, uint(rint(_1555.z)), level(log(2048.0 * (abs(_1527) / powr(_1526, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1563 = float3(1.0);
                                }
                                float3 _1564 = fast::normalize(_1514);
                                float3 _1565 = fast::normalize(_1516);
                                float3 _1566 = fast::normalize(_1517 * _1513);
                                float3 _1567 = fast::normalize(_1520);
                                float _1568 = dot(_1564, _1565);
                                float _1569 = abs(_1568);
                                float _1577 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1569)) * _1569)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1569) * _1569));
                                float _1588 = dot(_1565, _1566);
                                float _1589 = abs(_1588);
                                float _1597 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1589)) * _1589)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1589) * _1589));
                                float _1609 = dot(_1566, _1567);
                                float _1610 = abs(_1609);
                                float _1618 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1610)) * _1610)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1610) * _1610));
                                float _1630 = dot(_1567, _1564);
                                float _1631 = abs(_1630);
                                float _1639 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1631)) * _1631)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1631) * _1631));
                                float3 _1650 = (((cross(_1564, _1565) * ((_1568 > 0.0) ? _1577 : ((0.5 * rsqrt(precise::max(1.0 - (_1568 * _1568), 1.0000000116860974230803549289703e-07))) - _1577))) + (cross(_1565, _1566) * ((_1588 > 0.0) ? _1597 : ((0.5 * rsqrt(precise::max(1.0 - (_1588 * _1588), 1.0000000116860974230803549289703e-07))) - _1597)))) + (cross(_1566, _1567) * ((_1609 > 0.0) ? _1618 : ((0.5 * rsqrt(precise::max(1.0 - (_1609 * _1609), 1.0000000116860974230803549289703e-07))) - _1618)))) + (cross(_1567, _1564) * ((_1630 > 0.0) ? _1639 : ((0.5 * rsqrt(precise::max(1.0 - (_1630 * _1630), 1.0000000116860974230803549289703e-07))) - _1639)));
                                float _1651 = length(_1650);
                                float _1652 = _1650.z;
                                float3x3 _1669 = _1512 * _1010;
                                float3 _1670 = _981 * _1669;
                                float3 _1671 = _1515 * _1669;
                                float3 _1673 = _1519 * _1669;
                                float3 _1716;
                                if (_971)
                                {
                                    float3 _1676 = _1671 - _1670;
                                    float3 _1677 = _1673 - _1670;
                                    float3 _1678 = cross(_1676, _1677);
                                    float _1679 = dot(_1678, _1678);
                                    float _1680 = dot(_1678, _1670);
                                    float3 _1684 = ((_1678 * _1680) / float3(_1679)) - _1670;
                                    float _1685 = dot(_1676, _1677);
                                    float _1687 = 1.0 / dot(_1676, _1676);
                                    float3 _1690 = _1677 - ((_1676 * _1685) * _1687);
                                    float _1693 = dot(_1690, _1684) / dot(_1690, _1690);
                                    float3 _1708 = float3(float2(0.125) + (float2((dot(_1676, _1684) * _1687) - ((_1685 * _1687) * _1693), _1693) * 0.75), _946);
                                    _1716 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1708.xy, uint(rint(_1708.z)), level(log(2048.0 * (abs(_1680) / powr(_1679, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1716 = float3(1.0);
                                }
                                float3 _1717 = fast::normalize(_1670);
                                float3 _1718 = fast::normalize(_1671);
                                float3 _1719 = fast::normalize(_1517 * _1669);
                                float3 _1720 = fast::normalize(_1673);
                                float _1721 = dot(_1717, _1718);
                                float _1722 = abs(_1721);
                                float _1730 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1722)) * _1722)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1722) * _1722));
                                float _1741 = dot(_1718, _1719);
                                float _1742 = abs(_1741);
                                float _1750 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1742)) * _1742)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1742) * _1742));
                                float _1762 = dot(_1719, _1720);
                                float _1763 = abs(_1762);
                                float _1771 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1763)) * _1763)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1763) * _1763));
                                float _1783 = dot(_1720, _1717);
                                float _1784 = abs(_1783);
                                float _1792 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1784)) * _1784)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1784) * _1784));
                                float3 _1803 = (((cross(_1717, _1718) * ((_1721 > 0.0) ? _1730 : ((0.5 * rsqrt(precise::max(1.0 - (_1721 * _1721), 1.0000000116860974230803549289703e-07))) - _1730))) + (cross(_1718, _1719) * ((_1741 > 0.0) ? _1750 : ((0.5 * rsqrt(precise::max(1.0 - (_1741 * _1741), 1.0000000116860974230803549289703e-07))) - _1750)))) + (cross(_1719, _1720) * ((_1762 > 0.0) ? _1771 : ((0.5 * rsqrt(precise::max(1.0 - (_1762 * _1762), 1.0000000116860974230803549289703e-07))) - _1771)))) + (cross(_1720, _1717) * ((_1783 > 0.0) ? _1792 : ((0.5 * rsqrt(precise::max(1.0 - (_1783 * _1783), 1.0000000116860974230803549289703e-07))) - _1792)));
                                float _1804 = length(_1803);
                                float _1805 = _1803.z;
                                _1822 = float3(_1651 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_983 ? (-_1652) : _1652) / _1651) * 0.5) + 0.5, _1651) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1563;
                                _1823 = float3(_1804 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_983 ? (-_1805) : _1805) / _1804) * 0.5) + 0.5, _1804) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1716;
                            }
                            else
                            {
                                float3 _1510;
                                float3 _1511;
                                if (_967 == 2u)
                                {
                                    float3 _1033;
                                    float3 _1035;
                                    float3 _1037;
                                    float3 _1272;
                                    do
                                    {
                                        float3x3 _1026 = float3x3(_1013, _1014, _342);
                                        float3 _1027 = _981 * _1026;
                                        float3 _1029 = (_957 - in.in_var_TEXCOORD3.xyz) * _1026;
                                        float3 _1031 = (_961 - in.in_var_TEXCOORD3.xyz) * _1026;
                                        _1033 = (_1027 + _1031) * 0.5;
                                        _1035 = (_1029 - _1031) * 0.5;
                                        _1037 = (_1029 - _1027) * 0.5;
                                        float3 _1038 = _1033 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1039 = _1035 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1040 = _1037 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1042 = dot(cross(_1039, _1040), _1038);
                                        bool _1043 = _1042 < 9.9999999747524270787835121154785e-07;
                                        if (_984 && _1043)
                                        {
                                            _1272 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_969 && _1043) && (_1042 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1272 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1053 = dot(_1039, _1039);
                                        float _1054 = dot(_1040, _1040);
                                        float _1055 = dot(_1039, _1040);
                                        float _1057 = _1053 * _1054;
                                        float _1110;
                                        float _1111;
                                        float3 _1112;
                                        float3 _1113;
                                        if ((abs(_1055) / sqrt(_1057)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1070 = _1053 + _1054;
                                            float _1075 = 2.0 * sqrt(((-_1055) * _1055) + _1057);
                                            float _1078 = 0.5 * sqrt(_1070 - _1075);
                                            float _1081 = 0.5 * sqrt(_1070 + _1075);
                                            float _1082 = _1078 + _1081;
                                            float _1083 = _1078 - _1081;
                                            float _1084 = _1082 * _1082;
                                            float _1085 = _1083 * _1083;
                                            float3 _1104;
                                            float3 _1105;
                                            if (_1053 > _1054)
                                            {
                                                float3 _1097 = _1039 * _1055;
                                                _1104 = _1097 + (_1040 * (_1085 - _1053));
                                                _1105 = _1097 + (_1040 * (_1084 - _1053));
                                            }
                                            else
                                            {
                                                float3 _1090 = _1040 * _1055;
                                                _1104 = _1090 + (_1039 * (_1085 - _1054));
                                                _1105 = _1090 + (_1039 * (_1084 - _1054));
                                            }
                                            _1110 = 1.0 / _1085;
                                            _1111 = 1.0 / _1084;
                                            _1112 = fast::normalize(_1104);
                                            _1113 = fast::normalize(_1105);
                                        }
                                        else
                                        {
                                            float _1064 = 1.0 / _1053;
                                            float _1065 = 1.0 / _1054;
                                            _1110 = _1065;
                                            _1111 = _1064;
                                            _1112 = _1040 * sqrt(_1065);
                                            _1113 = _1039 * sqrt(_1064);
                                        }
                                        float3 _1114 = cross(_1113, _1112);
                                        float3 _1120;
                                        if (dot(_1038, _1114) < 0.0)
                                        {
                                            _1120 = _1114 * (-1.0);
                                        }
                                        else
                                        {
                                            _1120 = _1114;
                                        }
                                        float _1121 = dot(_1120, _1038);
                                        float _1123 = dot(_1113, _1038) / _1121;
                                        float _1125 = dot(_1112, _1038) / _1121;
                                        float _1126 = _1121 * _1121;
                                        float _1127 = _1111 * _1126;
                                        float _1128 = _1110 * _1126;
                                        float _1129 = _1127 * _1128;
                                        float _1131 = 1.0 + (_1123 * _1123);
                                        float _1132 = _1125 * _1125;
                                        float4 _1142 = float4(_1129, ((_1129 * (_1131 + _1132)) - _1127) - _1128, (1.0 - (_1127 * _1131)) - (_1128 * (1.0 + _1132)), 1.0);
                                        float2 _1144 = _1142.yz * float2(0.3333333432674407958984375);
                                        float _1146 = _1144.y;
                                        float _1147 = _1144.x;
                                        float _1148 = -_1146;
                                        float _1150 = (_1148 * _1146) + _1147;
                                        float _1151 = -_1147;
                                        float _1153 = (_1151 * _1146) + _1129;
                                        float _1156 = dot(float2(_1146, _1151), float4(_1142.x, _1144.x, _1144.y, _1142.w).xy);
                                        float _1166 = sqrt(dot(float2(4.0 * _1150, -_1153), float3(_1150, _1153, _1156).zy));
                                        float _1169 = precise::atan2(_1166, -((((-2.0) * _1146) * _1150) + _1153)) * 0.3333333432674407958984375;
                                        float _1172 = 2.0 * sqrt(-_1150);
                                        float _1174 = _1172 * cos(_1169);
                                        float _1177 = _1172 * cos(_1169 + 2.0943334102630615234375);
                                        float _1182 = (((_1174 + _1177) > (2.0 * _1146)) ? _1174 : _1177) - _1146;
                                        float _1183 = -_1129;
                                        float _1185 = 2.0 * _1147;
                                        float _1191 = precise::atan2(_1129 * _1166, -((_1183 * _1153) + (_1185 * _1156))) * 0.3333333432674407958984375;
                                        float _1194 = 2.0 * sqrt(-_1156);
                                        float _1196 = _1194 * cos(_1191);
                                        float _1199 = _1194 * cos(_1191 + 2.0943334102630615234375);
                                        float _1203 = (((_1196 + _1199) < _1185) ? _1196 : _1199) + _1147;
                                        float _1206 = ((-_1182) * _1203) - _1183;
                                        float _1214 = _1183 / _1203;
                                        float _1215 = ((_1147 * _1206) - (_1146 * (_1182 * _1183))) / ((_1148 * _1206) + (_1147 * _1203));
                                        float3 _1216 = float3(_1214, _1215, _1182);
                                        float3 _1231;
                                        if ((_1214 < _1215) && (_1214 < _1182))
                                        {
                                            _1231 = _1216.yxz;
                                        }
                                        else
                                        {
                                            float3 _1229;
                                            if ((_1182 < _1214) && (_1182 < _1215))
                                            {
                                                _1229 = _1216.xzy;
                                            }
                                            else
                                            {
                                                _1229 = _1216;
                                            }
                                            _1231 = _1229;
                                        }
                                        float _1246 = -_1231.y;
                                        float _1248 = sqrt(_1246 / _1231.z);
                                        float _1250 = sqrt(_1246 / _1231.x);
                                        float _1258 = (_1248 * _1250) * rsqrt((1.0 + (_1248 * _1248)) * (1.0 + (_1250 * _1250)));
                                        _1272 = float3(_1258 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1127 * _1123) / (_1127 - _1231.y), (_1128 * _1125) / (_1128 - _1231.y), 1.0) * transpose(float3x3(_1113, _1112, _1120))).z * 0.5) + 0.5, _1258) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1509;
                                    do
                                    {
                                        float3 _1275 = _1033 * _1010;
                                        float3 _1276 = _1035 * _1010;
                                        float3 _1277 = _1037 * _1010;
                                        float _1279 = dot(cross(_1276, _1277), _1275);
                                        bool _1280 = _1279 < 9.9999999747524270787835121154785e-07;
                                        if (_984 && _1280)
                                        {
                                            _1509 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_969 && _1280) && (_1279 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1509 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1290 = dot(_1276, _1276);
                                        float _1291 = dot(_1277, _1277);
                                        float _1292 = dot(_1276, _1277);
                                        float _1294 = _1290 * _1291;
                                        float _1347;
                                        float _1348;
                                        float3 _1349;
                                        float3 _1350;
                                        if ((abs(_1292) / sqrt(_1294)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1307 = _1290 + _1291;
                                            float _1312 = 2.0 * sqrt(((-_1292) * _1292) + _1294);
                                            float _1315 = 0.5 * sqrt(_1307 - _1312);
                                            float _1318 = 0.5 * sqrt(_1307 + _1312);
                                            float _1319 = _1315 + _1318;
                                            float _1320 = _1315 - _1318;
                                            float _1321 = _1319 * _1319;
                                            float _1322 = _1320 * _1320;
                                            float3 _1341;
                                            float3 _1342;
                                            if (_1290 > _1291)
                                            {
                                                float3 _1334 = _1276 * _1292;
                                                _1341 = _1334 + (_1277 * (_1322 - _1290));
                                                _1342 = _1334 + (_1277 * (_1321 - _1290));
                                            }
                                            else
                                            {
                                                float3 _1327 = _1277 * _1292;
                                                _1341 = _1327 + (_1276 * (_1322 - _1291));
                                                _1342 = _1327 + (_1276 * (_1321 - _1291));
                                            }
                                            _1347 = 1.0 / _1322;
                                            _1348 = 1.0 / _1321;
                                            _1349 = fast::normalize(_1341);
                                            _1350 = fast::normalize(_1342);
                                        }
                                        else
                                        {
                                            float _1301 = 1.0 / _1290;
                                            float _1302 = 1.0 / _1291;
                                            _1347 = _1302;
                                            _1348 = _1301;
                                            _1349 = _1277 * sqrt(_1302);
                                            _1350 = _1276 * sqrt(_1301);
                                        }
                                        float3 _1351 = cross(_1350, _1349);
                                        float3 _1357;
                                        if (dot(_1275, _1351) < 0.0)
                                        {
                                            _1357 = _1351 * (-1.0);
                                        }
                                        else
                                        {
                                            _1357 = _1351;
                                        }
                                        float _1358 = dot(_1357, _1275);
                                        float _1360 = dot(_1350, _1275) / _1358;
                                        float _1362 = dot(_1349, _1275) / _1358;
                                        float _1363 = _1358 * _1358;
                                        float _1364 = _1348 * _1363;
                                        float _1365 = _1347 * _1363;
                                        float _1366 = _1364 * _1365;
                                        float _1368 = 1.0 + (_1360 * _1360);
                                        float _1369 = _1362 * _1362;
                                        float4 _1379 = float4(_1366, ((_1366 * (_1368 + _1369)) - _1364) - _1365, (1.0 - (_1364 * _1368)) - (_1365 * (1.0 + _1369)), 1.0);
                                        float2 _1381 = _1379.yz * float2(0.3333333432674407958984375);
                                        float _1383 = _1381.y;
                                        float _1384 = _1381.x;
                                        float _1385 = -_1383;
                                        float _1387 = (_1385 * _1383) + _1384;
                                        float _1388 = -_1384;
                                        float _1390 = (_1388 * _1383) + _1366;
                                        float _1393 = dot(float2(_1383, _1388), float4(_1379.x, _1381.x, _1381.y, _1379.w).xy);
                                        float _1403 = sqrt(dot(float2(4.0 * _1387, -_1390), float3(_1387, _1390, _1393).zy));
                                        float _1406 = precise::atan2(_1403, -((((-2.0) * _1383) * _1387) + _1390)) * 0.3333333432674407958984375;
                                        float _1409 = 2.0 * sqrt(-_1387);
                                        float _1411 = _1409 * cos(_1406);
                                        float _1414 = _1409 * cos(_1406 + 2.0943334102630615234375);
                                        float _1419 = (((_1411 + _1414) > (2.0 * _1383)) ? _1411 : _1414) - _1383;
                                        float _1420 = -_1366;
                                        float _1422 = 2.0 * _1384;
                                        float _1428 = precise::atan2(_1366 * _1403, -((_1420 * _1390) + (_1422 * _1393))) * 0.3333333432674407958984375;
                                        float _1431 = 2.0 * sqrt(-_1393);
                                        float _1433 = _1431 * cos(_1428);
                                        float _1436 = _1431 * cos(_1428 + 2.0943334102630615234375);
                                        float _1440 = (((_1433 + _1436) < _1422) ? _1433 : _1436) + _1384;
                                        float _1443 = ((-_1419) * _1440) - _1420;
                                        float _1451 = _1420 / _1440;
                                        float _1452 = ((_1384 * _1443) - (_1383 * (_1419 * _1420))) / ((_1385 * _1443) + (_1384 * _1440));
                                        float3 _1453 = float3(_1451, _1452, _1419);
                                        float3 _1468;
                                        if ((_1451 < _1452) && (_1451 < _1419))
                                        {
                                            _1468 = _1453.yxz;
                                        }
                                        else
                                        {
                                            float3 _1466;
                                            if ((_1419 < _1451) && (_1419 < _1452))
                                            {
                                                _1466 = _1453.xzy;
                                            }
                                            else
                                            {
                                                _1466 = _1453;
                                            }
                                            _1468 = _1466;
                                        }
                                        float _1483 = -_1468.y;
                                        float _1485 = sqrt(_1483 / _1468.z);
                                        float _1487 = sqrt(_1483 / _1468.x);
                                        float _1495 = (_1485 * _1487) * rsqrt((1.0 + (_1485 * _1485)) * (1.0 + (_1487 * _1487)));
                                        _1509 = float3(_1495 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1364 * _1360) / (_1364 - _1468.y), (_1365 * _1362) / (_1365 - _1468.y), 1.0) * transpose(float3x3(_1350, _1349, _1357))).z * 0.5) + 0.5, _1495) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1510 = _1272;
                                    _1511 = _1509;
                                }
                                else
                                {
                                    _1510 = float3(0.0);
                                    _1511 = float3(0.0);
                                }
                                _1822 = _1510;
                                _1823 = _1511;
                            }
                            _1832 = _1822;
                            _1833 = _1823 * (((_294 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _342), 0.0, 1.0)) * _1003.x) + ((float3(1.0) - _294) * _1003.y));
                            break;
                        } while(false);
                        _1834 = _1832;
                        _1835 = _1833;
                    }
                    else
                    {
                        float3 _896 = fast::normalize(_371 + _751);
                        float3 _899 = float3(_890);
                        float3 _900 = float3(fast::clamp(dot(_371, _896), 0.0, 1.0));
                        float3 _904 = _390 + (((_900 * 2.0) * _900) * _376);
                        float _905 = _904.x;
                        float3 _906 = float3(1.0) - _899;
                        float _907 = _906.x;
                        float3 _918;
                        _918.x = (_899 * ((mix(1.0, _905, (((_907 * _907) * _907) * _907) * _907) * mix(1.0, _905, _408)) * _389)).x;
                        float _920 = fast::clamp(dot(_342, _896), 0.0, 1.0);
                        float _924 = (((_920 * _417) - _920) * _920) + 1.0;
                        _1834 = _918;
                        _1835 = (mix(_294, _446, float3(powr(1.0 - fast::clamp(dot(_751, _896), 0.0, 1.0), 5.0))) * ((_417 / (_924 * _924)) * (0.5 / ((_890 * _431) + (_383 * sqrt(((((-_890) * _417) + _890) * _890) + _417)))))) * _890;
                    }
                    _1841 = _703 + (_1835 * _883);
                    _1842 = _705 + (_883 * _1834.x);
                }
                else
                {
                    _1841 = _703;
                    _1842 = _705;
                }
                _704 = _1841;
                _706 = _1842;
            }
            else
            {
                _704 = _703;
                _706 = _705;
            }
            _701 = _700;
            _708 = _707;
            int _1845;
            uint _1847;
            uint _1848;
            int _1844 = _709;
            for (;;)
            {
                if (_708 < 8u)
                {
                    _1845 = int(spvFindLSB(_701 & uint((_1844 < 31) ? (~((1 << ((_1844 + 1) & 31)) - 1)) : 0)));
                    if (_1845 >= 0)
                    {
                        _710 = _1845;
                        break;
                    }
                    _1848 = _708 + 1u;
                    _1847 = Fwd_TileLightMask._m0[_1848 + _473];
                    _1844 = _1845;
                    _701 = _1847;
                    _708 = _1848;
                    continue;
                }
                else
                {
                    _710 = _1844;
                    break;
                }
            }
            _700 = _701;
            _703 = _704;
            _705 = _706;
            _707 = _708;
            _709 = _710;
            continue;
        }
        float3 _721 = ((_705 * ((_309 + (_309 * _329.z)) * fast::clamp(1.0 - dot(_294, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _703) + _206;
        float4 _722 = float4(_721.x, _721.y, _721.z, float4(0.0).w);
        _722.w = 1.0;
        _1867 = float4(_722.x, _722.y, _722.z, _722.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1867;
    return out;
}

