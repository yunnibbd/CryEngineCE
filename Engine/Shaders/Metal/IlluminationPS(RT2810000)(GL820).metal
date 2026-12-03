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
    char _m6_pad[80];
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

constant float3 _146 = {};
constant float4 _147 = {};
constant float3 _162 = {};
constant float4 _163 = {};
constant float2 _164 = {};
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
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> DecalOpacityTex [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], texture_buffer<uint> Fwd_TileLightMask [[texture(13)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float3 _178 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    bool _180 = dot(_178, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
    float3 _204;
    if (_180)
    {
        float4 _189 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _190 = _189.xyz;
        _204 = _178 * fast::max((_190 * powr(fast::max(dot(_190, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _189.w, float3(0.0)).xyz;
    }
    else
    {
        _204 = _178;
    }
    bool _209 = _180 && (PER_MATERIAL.MatDifColor.w == 1.0);
    float4 _213;
    if (_209)
    {
        _213 = float4(_204.x, _204.y, _204.z, float4(0.0).w);
    }
    else
    {
        _213 = _147;
    }
    float4 _1816;
    if (_209 ? true : false)
    {
        _1816 = _213;
    }
    else
    {
        float4 _227 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _228 = float3(_227.y, _227.x, _162.z);
        float2 _229 = _227.yx;
        _228.z = sqrt(fast::clamp(1.0 + dot(_229, -_229), 0.0, 1.0));
        float4 _242 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _244 = PER_MATERIAL.MatSpecColor.w * _242.x;
        float4 _249 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _255 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _228);
        float2 _259 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _264 = _259 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _267 = int(_264.x);
        int _268 = int(_264.y);
        int3 _270 = int4(_267, _268, 0, 0).xyz;
        float3 _281 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_270.xy), uint(_270.z), 0).x);
        float3 _283 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _285 = fast::clamp(dot(_255, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _287 = 1.0 - fast::min(_244, 1.0);
        float _288 = _287 * _287;
        float3 _290 = fast::normalize(_283 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _294 = abs(dot(_255, _283));
        float _295 = _294 + 9.9999997473787516355514526367188e-06;
        float3 _296 = float3(_285);
        float3 _298 = float3(fast::clamp(dot(_283, _290), 0.0, 1.0));
        float _301 = mix(1.0, 0.662251651287078857421875, _288);
        float3 _302 = float3(0.5 * _288);
        float3 _306 = _302 + (((_298 * 2.0) * _298) * _288);
        float _307 = _306.x;
        float3 _308 = float3(1.0) - _296;
        float _309 = _308.x;
        float3 _315 = float3(1.0) - fast::max(float3(_295), float3(0.100000001490116119384765625));
        float _316 = _315.x;
        float _320 = (((_316 * _316) * _316) * _316) * _316;
        float _326 = 1.0 - _244;
        float _327 = _326 * _326;
        float _328 = fast::max(_327, 0.001000000047497451305389404296875);
        float _329 = _328 * _328;
        float _331 = fast::clamp(dot(_255, _290), 0.0, 1.0);
        float _335 = (((_331 * _329) - _331) * _331) + 1.0;
        float _343 = sqrt((((((-9.9999997473787516355514526367188e-06) - _294) * _329) + _295) * _295) + _329);
        float3 _358 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _372 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _374 = _372.x;
        uint _385 = ((uint(_259.y * float(_372.y)) * _374) + uint(_259.x * float(_374))) * 8u;
        float3 _386 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _387 = -_386;
        float _389 = 6.0 - (_244 * 6.0);
        float _391 = fast::clamp(dot(_387, _255), 0.0, 1.0);
        float4 _395 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_391, _244), level(0.0));
        float3 _398 = mix(_395.xxx, _395.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _401 = Fwd_RandomRotations.read(uint2(uint2(_264)), 0u);
        float _402 = _401.w;
        float _404 = fast::clamp(1.0 - _402, 0.0, 1.0);
        float _407 = fast::clamp(1.0 - (_402 * 1.5), 0.0, 1.0);
        float _408 = _404 * _404;
        float _410 = fast::max(_407 * _407, 0.300000011920928955078125);
        float _415 = fast::clamp((powr(_391 + _410, _244) - 1.0) + _410, 0.0, 1.0);
        uint4 _417 = Fwd_TileLightMask.read(uint(_385));
        uint _418 = _417.x;
        float3 _420;
        float3 _423;
        float3 _425;
        _420 = _281 * (_296 * ((mix(1.0, _307, (((_309 * _309) * _309) * _309) * _309) * mix(1.0, _307, _320)) * _301)).x;
        _423 = _162;
        _425 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _358, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _290), 0.0, 1.0), 5.0))) * ((_329 / (_335 * _335)) * (0.5 / ((_285 * _343) + (_295 * sqrt(((((-_285) * _329) + _285) * _285) + _329)))))) * _285) * _281;
        float3 _421;
        float3 _424;
        float3 _426;
        float _428;
        int _430;
        uint _432;
        uint _434;
        int _437;
        float _427 = 0.0;
        int _429 = -1;
        uint _431 = _418;
        uint _433 = 0u;
        for (;;)
        {
            _437 = _429;
            _432 = _431;
            _434 = _433;
            int _438;
            for (;;)
            {
                if (_434 < 8u)
                {
                    _438 = int(spvFindLSB(_432 & ((_437 < 31) ? (~((1u << (uint(_437 + 1) & 31u)) - 1u)) : 0u)));
                    if (_438 >= 0)
                    {
                        _430 = _438;
                        break;
                    }
                    uint _441 = _434 + 1u;
                    _437 = _438;
                    _432 = Fwd_TileLightMask.read(uint((_441 + _385))).x;
                    _434 = _441;
                    continue;
                }
                else
                {
                    _430 = _437;
                    break;
                }
            }
            uint _461 = uint(_430) + (_434 * 32u);
            int _464 = int(Fwd_TiledLightsShadeInfo._m0[_461].lightType);
            if ((_430 < 0) || (_464 > 4))
            {
                break;
            }
            if (((_464 == 1) && (_427 < 1.0)) && true)
            {
                float3 _487 = Fwd_TiledLightsShadeInfo._m0[_461].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _491 = dot(Fwd_TiledLightsShadeInfo._m0[_461].projectorMatrix[0u].xyz, _487);
                float3 _492 = _423;
                _492.x = _491;
                float _496 = dot(Fwd_TiledLightsShadeInfo._m0[_461].projectorMatrix[1u].xyz, _487);
                _492.y = _496;
                float _501 = dot(Fwd_TiledLightsShadeInfo._m0[_461].projectorMatrix[2u].xyz, _487);
                _492.z = _501;
                float3 _614;
                float3 _615;
                float3 _616;
                float _617;
                if (((abs(_491) < 1.0) && (abs(_496) < 1.0)) && (abs(_501) < 1.0))
                {
                    float3 _513 = _492 * _492;
                    float3 _514 = _513.yzx;
                    float3 _515 = _513.zxy;
                    float3 _523 = _492 * sqrt((float3(1.0) - ((_514 + _515) * 0.5)) + ((_514 * _515) * 0.3333333432674407958984375));
                    float3 _529 = _523 * 1.0;
                    float _535 = fast::clamp(fast::clamp(1.0 + dot(_529, -_529), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_461].attenuationParams)[1], 0.0, 1.0);
                    float _551 = (1.0 - _427) * (((_535 * _535) * (3.0 - (2.0 * _535))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_461].attenuationParams)[0]);
                    float _556 = float(Fwd_TiledLightsShadeInfo._m0[_461].resIndex & 65535u);
                    float4 _557 = float4(_255, _556);
                    float3 _567 = Fwd_TiledLightsShadeInfo._m0[_461].color.xyz * _551;
                    float3 _578 = fast::normalize(reflect(_386, _255));
                    float3 _584 = select((_487 + Fwd_TiledLightsShadeInfo._m0[_461].shadowMatrix[0u].xyz) / _578, (_487 + Fwd_TiledLightsShadeInfo._m0[_461].shadowMatrix[1u].xyz) / _578, _578 > float3(0.0));
                    float4 _597 = float4((-_487) + (_578 * fast::min(fast::min(_584.x, _584.y), _584.z)), _556);
                    float4 _601 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _597.xyz, uint(rint(_597.w)), level(fast::max(float((Fwd_TiledLightsShadeInfo._m0[_461].resIndex >> 24u) & 255u), _389)));
                    _614 = _420 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _557.xyz, uint(rint(_557.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_461].resIndex >> 16u) & 255u))).xyz).xyz * _567) * _408);
                    _615 = _523;
                    _616 = _425 + ((((float3(_601.xyz) * _398).xyz * _567) * _415) * Fwd_TiledLightsShadeInfo._m0[_461].color.w);
                    _617 = _427 + _551;
                }
                else
                {
                    _614 = _420;
                    _615 = _492;
                    _616 = _425;
                    _617 = _427;
                }
                _421 = _614;
                _424 = _615;
                _426 = _616;
                _428 = _617;
            }
            else
            {
                _421 = _420;
                _424 = _423;
                _426 = _425;
                _428 = _427;
            }
            _420 = _421;
            _423 = _424;
            _425 = _426;
            _427 = _428;
            _429 = _430;
            _431 = _432;
            _433 = _434;
            continue;
        }
        float3 _618;
        float3 _623;
        float3 _625;
        float3 _627;
        _618 = _420;
        _623 = _425;
        _625 = _146;
        _627 = _146;
        float3 _619;
        uint _622;
        float3 _624;
        float3 _626;
        float3 _628;
        uint _630;
        int _632;
        uint _621 = _432;
        uint _629 = _434;
        int _631 = _430;
        for (;;)
        {
            if (_631 < 0)
            {
                break;
            }
            uint _667 = uint(_631) + (_629 * 32u);
            int _670 = int(Fwd_TiledLightsShadeInfo._m0[_667].lightType);
            float3 _682 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _683 = Fwd_TiledLightsShadeInfo._m0[_667].posRad.xyz - _682;
            float _686 = length(_683);
            if ((true && (_670 > 4)) && (_686 < Fwd_TiledLightsShadeInfo._m0[_667].posRad.w))
            {
                float3 _692 = fast::normalize(_683);
                float _702 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_667].posRad.w - _686) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_667].posRad.w), 0.0, 1.0);
                float _706 = 1.0 + (fast::max(_686 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_667].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_667].attenuationParams)[0]);
                float _709 = (_702 * _702) / (_706 * _706);
                float3 _710 = Fwd_TiledLightsShadeInfo._m0[_667].color.xyz * _709;
                float3 _809;
                bool _810;
                bool _811;
                if (_670 == 6)
                {
                    float3 _761;
                    bool _762;
                    bool _763;
                    if (_709 > 0.0)
                    {
                        float4 _724 = float4(_682, 1.0) * Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix;
                        float _725 = _724.w;
                        float2 _728 = _724.xy / float2(_725);
                        float _730 = _728.x;
                        float _731 = _728.y;
                        bool _737 = ((_725 < 0.0) || (fast::min(_730, _731) < 0.0)) || (fast::max(_730, _731) > 1.0);
                        float3 _754;
                        if (_737)
                        {
                            _754 = _710;
                        }
                        else
                        {
                            float3 _748 = float3(_730, _731, float(Fwd_TiledLightsShadeInfo._m0[_667].resIndex & 65535u));
                            _754 = _710 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _748.xy, uint(rint(_748.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_667].resIndex >> 16u) & 255u))).xxx;
                        }
                        _761 = _754;
                        _762 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_667].shadowParams)[0] > 0.0) ? true : false;
                        _763 = _737 ? true : false;
                    }
                    else
                    {
                        _761 = _710;
                        _762 = false;
                        _763 = false;
                    }
                    _809 = _761;
                    _810 = _762;
                    _811 = _763;
                }
                else
                {
                    bool _764 = _670 == 7;
                    bool _807;
                    if (_764)
                    {
                        float3 _767 = abs(_683);
                        float _768 = _767.x;
                        float _769 = _767.y;
                        float _771 = _767.z;
                        _807 = Fwd_TiledLightsShadeInfo._m0[_667].resIndex != uint((((int(_768 > _769) * int(_768 > _771)) * (0 + int(_683.x == _768))) + ((int(_768 <= _769) * int(_769 > _771)) * (2 + int(_683.y == _769)))) + ((int(_768 <= _771) * int(_769 <= _771)) * (4 + int(_683.z == _771))));
                    }
                    else
                    {
                        _807 = false;
                    }
                    _809 = _710;
                    _810 = _764 ? true : false;
                    _811 = _807;
                }
                float3 _1790;
                float3 _1791;
                float3 _1792;
                float3 _1793;
                if (!_811)
                {
                    float _825;
                    if (_810)
                    {
                        uint3 _821 = uint3(int3(_267, _268, int(Fwd_TiledLightsShadeInfo._m0[_667].shadowMaskIndex)));
                        _825 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_821.xy), uint(_821.z), 0u)).x;
                    }
                    else
                    {
                        _825 = 1.0;
                    }
                    float3 _826 = _809 * _825;
                    float _833 = fast::clamp(dot(_255, _692), 0.0, 1.0);
                    float3 _1781;
                    float3 _1782;
                    float3 _1783;
                    float3 _1784;
                    if (_670 == 8)
                    {
                        float _838 = float(Fwd_TiledLightsShadeInfo._m0[_667].resIndex & 65535u);
                        float3 _843 = float3(Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].z);
                        float3 _847 = float3(Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[1].z);
                        float3 _851 = float3(Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[2].z);
                        float3 _855 = float3(Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[3].z);
                        uint _857 = uint(Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].w);
                        bool _859 = Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[1].w != 0.0;
                        bool _861 = Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[2].w != 0.0;
                        float3 _871 = _843 - in.in_var_TEXCOORD3.xyz;
                        bool _873 = dot(_871, cross(_847 - _843, _855 - _843)) < 0.0;
                        bool _874 = !_859;
                        float3 _1726;
                        float3 _1727;
                        float3 _1728;
                        float3 _1729;
                        if ((_873 && _874) ? true : false)
                        {
                            _1726 = float3(0.0);
                            _1727 = _625;
                            _1728 = _627;
                            _1729 = float3(0.0);
                        }
                        else
                        {
                            float _881 = fast::clamp(dot(_255, _387), 0.0, 1.0);
                            float2 _886 = (float2(fast::max(_327, 0.0199999995529651641845703125), sqrt(1.0 - _881)) * 0.984375) + float2(0.0078125);
                            float4 _890 = LTCTex_1.sample(SampStateTrilinearClamp, _886, level(0.0));
                            float4 _893 = LTCTex_2.sample(SampStateTrilinearClamp, _886, level(0.0));
                            float3x3 _900 = float3x3(float3(_890.x, 0.0, _890.z), float3(0.0, 1.0, 0.0), float3(_890.y, 0.0, _890.w));
                            float3 _903 = fast::normalize(_387 - (_255 * _881));
                            float3 _904 = cross(_255, _903);
                            float3 _1714;
                            float3 _1715;
                            float3 _1716;
                            float3 _1717;
                            if (_857 == 1u)
                            {
                                float3x3 _911 = float3x3(_903, _904, _255);
                                float3x3 _912 = _911 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _913 = _871 * _912;
                                float3 _914 = _847 - in.in_var_TEXCOORD3.xyz;
                                float3 _915 = _914 * _912;
                                float3 _916 = _851 - in.in_var_TEXCOORD3.xyz;
                                float3 _918 = _855 - in.in_var_TEXCOORD3.xyz;
                                float3 _919 = _918 * _912;
                                float3 _963;
                                if (_861)
                                {
                                    float3 _922 = _915 - _913;
                                    float3 _923 = _919 - _913;
                                    float3 _924 = cross(_922, _923);
                                    float _925 = dot(_924, _924);
                                    float _926 = dot(_924, _913);
                                    float3 _930 = ((_924 * _926) / float3(_925)) - _913;
                                    float _931 = dot(_922, _923);
                                    float _933 = 1.0 / dot(_922, _922);
                                    float3 _936 = _923 - ((_922 * _931) * _933);
                                    float _939 = dot(_936, _930) / dot(_936, _936);
                                    float2 _940;
                                    _940.y = _939;
                                    _940.x = (dot(_922, _930) * _933) - ((_931 * _933) * _939);
                                    float3 _954 = float3(float2(0.125) + (_940 * 0.75), _838);
                                    _963 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _954.xy, uint(rint(_954.z)), level(log(2048.0 * (abs(_926) / powr(_925, 0.75))) / log(3.0))).x);
                                }
                                else
                                {
                                    _963 = float3(1.0);
                                }
                                float3 _964 = fast::normalize(_913);
                                float3 _965 = fast::normalize(_915);
                                float3 _966 = fast::normalize(_916 * _912);
                                float3 _967 = fast::normalize(_919);
                                float _968 = dot(_964, _965);
                                float _969 = abs(_968);
                                float _977 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _969)) * _969)) / (3.41759395599365234375 + ((4.1616725921630859375 + _969) * _969));
                                float _988 = dot(_965, _966);
                                float _989 = abs(_988);
                                float _997 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _989)) * _989)) / (3.41759395599365234375 + ((4.1616725921630859375 + _989) * _989));
                                float _1009 = dot(_966, _967);
                                float _1010 = abs(_1009);
                                float _1018 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1010)) * _1010)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1010) * _1010));
                                float _1030 = dot(_967, _964);
                                float _1031 = abs(_1030);
                                float _1039 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1031)) * _1031)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1031) * _1031));
                                float3 _1050 = (((cross(_964, _965) * ((_968 > 0.0) ? _977 : ((0.5 * rsqrt(fast::max(1.0 - (_968 * _968), 1.0000000116860974230803549289703e-07))) - _977))) + (cross(_965, _966) * ((_988 > 0.0) ? _997 : ((0.5 * rsqrt(fast::max(1.0 - (_988 * _988), 1.0000000116860974230803549289703e-07))) - _997)))) + (cross(_966, _967) * ((_1009 > 0.0) ? _1018 : ((0.5 * rsqrt(fast::max(1.0 - (_1009 * _1009), 1.0000000116860974230803549289703e-07))) - _1018)))) + (cross(_967, _964) * ((_1030 > 0.0) ? _1039 : ((0.5 * rsqrt(fast::max(1.0 - (_1030 * _1030), 1.0000000116860974230803549289703e-07))) - _1039)));
                                float _1051 = length(_1050);
                                float _1052 = _1050.z;
                                float3x3 _1067 = _911 * _900;
                                float3 _1068 = _871 * _1067;
                                float3 _1069 = _914 * _1067;
                                float3 _1071 = _918 * _1067;
                                float3 _1115;
                                if (_861)
                                {
                                    float3 _1074 = _1069 - _1068;
                                    float3 _1075 = _1071 - _1068;
                                    float3 _1076 = cross(_1074, _1075);
                                    float _1077 = dot(_1076, _1076);
                                    float _1078 = dot(_1076, _1068);
                                    float3 _1082 = ((_1076 * _1078) / float3(_1077)) - _1068;
                                    float _1083 = dot(_1074, _1075);
                                    float _1085 = 1.0 / dot(_1074, _1074);
                                    float3 _1088 = _1075 - ((_1074 * _1083) * _1085);
                                    float _1091 = dot(_1088, _1082) / dot(_1088, _1088);
                                    float2 _1092;
                                    _1092.y = _1091;
                                    _1092.x = (dot(_1074, _1082) * _1085) - ((_1083 * _1085) * _1091);
                                    float3 _1106 = float3(float2(0.125) + (_1092 * 0.75), _838);
                                    _1115 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1106.xy, uint(rint(_1106.z)), level(log(2048.0 * (abs(_1078) / powr(_1077, 0.75))) / log(3.0))).x);
                                }
                                else
                                {
                                    _1115 = float3(1.0);
                                }
                                float3 _1116 = fast::normalize(_1068);
                                float3 _1117 = fast::normalize(_1069);
                                float3 _1118 = fast::normalize(_916 * _1067);
                                float3 _1119 = fast::normalize(_1071);
                                float _1120 = dot(_1116, _1117);
                                float _1121 = abs(_1120);
                                float _1129 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1121)) * _1121)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1121) * _1121));
                                float _1140 = dot(_1117, _1118);
                                float _1141 = abs(_1140);
                                float _1149 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1141)) * _1141)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1141) * _1141));
                                float _1161 = dot(_1118, _1119);
                                float _1162 = abs(_1161);
                                float _1170 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1162)) * _1162)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1162) * _1162));
                                float _1182 = dot(_1119, _1116);
                                float _1183 = abs(_1182);
                                float _1191 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1183)) * _1183)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1183) * _1183));
                                float3 _1202 = (((cross(_1116, _1117) * ((_1120 > 0.0) ? _1129 : ((0.5 * rsqrt(fast::max(1.0 - (_1120 * _1120), 1.0000000116860974230803549289703e-07))) - _1129))) + (cross(_1117, _1118) * ((_1140 > 0.0) ? _1149 : ((0.5 * rsqrt(fast::max(1.0 - (_1140 * _1140), 1.0000000116860974230803549289703e-07))) - _1149)))) + (cross(_1118, _1119) * ((_1161 > 0.0) ? _1170 : ((0.5 * rsqrt(fast::max(1.0 - (_1161 * _1161), 1.0000000116860974230803549289703e-07))) - _1170)))) + (cross(_1119, _1116) * ((_1182 > 0.0) ? _1191 : ((0.5 * rsqrt(fast::max(1.0 - (_1182 * _1182), 1.0000000116860974230803549289703e-07))) - _1191)));
                                float _1203 = length(_1202);
                                float _1204 = _1202.z;
                                _1714 = float3(_1051 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_873 ? (-_1052) : _1052) / _1051) * 0.5) + 0.5, _1051) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _963;
                                _1715 = _625;
                                _1716 = _627;
                                _1717 = float3(_1203 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_873 ? (-_1204) : _1204) / _1203) * 0.5) + 0.5, _1203) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1115;
                            }
                            else
                            {
                                float3 _1710;
                                float3 _1711;
                                float3 _1712;
                                float3 _1713;
                                if (_857 == 2u)
                                {
                                    float3x3 _1222 = float3x3(_903, _904, _255);
                                    float3 _1223 = _871 * _1222;
                                    float3 _1225 = (_847 - in.in_var_TEXCOORD3.xyz) * _1222;
                                    float3 _1227 = (_851 - in.in_var_TEXCOORD3.xyz) * _1222;
                                    float3 _1229 = (_1223 + _1227) * 0.5;
                                    float3 _1231 = (_1225 - _1227) * 0.5;
                                    float3 _1233 = (_1225 - _1223) * 0.5;
                                    float3 _1234 = _1229 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1235 = _1231 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1236 = _1233 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _1238 = dot(cross(_1235, _1236), _1234);
                                    bool _1239 = _1238 < 9.9999999747524270787835121154785e-07;
                                    float3 _1250;
                                    bool _1251;
                                    if (_874 && _1239)
                                    {
                                        _1250 = float3(0.0);
                                        _1251 = true;
                                    }
                                    else
                                    {
                                        bool _1246 = (_859 && _1239) && (_1238 > (-9.9999999747524270787835121154785e-07));
                                        _1250 = select(_627, float3(0.0), bool3(_1246));
                                        _1251 = _1246 ? true : false;
                                    }
                                    float3 _1471;
                                    if (_1251)
                                    {
                                        _1471 = _1250;
                                    }
                                    else
                                    {
                                        float _1254 = dot(_1235, _1235);
                                        float _1255 = dot(_1236, _1236);
                                        float _1256 = dot(_1235, _1236);
                                        float _1258 = _1254 * _1255;
                                        float _1311;
                                        float _1312;
                                        float3 _1313;
                                        float3 _1314;
                                        if ((abs(_1256) / sqrt(_1258)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1265 = _1254 + _1255;
                                            float _1270 = 2.0 * sqrt(((-_1256) * _1256) + _1258);
                                            float _1273 = 0.5 * sqrt(_1265 - _1270);
                                            float _1276 = 0.5 * sqrt(_1265 + _1270);
                                            float _1277 = _1273 + _1276;
                                            float _1278 = _1273 - _1276;
                                            float _1279 = _1277 * _1277;
                                            float _1280 = _1278 * _1278;
                                            float3 _1299;
                                            float3 _1300;
                                            if (_1254 > _1255)
                                            {
                                                float3 _1285 = _1235 * _1256;
                                                _1299 = _1285 + (_1236 * (_1280 - _1254));
                                                _1300 = _1285 + (_1236 * (_1279 - _1254));
                                            }
                                            else
                                            {
                                                float3 _1292 = _1236 * _1256;
                                                _1299 = _1292 + (_1235 * (_1280 - _1255));
                                                _1300 = _1292 + (_1235 * (_1279 - _1255));
                                            }
                                            _1311 = 1.0 / _1280;
                                            _1312 = 1.0 / _1279;
                                            _1313 = fast::normalize(_1299);
                                            _1314 = fast::normalize(_1300);
                                        }
                                        else
                                        {
                                            float _1305 = 1.0 / _1254;
                                            float _1306 = 1.0 / _1255;
                                            _1311 = _1306;
                                            _1312 = _1305;
                                            _1313 = _1236 * sqrt(_1306);
                                            _1314 = _1235 * sqrt(_1305);
                                        }
                                        float3 _1315 = cross(_1314, _1313);
                                        float3 _1321;
                                        if (dot(_1234, _1315) < 0.0)
                                        {
                                            _1321 = _1315 * (-1.0);
                                        }
                                        else
                                        {
                                            _1321 = _1315;
                                        }
                                        float _1322 = dot(_1321, _1234);
                                        float _1324 = dot(_1314, _1234) / _1322;
                                        float _1326 = dot(_1313, _1234) / _1322;
                                        float _1327 = _1322 * _1322;
                                        float _1328 = _1312 * _1327;
                                        float _1329 = _1311 * _1327;
                                        float _1330 = _1328 * _1329;
                                        float _1332 = 1.0 + (_1324 * _1324);
                                        float _1333 = _1326 * _1326;
                                        float4 _1343 = float4(_1330, ((_1330 * (_1332 + _1333)) - _1328) - _1329, (1.0 - (_1328 * _1332)) - (_1329 * (1.0 + _1333)), 1.0);
                                        float2 _1345 = _1343.yz * float2(0.3333333432674407958984375);
                                        float _1347 = _1345.y;
                                        float _1348 = _1345.x;
                                        float _1349 = -_1347;
                                        float _1351 = (_1349 * _1347) + _1348;
                                        float _1352 = -_1348;
                                        float _1354 = (_1352 * _1347) + _1330;
                                        float _1357 = dot(float2(_1347, _1352), float4(_1343.x, _1345.x, _1345.y, _1343.w).xy);
                                        float _1367 = sqrt(dot(float2(4.0 * _1351, -_1354), float3(_1351, _1354, _1357).zy));
                                        float _1370 = precise::atan2(_1367, -((((-2.0) * _1347) * _1351) + _1354)) * 0.3333333432674407958984375;
                                        float _1373 = 2.0 * sqrt(-_1351);
                                        float _1375 = _1373 * cos(_1370);
                                        float _1378 = _1373 * cos(_1370 + 2.0943334102630615234375);
                                        float _1383 = (((_1375 + _1378) > (2.0 * _1347)) ? _1375 : _1378) - _1347;
                                        float _1384 = -_1330;
                                        float _1386 = 2.0 * _1348;
                                        float _1392 = precise::atan2(_1330 * _1367, -((_1384 * _1354) + (_1386 * _1357))) * 0.3333333432674407958984375;
                                        float _1395 = 2.0 * sqrt(-_1357);
                                        float _1397 = _1395 * cos(_1392);
                                        float _1400 = _1395 * cos(_1392 + 2.0943334102630615234375);
                                        float _1404 = (((_1397 + _1400) < _1386) ? _1397 : _1400) + _1348;
                                        float _1407 = ((-_1383) * _1404) - _1384;
                                        float _1415 = _1384 / _1404;
                                        float _1416 = ((_1348 * _1407) - (_1347 * (_1383 * _1384))) / ((_1349 * _1407) + (_1348 * _1404));
                                        float3 _1417 = float3(_1415, _1416, _1383);
                                        float3 _1432;
                                        if ((_1415 < _1416) && (_1415 < _1383))
                                        {
                                            _1432 = _1417.yxz;
                                        }
                                        else
                                        {
                                            float3 _1431;
                                            if ((_1383 < _1415) && (_1383 < _1416))
                                            {
                                                _1431 = _1417.xzy;
                                            }
                                            else
                                            {
                                                _1431 = _1417;
                                            }
                                            _1432 = _1431;
                                        }
                                        float _1447 = -_1432.y;
                                        float _1449 = sqrt(_1447 / _1432.z);
                                        float _1451 = sqrt(_1447 / _1432.x);
                                        float _1459 = (_1449 * _1451) * rsqrt((1.0 + (_1449 * _1449)) * (1.0 + (_1451 * _1451)));
                                        _1471 = float3(_1459 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1328 * _1324) / (_1328 - _1432.y), (_1329 * _1326) / (_1329 - _1432.y), 1.0) * transpose(float3x3(_1314, _1313, _1321))).z * 0.5) + 0.5, _1459) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    }
                                    float3 _1472 = _1229 * _900;
                                    float3 _1473 = _1231 * _900;
                                    float3 _1474 = _1233 * _900;
                                    float _1476 = dot(cross(_1473, _1474), _1472);
                                    bool _1477 = _1476 < 9.9999999747524270787835121154785e-07;
                                    float3 _1488;
                                    bool _1489;
                                    if (_874 && _1477)
                                    {
                                        _1488 = float3(0.0);
                                        _1489 = true;
                                    }
                                    else
                                    {
                                        bool _1484 = (_859 && _1477) && (_1476 > (-9.9999999747524270787835121154785e-07));
                                        _1488 = select(_625, float3(0.0), bool3(_1484));
                                        _1489 = _1484 ? true : false;
                                    }
                                    float3 _1709;
                                    if (_1489)
                                    {
                                        _1709 = _1488;
                                    }
                                    else
                                    {
                                        float _1492 = dot(_1473, _1473);
                                        float _1493 = dot(_1474, _1474);
                                        float _1494 = dot(_1473, _1474);
                                        float _1496 = _1492 * _1493;
                                        float _1549;
                                        float _1550;
                                        float3 _1551;
                                        float3 _1552;
                                        if ((abs(_1494) / sqrt(_1496)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1503 = _1492 + _1493;
                                            float _1508 = 2.0 * sqrt(((-_1494) * _1494) + _1496);
                                            float _1511 = 0.5 * sqrt(_1503 - _1508);
                                            float _1514 = 0.5 * sqrt(_1503 + _1508);
                                            float _1515 = _1511 + _1514;
                                            float _1516 = _1511 - _1514;
                                            float _1517 = _1515 * _1515;
                                            float _1518 = _1516 * _1516;
                                            float3 _1537;
                                            float3 _1538;
                                            if (_1492 > _1493)
                                            {
                                                float3 _1523 = _1473 * _1494;
                                                _1537 = _1523 + (_1474 * (_1518 - _1492));
                                                _1538 = _1523 + (_1474 * (_1517 - _1492));
                                            }
                                            else
                                            {
                                                float3 _1530 = _1474 * _1494;
                                                _1537 = _1530 + (_1473 * (_1518 - _1493));
                                                _1538 = _1530 + (_1473 * (_1517 - _1493));
                                            }
                                            _1549 = 1.0 / _1518;
                                            _1550 = 1.0 / _1517;
                                            _1551 = fast::normalize(_1537);
                                            _1552 = fast::normalize(_1538);
                                        }
                                        else
                                        {
                                            float _1543 = 1.0 / _1492;
                                            float _1544 = 1.0 / _1493;
                                            _1549 = _1544;
                                            _1550 = _1543;
                                            _1551 = _1474 * sqrt(_1544);
                                            _1552 = _1473 * sqrt(_1543);
                                        }
                                        float3 _1553 = cross(_1552, _1551);
                                        float3 _1559;
                                        if (dot(_1472, _1553) < 0.0)
                                        {
                                            _1559 = _1553 * (-1.0);
                                        }
                                        else
                                        {
                                            _1559 = _1553;
                                        }
                                        float _1560 = dot(_1559, _1472);
                                        float _1562 = dot(_1552, _1472) / _1560;
                                        float _1564 = dot(_1551, _1472) / _1560;
                                        float _1565 = _1560 * _1560;
                                        float _1566 = _1550 * _1565;
                                        float _1567 = _1549 * _1565;
                                        float _1568 = _1566 * _1567;
                                        float _1570 = 1.0 + (_1562 * _1562);
                                        float _1571 = _1564 * _1564;
                                        float4 _1581 = float4(_1568, ((_1568 * (_1570 + _1571)) - _1566) - _1567, (1.0 - (_1566 * _1570)) - (_1567 * (1.0 + _1571)), 1.0);
                                        float2 _1583 = _1581.yz * float2(0.3333333432674407958984375);
                                        float _1585 = _1583.y;
                                        float _1586 = _1583.x;
                                        float _1587 = -_1585;
                                        float _1589 = (_1587 * _1585) + _1586;
                                        float _1590 = -_1586;
                                        float _1592 = (_1590 * _1585) + _1568;
                                        float _1595 = dot(float2(_1585, _1590), float4(_1581.x, _1583.x, _1583.y, _1581.w).xy);
                                        float _1605 = sqrt(dot(float2(4.0 * _1589, -_1592), float3(_1589, _1592, _1595).zy));
                                        float _1608 = precise::atan2(_1605, -((((-2.0) * _1585) * _1589) + _1592)) * 0.3333333432674407958984375;
                                        float _1611 = 2.0 * sqrt(-_1589);
                                        float _1613 = _1611 * cos(_1608);
                                        float _1616 = _1611 * cos(_1608 + 2.0943334102630615234375);
                                        float _1621 = (((_1613 + _1616) > (2.0 * _1585)) ? _1613 : _1616) - _1585;
                                        float _1622 = -_1568;
                                        float _1624 = 2.0 * _1586;
                                        float _1630 = precise::atan2(_1568 * _1605, -((_1622 * _1592) + (_1624 * _1595))) * 0.3333333432674407958984375;
                                        float _1633 = 2.0 * sqrt(-_1595);
                                        float _1635 = _1633 * cos(_1630);
                                        float _1638 = _1633 * cos(_1630 + 2.0943334102630615234375);
                                        float _1642 = (((_1635 + _1638) < _1624) ? _1635 : _1638) + _1586;
                                        float _1645 = ((-_1621) * _1642) - _1622;
                                        float _1653 = _1622 / _1642;
                                        float _1654 = ((_1586 * _1645) - (_1585 * (_1621 * _1622))) / ((_1587 * _1645) + (_1586 * _1642));
                                        float3 _1655 = float3(_1653, _1654, _1621);
                                        float3 _1670;
                                        if ((_1653 < _1654) && (_1653 < _1621))
                                        {
                                            _1670 = _1655.yxz;
                                        }
                                        else
                                        {
                                            float3 _1669;
                                            if ((_1621 < _1653) && (_1621 < _1654))
                                            {
                                                _1669 = _1655.xzy;
                                            }
                                            else
                                            {
                                                _1669 = _1655;
                                            }
                                            _1670 = _1669;
                                        }
                                        float _1685 = -_1670.y;
                                        float _1687 = sqrt(_1685 / _1670.z);
                                        float _1689 = sqrt(_1685 / _1670.x);
                                        float _1697 = (_1687 * _1689) * rsqrt((1.0 + (_1687 * _1687)) * (1.0 + (_1689 * _1689)));
                                        _1709 = float3(_1697 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1566 * _1562) / (_1566 - _1670.y), (_1567 * _1564) / (_1567 - _1670.y), 1.0) * transpose(float3x3(_1552, _1551, _1559))).z * 0.5) + 0.5, _1697) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    }
                                    _1710 = _1471;
                                    _1711 = _1709;
                                    _1712 = _1471;
                                    _1713 = _1709;
                                }
                                else
                                {
                                    _1710 = float3(0.0);
                                    _1711 = _625;
                                    _1712 = _627;
                                    _1713 = float3(0.0);
                                }
                                _1714 = _1710;
                                _1715 = _1711;
                                _1716 = _1712;
                                _1717 = _1713;
                            }
                            _1726 = _1714;
                            _1727 = _1715;
                            _1728 = _1716;
                            _1729 = _1717 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _255), 0.0, 1.0)) * _893.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _893.y));
                        }
                        _1781 = _1726;
                        _1782 = _1727;
                        _1783 = _1728;
                        _1784 = _1729;
                    }
                    else
                    {
                        float3 _1731 = fast::normalize(_283 + _692);
                        float3 _1734 = float3(_833);
                        float3 _1735 = float3(fast::clamp(dot(_283, _1731), 0.0, 1.0));
                        float3 _1739 = _302 + (((_1735 * 2.0) * _1735) * _288);
                        float _1740 = _1739.x;
                        float3 _1741 = float3(1.0) - _1734;
                        float _1742 = _1741.x;
                        float3 _1753;
                        _1753.x = (_1734 * ((mix(1.0, _1740, (((_1742 * _1742) * _1742) * _1742) * _1742) * mix(1.0, _1740, _320)) * _301)).x;
                        float _1755 = fast::clamp(dot(_255, _1731), 0.0, 1.0);
                        float _1759 = (((_1755 * _329) - _1755) * _1755) + 1.0;
                        _1781 = _1753;
                        _1782 = _625;
                        _1783 = _627;
                        _1784 = (mix(PER_MATERIAL.MatSpecColor.xyz, _358, float3(powr(1.0 - fast::clamp(dot(_692, _1731), 0.0, 1.0), 5.0))) * ((_329 / (_1759 * _1759)) * (0.5 / ((_833 * _343) + (_295 * sqrt(((((-_833) * _329) + _833) * _833) + _329)))))) * _833;
                    }
                    _1790 = _618 + (_826 * _1781.x);
                    _1791 = _623 + (_1784 * _826);
                    _1792 = _1782;
                    _1793 = _1783;
                }
                else
                {
                    _1790 = _618;
                    _1791 = _623;
                    _1792 = _625;
                    _1793 = _627;
                }
                _619 = _1790;
                _624 = _1791;
                _626 = _1792;
                _628 = _1793;
            }
            else
            {
                _619 = _618;
                _624 = _623;
                _626 = _625;
                _628 = _627;
            }
            _622 = _621;
            _630 = _629;
            int _1796;
            int _1795 = _631;
            for (;;)
            {
                if (_630 < 8u)
                {
                    _1796 = int(spvFindLSB(_622 & ((_1795 < 31) ? (~((1u << (uint(_1795 + 1) & 31u)) - 1u)) : 0u)));
                    if (_1796 >= 0)
                    {
                        _632 = _1796;
                        break;
                    }
                    uint _1799 = _630 + 1u;
                    _1795 = _1796;
                    _622 = Fwd_TileLightMask.read(uint((_1799 + _385))).x;
                    _630 = _1799;
                    continue;
                }
                else
                {
                    _632 = _1795;
                    break;
                }
            }
            _618 = _619;
            _621 = _622;
            _623 = _624;
            _625 = _626;
            _627 = _628;
            _629 = _630;
            _631 = _632;
            continue;
        }
        float3 _643 = ((_618 * ((PER_MATERIAL.MatDifColor.xyz * _249.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _623) + _204;
        float4 _644 = float4(_643.x, _643.y, _643.z, _163.w);
        _644.w = fast::clamp(powr(((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
        _1816 = float4(_644.x, _644.y, _644.z, _644.w);
    }
    out.out_var_SV_Target0 = _1816;
    return out;
}

