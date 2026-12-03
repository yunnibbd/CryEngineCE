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
    float3 _0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m7_pad[64];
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
    float4 in_var_COLOR0 [[user(locn5)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1777;
    do
    {
        float3 _175 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _177 = dot(_175, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _201;
        if (_177)
        {
            float4 _186 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _187 = _186.xyz;
            _201 = _175 * precise::max((_187 * powr(precise::max(dot(_187, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.x - 1.0)).xyz * _186.w, float3(0.0)).xyz;
        }
        else
        {
            _201 = _175;
        }
        if (_177 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1777 = float4(_201.x, _201.y, _201.z, float4(0.0).w);
            break;
        }
        float4 _220 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _221 = float3(_220.y, _220.x, _158.z);
        float2 _222 = _220.yx;
        _221.z = sqrt(fast::clamp(1.0 + dot(_222, -_222), 0.0, 1.0));
        float4 _235 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _237 = PER_MATERIAL.MatSpecColor.w * _235.x;
        float4 _243 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _252 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _221);
        float2 _257 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _262 = _257 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _265 = int(_262.x);
        int _266 = int(_262.y);
        int3 _268 = int4(_265, _266, 0, 0).xyz;
        float3 _279 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_268.xy), uint(_268.z), 0).x);
        float3 _281 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _283 = fast::clamp(dot(_252, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _285 = 1.0 - precise::min(_237, 1.0);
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
        float _324 = 1.0 - _237;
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
        float3 _384 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _385 = -_384;
        float _387 = 6.0 - (_237 * 6.0);
        float _389 = fast::clamp(dot(_385, _252), 0.0, 1.0);
        float4 _393 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_389, _237), level(0.0));
        float3 _396 = mix(_393.xxx, _393.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _399 = Fwd_RandomRotations.read(uint2(uint2(_262)), 0u);
        float _400 = _399.w;
        float _402 = fast::clamp(1.0 - _400, 0.0, 1.0);
        float _405 = fast::clamp(1.0 - (_400 * 1.5), 0.0, 1.0);
        float _406 = _402 * _402;
        float _408 = precise::max(_405 * _405, 0.300000011920928955078125);
        float _413 = fast::clamp((powr(_389 + _408, _237) - 1.0) + _408, 0.0, 1.0);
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
                float3 _483 = Fwd_TiledLightsShadeInfo._m0[_457].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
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
            uint _637 = uint(_619) + (_617 * 32u);
            int _640 = int(Fwd_TiledLightsShadeInfo._m0[_637].lightType);
            float3 _651 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _652 = Fwd_TiledLightsShadeInfo._m0[_637].posRad.xyz - _651;
            float _655 = length(_652);
            if ((true && (_640 > 4)) && (_655 < Fwd_TiledLightsShadeInfo._m0[_637].posRad.w))
            {
                float3 _661 = fast::normalize(_652);
                float _670 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_637].posRad.w - _655) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_637].posRad.w), 0.0, 1.0);
                float _674 = 1.0 + (precise::max(_655 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_637].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_637].attenuationParams)[0]);
                float _677 = (_670 * _670) / (_674 * _674);
                float3 _678 = Fwd_TiledLightsShadeInfo._m0[_637].color.xyz * _677;
                float3 _775;
                bool _776;
                bool _777;
                if (_640 == 6)
                {
                    float3 _772;
                    bool _773;
                    bool _774;
                    if (_677 > 0.0)
                    {
                        float4 _736 = float4(_651, 1.0) * Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix;
                        float _737 = _736.w;
                        float2 _740 = _736.xy / float2(_737);
                        float _742 = _740.x;
                        float _743 = _740.y;
                        bool _749 = ((_737 < 0.0) || (precise::min(_742, _743) < 0.0)) || (precise::max(_742, _743) > 1.0);
                        float3 _766;
                        if (_749)
                        {
                            _766 = _678;
                        }
                        else
                        {
                            float3 _760 = float3(_742, _743, float(Fwd_TiledLightsShadeInfo._m0[_637].resIndex & 65535u));
                            _766 = _678 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _760.xy, uint(rint(_760.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_637].resIndex >> 16u) & 255u))).xxx;
                        }
                        _772 = _766;
                        _773 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_637].shadowParams)[0] > 0.0) ? true : false;
                        _774 = _749 ? true : false;
                    }
                    else
                    {
                        _772 = _678;
                        _773 = false;
                        _774 = false;
                    }
                    _775 = _772;
                    _776 = _773;
                    _777 = _774;
                }
                else
                {
                    bool _683 = _640 == 7;
                    bool _725;
                    if (_683)
                    {
                        float3 _686 = abs(_652);
                        float _687 = _686.x;
                        float _688 = _686.y;
                        float _690 = _686.z;
                        _725 = Fwd_TiledLightsShadeInfo._m0[_637].resIndex != uint((((int(_687 > _688) * int(_687 > _690)) * int(_652.x == _687)) + ((int(_687 <= _688) * int(_688 > _690)) * (2 + int(_652.y == _688)))) + ((int(_687 <= _690) * int(_688 <= _690)) * (4 + int(_652.z == _690))));
                    }
                    else
                    {
                        _725 = false;
                    }
                    _775 = _678;
                    _776 = _683 ? true : false;
                    _777 = _725;
                }
                float3 _1751;
                float3 _1752;
                if (!_777)
                {
                    float _792;
                    if (_776)
                    {
                        uint3 _787 = uint3(int3(_265, _266, int(Fwd_TiledLightsShadeInfo._m0[_637].shadowMaskIndex)));
                        _792 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_787.xy), uint(_787.z), 0u)).x;
                    }
                    else
                    {
                        _792 = 1.0;
                    }
                    float3 _793 = _775 * _792;
                    float _800 = fast::clamp(dot(_252, _661), 0.0, 1.0);
                    float3 _1744;
                    float3 _1745;
                    if (_640 == 8)
                    {
                        float _856 = float(Fwd_TiledLightsShadeInfo._m0[_637].resIndex & 65535u);
                        float3 _1742;
                        float3 _1743;
                        do
                        {
                            float3 _863 = float3(Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[0].z);
                            float3 _867 = float3(Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[1].z);
                            float3 _871 = float3(Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[2].z);
                            float3 _875 = float3(Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[3].z);
                            uint _877 = uint(Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[0].w);
                            bool _879 = Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[1].w != 0.0;
                            bool _881 = Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[2].w != 0.0;
                            float3 _891 = _863 - in.in_var_TEXCOORD3.xyz;
                            bool _893 = dot(_891, cross(_867 - _863, _875 - _863)) < 0.0;
                            bool _894 = !_879;
                            if (_893 && _894)
                            {
                                _1742 = float3(0.0);
                                _1743 = float3(0.0);
                                break;
                            }
                            float _900 = fast::clamp(dot(_252, _385), 0.0, 1.0);
                            float2 _905 = (float2(precise::max(_325, 0.0199999995529651641845703125), sqrt(1.0 - _900)) * 0.984375) + float2(0.0078125);
                            float4 _909 = LTCTex_1.sample(SampStateTrilinearClamp, _905, level(0.0));
                            float4 _913 = LTCTex_2.sample(SampStateTrilinearClamp, _905, level(0.0));
                            float3x3 _920 = float3x3(float3(_909.x, 0.0, _909.z), float3(0.0, 1.0, 0.0), float3(_909.y, 0.0, _909.w));
                            float3 _923 = fast::normalize(_385 - (_252 * _900));
                            float3 _924 = cross(_252, _923);
                            float3 _1732;
                            float3 _1733;
                            if (_877 == 1u)
                            {
                                float3x3 _1422 = float3x3(_923, _924, _252);
                                float3x3 _1423 = _1422 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1424 = _891 * _1423;
                                float3 _1425 = _867 - in.in_var_TEXCOORD3.xyz;
                                float3 _1426 = _1425 * _1423;
                                float3 _1427 = _871 - in.in_var_TEXCOORD3.xyz;
                                float3 _1429 = _875 - in.in_var_TEXCOORD3.xyz;
                                float3 _1430 = _1429 * _1423;
                                float3 _1473;
                                if (_881)
                                {
                                    float3 _1433 = _1426 - _1424;
                                    float3 _1434 = _1430 - _1424;
                                    float3 _1435 = cross(_1433, _1434);
                                    float _1436 = dot(_1435, _1435);
                                    float _1437 = dot(_1435, _1424);
                                    float3 _1441 = ((_1435 * _1437) / float3(_1436)) - _1424;
                                    float _1442 = dot(_1433, _1434);
                                    float _1444 = 1.0 / dot(_1433, _1433);
                                    float3 _1447 = _1434 - ((_1433 * _1442) * _1444);
                                    float _1450 = dot(_1447, _1441) / dot(_1447, _1447);
                                    float3 _1465 = float3(float2(0.125) + (float2((dot(_1433, _1441) * _1444) - ((_1442 * _1444) * _1450), _1450) * 0.75), _856);
                                    _1473 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1465.xy, uint(rint(_1465.z)), level(log(2048.0 * (abs(_1437) / powr(_1436, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1473 = float3(1.0);
                                }
                                float3 _1474 = fast::normalize(_1424);
                                float3 _1475 = fast::normalize(_1426);
                                float3 _1476 = fast::normalize(_1427 * _1423);
                                float3 _1477 = fast::normalize(_1430);
                                float _1478 = dot(_1474, _1475);
                                float _1479 = abs(_1478);
                                float _1487 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1479)) * _1479)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1479) * _1479));
                                float _1498 = dot(_1475, _1476);
                                float _1499 = abs(_1498);
                                float _1507 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1499)) * _1499)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1499) * _1499));
                                float _1519 = dot(_1476, _1477);
                                float _1520 = abs(_1519);
                                float _1528 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1520)) * _1520)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1520) * _1520));
                                float _1540 = dot(_1477, _1474);
                                float _1541 = abs(_1540);
                                float _1549 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1541)) * _1541)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1541) * _1541));
                                float3 _1560 = (((cross(_1474, _1475) * ((_1478 > 0.0) ? _1487 : ((0.5 * rsqrt(precise::max(1.0 - (_1478 * _1478), 1.0000000116860974230803549289703e-07))) - _1487))) + (cross(_1475, _1476) * ((_1498 > 0.0) ? _1507 : ((0.5 * rsqrt(precise::max(1.0 - (_1498 * _1498), 1.0000000116860974230803549289703e-07))) - _1507)))) + (cross(_1476, _1477) * ((_1519 > 0.0) ? _1528 : ((0.5 * rsqrt(precise::max(1.0 - (_1519 * _1519), 1.0000000116860974230803549289703e-07))) - _1528)))) + (cross(_1477, _1474) * ((_1540 > 0.0) ? _1549 : ((0.5 * rsqrt(precise::max(1.0 - (_1540 * _1540), 1.0000000116860974230803549289703e-07))) - _1549)));
                                float _1561 = length(_1560);
                                float3x3 _1579 = _1422 * _920;
                                float3 _1580 = _891 * _1579;
                                float3 _1581 = _1425 * _1579;
                                float3 _1583 = _1429 * _1579;
                                float3 _1626;
                                if (_881)
                                {
                                    float3 _1586 = _1581 - _1580;
                                    float3 _1587 = _1583 - _1580;
                                    float3 _1588 = cross(_1586, _1587);
                                    float _1589 = dot(_1588, _1588);
                                    float _1590 = dot(_1588, _1580);
                                    float3 _1594 = ((_1588 * _1590) / float3(_1589)) - _1580;
                                    float _1595 = dot(_1586, _1587);
                                    float _1597 = 1.0 / dot(_1586, _1586);
                                    float3 _1600 = _1587 - ((_1586 * _1595) * _1597);
                                    float _1603 = dot(_1600, _1594) / dot(_1600, _1600);
                                    float3 _1618 = float3(float2(0.125) + (float2((dot(_1586, _1594) * _1597) - ((_1595 * _1597) * _1603), _1603) * 0.75), _856);
                                    _1626 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1618.xy, uint(rint(_1618.z)), level(log(2048.0 * (abs(_1590) / powr(_1589, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1626 = float3(1.0);
                                }
                                float3 _1627 = fast::normalize(_1580);
                                float3 _1628 = fast::normalize(_1581);
                                float3 _1629 = fast::normalize(_1427 * _1579);
                                float3 _1630 = fast::normalize(_1583);
                                float _1631 = dot(_1627, _1628);
                                float _1632 = abs(_1631);
                                float _1640 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1632)) * _1632)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1632) * _1632));
                                float _1651 = dot(_1628, _1629);
                                float _1652 = abs(_1651);
                                float _1660 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1652)) * _1652)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1652) * _1652));
                                float _1672 = dot(_1629, _1630);
                                float _1673 = abs(_1672);
                                float _1681 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1673)) * _1673)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1673) * _1673));
                                float _1693 = dot(_1630, _1627);
                                float _1694 = abs(_1693);
                                float _1702 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1694)) * _1694)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1694) * _1694));
                                float3 _1713 = (((cross(_1627, _1628) * ((_1631 > 0.0) ? _1640 : ((0.5 * rsqrt(precise::max(1.0 - (_1631 * _1631), 1.0000000116860974230803549289703e-07))) - _1640))) + (cross(_1628, _1629) * ((_1651 > 0.0) ? _1660 : ((0.5 * rsqrt(precise::max(1.0 - (_1651 * _1651), 1.0000000116860974230803549289703e-07))) - _1660)))) + (cross(_1629, _1630) * ((_1672 > 0.0) ? _1681 : ((0.5 * rsqrt(precise::max(1.0 - (_1672 * _1672), 1.0000000116860974230803549289703e-07))) - _1681)))) + (cross(_1630, _1627) * ((_1693 > 0.0) ? _1702 : ((0.5 * rsqrt(precise::max(1.0 - (_1693 * _1693), 1.0000000116860974230803549289703e-07))) - _1702)));
                                float _1714 = length(_1713);
                                float _1715 = _1713.z;
                                _1732 = float3(_1561 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_893 ? (-_1560.z) : _1560.z) / _1561) * 0.5) + 0.5, _1561) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1473;
                                _1733 = float3(_1714 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_893 ? (-_1715) : _1715) / _1714) * 0.5) + 0.5, _1714) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1626;
                            }
                            else
                            {
                                float3 _1420;
                                float3 _1421;
                                if (_877 == 2u)
                                {
                                    float3 _943;
                                    float3 _945;
                                    float3 _947;
                                    float3 _1182;
                                    do
                                    {
                                        float3x3 _936 = float3x3(_923, _924, _252);
                                        float3 _937 = _891 * _936;
                                        float3 _939 = (_867 - in.in_var_TEXCOORD3.xyz) * _936;
                                        float3 _941 = (_871 - in.in_var_TEXCOORD3.xyz) * _936;
                                        _943 = (_937 + _941) * 0.5;
                                        _945 = (_939 - _941) * 0.5;
                                        _947 = (_939 - _937) * 0.5;
                                        float3 _948 = _943 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _949 = _945 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _950 = _947 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _952 = dot(cross(_949, _950), _948);
                                        bool _953 = _952 < 9.9999999747524270787835121154785e-07;
                                        if (_894 && _953)
                                        {
                                            _1182 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_879 && _953) && (_952 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1182 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _963 = dot(_949, _949);
                                        float _964 = dot(_950, _950);
                                        float _965 = dot(_949, _950);
                                        float _967 = _963 * _964;
                                        float _1020;
                                        float _1021;
                                        float3 _1022;
                                        float3 _1023;
                                        if ((abs(_965) / sqrt(_967)) > 0.001000000047497451305389404296875)
                                        {
                                            float _980 = _963 + _964;
                                            float _985 = 2.0 * sqrt(((-_965) * _965) + _967);
                                            float _988 = 0.5 * sqrt(_980 - _985);
                                            float _991 = 0.5 * sqrt(_980 + _985);
                                            float _992 = _988 + _991;
                                            float _993 = _988 - _991;
                                            float _994 = _992 * _992;
                                            float _995 = _993 * _993;
                                            float3 _1014;
                                            float3 _1015;
                                            if (_963 > _964)
                                            {
                                                float3 _1007 = _949 * _965;
                                                _1014 = _1007 + (_950 * (_995 - _963));
                                                _1015 = _1007 + (_950 * (_994 - _963));
                                            }
                                            else
                                            {
                                                float3 _1000 = _950 * _965;
                                                _1014 = _1000 + (_949 * (_995 - _964));
                                                _1015 = _1000 + (_949 * (_994 - _964));
                                            }
                                            _1020 = 1.0 / _995;
                                            _1021 = 1.0 / _994;
                                            _1022 = fast::normalize(_1014);
                                            _1023 = fast::normalize(_1015);
                                        }
                                        else
                                        {
                                            float _974 = 1.0 / _963;
                                            float _975 = 1.0 / _964;
                                            _1020 = _975;
                                            _1021 = _974;
                                            _1022 = _950 * sqrt(_975);
                                            _1023 = _949 * sqrt(_974);
                                        }
                                        float3 _1024 = cross(_1023, _1022);
                                        float3 _1030;
                                        if (dot(_948, _1024) < 0.0)
                                        {
                                            _1030 = _1024 * (-1.0);
                                        }
                                        else
                                        {
                                            _1030 = _1024;
                                        }
                                        float _1031 = dot(_1030, _948);
                                        float _1033 = dot(_1023, _948) / _1031;
                                        float _1035 = dot(_1022, _948) / _1031;
                                        float _1036 = _1031 * _1031;
                                        float _1037 = _1021 * _1036;
                                        float _1038 = _1020 * _1036;
                                        float _1039 = _1037 * _1038;
                                        float _1041 = 1.0 + (_1033 * _1033);
                                        float _1042 = _1035 * _1035;
                                        float4 _1052 = float4(_1039, ((_1039 * (_1041 + _1042)) - _1037) - _1038, (1.0 - (_1037 * _1041)) - (_1038 * (1.0 + _1042)), 1.0);
                                        float2 _1054 = _1052.yz * float2(0.3333333432674407958984375);
                                        float _1056 = _1054.y;
                                        float _1057 = _1054.x;
                                        float _1058 = -_1056;
                                        float _1060 = (_1058 * _1056) + _1057;
                                        float _1061 = -_1057;
                                        float _1063 = (_1061 * _1056) + _1039;
                                        float _1066 = dot(float2(_1056, _1061), float4(_1052.x, _1054.x, _1054.y, _1052.w).xy);
                                        float _1076 = sqrt(dot(float2(4.0 * _1060, -_1063), float3(_1060, _1063, _1066).zy));
                                        float _1079 = precise::atan2(_1076, -((((-2.0) * _1056) * _1060) + _1063)) * 0.3333333432674407958984375;
                                        float _1082 = 2.0 * sqrt(-_1060);
                                        float _1084 = _1082 * cos(_1079);
                                        float _1087 = _1082 * cos(_1079 + 2.0943334102630615234375);
                                        float _1092 = (((_1084 + _1087) > (2.0 * _1056)) ? _1084 : _1087) - _1056;
                                        float _1093 = -_1039;
                                        float _1095 = 2.0 * _1057;
                                        float _1101 = precise::atan2(_1039 * _1076, -((_1093 * _1063) + (_1095 * _1066))) * 0.3333333432674407958984375;
                                        float _1104 = 2.0 * sqrt(-_1066);
                                        float _1106 = _1104 * cos(_1101);
                                        float _1109 = _1104 * cos(_1101 + 2.0943334102630615234375);
                                        float _1113 = (((_1106 + _1109) < _1095) ? _1106 : _1109) + _1057;
                                        float _1116 = ((-_1092) * _1113) - _1093;
                                        float _1124 = _1093 / _1113;
                                        float _1125 = ((_1057 * _1116) - (_1056 * (_1092 * _1093))) / ((_1058 * _1116) + (_1057 * _1113));
                                        float3 _1126 = float3(_1124, _1125, _1092);
                                        float3 _1141;
                                        if ((_1124 < _1125) && (_1124 < _1092))
                                        {
                                            _1141 = _1126.yxz;
                                        }
                                        else
                                        {
                                            float3 _1139;
                                            if ((_1092 < _1124) && (_1092 < _1125))
                                            {
                                                _1139 = _1126.xzy;
                                            }
                                            else
                                            {
                                                _1139 = _1126;
                                            }
                                            _1141 = _1139;
                                        }
                                        float _1156 = -_1141.y;
                                        float _1158 = sqrt(_1156 / _1141.z);
                                        float _1160 = sqrt(_1156 / _1141.x);
                                        float _1168 = (_1158 * _1160) * rsqrt((1.0 + (_1158 * _1158)) * (1.0 + (_1160 * _1160)));
                                        _1182 = float3(_1168 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1037 * _1033) / (_1037 - _1141.y), (_1038 * _1035) / (_1038 - _1141.y), 1.0) * transpose(float3x3(_1023, _1022, _1030))).z * 0.5) + 0.5, _1168) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1419;
                                    do
                                    {
                                        float3 _1185 = _943 * _920;
                                        float3 _1186 = _945 * _920;
                                        float3 _1187 = _947 * _920;
                                        float _1189 = dot(cross(_1186, _1187), _1185);
                                        bool _1190 = _1189 < 9.9999999747524270787835121154785e-07;
                                        if (_894 && _1190)
                                        {
                                            _1419 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_879 && _1190) && (_1189 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1419 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1200 = dot(_1186, _1186);
                                        float _1201 = dot(_1187, _1187);
                                        float _1202 = dot(_1186, _1187);
                                        float _1204 = _1200 * _1201;
                                        float _1257;
                                        float _1258;
                                        float3 _1259;
                                        float3 _1260;
                                        if ((abs(_1202) / sqrt(_1204)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1217 = _1200 + _1201;
                                            float _1222 = 2.0 * sqrt(((-_1202) * _1202) + _1204);
                                            float _1225 = 0.5 * sqrt(_1217 - _1222);
                                            float _1228 = 0.5 * sqrt(_1217 + _1222);
                                            float _1229 = _1225 + _1228;
                                            float _1230 = _1225 - _1228;
                                            float _1231 = _1229 * _1229;
                                            float _1232 = _1230 * _1230;
                                            float3 _1251;
                                            float3 _1252;
                                            if (_1200 > _1201)
                                            {
                                                float3 _1244 = _1186 * _1202;
                                                _1251 = _1244 + (_1187 * (_1232 - _1200));
                                                _1252 = _1244 + (_1187 * (_1231 - _1200));
                                            }
                                            else
                                            {
                                                float3 _1237 = _1187 * _1202;
                                                _1251 = _1237 + (_1186 * (_1232 - _1201));
                                                _1252 = _1237 + (_1186 * (_1231 - _1201));
                                            }
                                            _1257 = 1.0 / _1232;
                                            _1258 = 1.0 / _1231;
                                            _1259 = fast::normalize(_1251);
                                            _1260 = fast::normalize(_1252);
                                        }
                                        else
                                        {
                                            float _1211 = 1.0 / _1200;
                                            float _1212 = 1.0 / _1201;
                                            _1257 = _1212;
                                            _1258 = _1211;
                                            _1259 = _1187 * sqrt(_1212);
                                            _1260 = _1186 * sqrt(_1211);
                                        }
                                        float3 _1261 = cross(_1260, _1259);
                                        float3 _1267;
                                        if (dot(_1185, _1261) < 0.0)
                                        {
                                            _1267 = _1261 * (-1.0);
                                        }
                                        else
                                        {
                                            _1267 = _1261;
                                        }
                                        float _1268 = dot(_1267, _1185);
                                        float _1270 = dot(_1260, _1185) / _1268;
                                        float _1272 = dot(_1259, _1185) / _1268;
                                        float _1273 = _1268 * _1268;
                                        float _1274 = _1258 * _1273;
                                        float _1275 = _1257 * _1273;
                                        float _1276 = _1274 * _1275;
                                        float _1278 = 1.0 + (_1270 * _1270);
                                        float _1279 = _1272 * _1272;
                                        float4 _1289 = float4(_1276, ((_1276 * (_1278 + _1279)) - _1274) - _1275, (1.0 - (_1274 * _1278)) - (_1275 * (1.0 + _1279)), 1.0);
                                        float2 _1291 = _1289.yz * float2(0.3333333432674407958984375);
                                        float _1293 = _1291.y;
                                        float _1294 = _1291.x;
                                        float _1295 = -_1293;
                                        float _1297 = (_1295 * _1293) + _1294;
                                        float _1298 = -_1294;
                                        float _1300 = (_1298 * _1293) + _1276;
                                        float _1303 = dot(float2(_1293, _1298), float4(_1289.x, _1291.x, _1291.y, _1289.w).xy);
                                        float _1313 = sqrt(dot(float2(4.0 * _1297, -_1300), float3(_1297, _1300, _1303).zy));
                                        float _1316 = precise::atan2(_1313, -((((-2.0) * _1293) * _1297) + _1300)) * 0.3333333432674407958984375;
                                        float _1319 = 2.0 * sqrt(-_1297);
                                        float _1321 = _1319 * cos(_1316);
                                        float _1324 = _1319 * cos(_1316 + 2.0943334102630615234375);
                                        float _1329 = (((_1321 + _1324) > (2.0 * _1293)) ? _1321 : _1324) - _1293;
                                        float _1330 = -_1276;
                                        float _1332 = 2.0 * _1294;
                                        float _1338 = precise::atan2(_1276 * _1313, -((_1330 * _1300) + (_1332 * _1303))) * 0.3333333432674407958984375;
                                        float _1341 = 2.0 * sqrt(-_1303);
                                        float _1343 = _1341 * cos(_1338);
                                        float _1346 = _1341 * cos(_1338 + 2.0943334102630615234375);
                                        float _1350 = (((_1343 + _1346) < _1332) ? _1343 : _1346) + _1294;
                                        float _1353 = ((-_1329) * _1350) - _1330;
                                        float _1361 = _1330 / _1350;
                                        float _1362 = ((_1294 * _1353) - (_1293 * (_1329 * _1330))) / ((_1295 * _1353) + (_1294 * _1350));
                                        float3 _1363 = float3(_1361, _1362, _1329);
                                        float3 _1378;
                                        if ((_1361 < _1362) && (_1361 < _1329))
                                        {
                                            _1378 = _1363.yxz;
                                        }
                                        else
                                        {
                                            float3 _1376;
                                            if ((_1329 < _1361) && (_1329 < _1362))
                                            {
                                                _1376 = _1363.xzy;
                                            }
                                            else
                                            {
                                                _1376 = _1363;
                                            }
                                            _1378 = _1376;
                                        }
                                        float _1393 = -_1378.y;
                                        float _1395 = sqrt(_1393 / _1378.z);
                                        float _1397 = sqrt(_1393 / _1378.x);
                                        float _1405 = (_1395 * _1397) * rsqrt((1.0 + (_1395 * _1395)) * (1.0 + (_1397 * _1397)));
                                        _1419 = float3(_1405 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1274 * _1270) / (_1274 - _1378.y), (_1275 * _1272) / (_1275 - _1378.y), 1.0) * transpose(float3x3(_1260, _1259, _1267))).z * 0.5) + 0.5, _1405) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1420 = _1182;
                                    _1421 = _1419;
                                }
                                else
                                {
                                    _1420 = float3(0.0);
                                    _1421 = float3(0.0);
                                }
                                _1732 = _1420;
                                _1733 = _1421;
                            }
                            _1742 = _1732;
                            _1743 = _1733 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_637].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _252), 0.0, 1.0)) * _913.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _913.y));
                            break;
                        } while(false);
                        _1744 = _1742;
                        _1745 = _1743;
                    }
                    else
                    {
                        float3 _806 = fast::normalize(_281 + _661);
                        float3 _809 = float3(_800);
                        float3 _810 = float3(fast::clamp(dot(_281, _806), 0.0, 1.0));
                        float3 _814 = _300 + (((_810 * 2.0) * _810) * _286);
                        float _815 = _814.x;
                        float3 _816 = float3(1.0) - _809;
                        float _817 = _816.x;
                        float3 _828;
                        _828.x = (_809 * ((mix(1.0, _815, (((_817 * _817) * _817) * _817) * _817) * mix(1.0, _815, _318)) * _299)).x;
                        float _830 = fast::clamp(dot(_252, _806), 0.0, 1.0);
                        float _834 = (((_830 * _327) - _830) * _830) + 1.0;
                        _1744 = _828;
                        _1745 = (mix(PER_MATERIAL.MatSpecColor.xyz, _356, float3(powr(1.0 - fast::clamp(dot(_661, _806), 0.0, 1.0), 5.0))) * ((_327 / (_834 * _834)) * (0.5 / ((_800 * _341) + (_293 * sqrt(((((-_800) * _327) + _800) * _800) + _327)))))) * _800;
                    }
                    _1751 = _613 + (_1745 * _793);
                    _1752 = _615 + (_793 * _1744.x);
                }
                else
                {
                    _1751 = _613;
                    _1752 = _615;
                }
                _614 = _1751;
                _616 = _1752;
            }
            else
            {
                _614 = _613;
                _616 = _615;
            }
            _611 = _610;
            _618 = _617;
            int _1755;
            uint _1757;
            uint _1758;
            int _1754 = _619;
            for (;;)
            {
                if (_618 < 8u)
                {
                    _1755 = int(spvFindLSB(_611 & uint((_1754 < 31) ? (~((1 << ((_1754 + 1) & 31)) - 1)) : 0)));
                    if (_1755 >= 0)
                    {
                        _620 = _1755;
                        break;
                    }
                    _1758 = _618 + 1u;
                    _1757 = Fwd_TileLightMask._m0[_1758 + _383];
                    _1754 = _1755;
                    _611 = _1757;
                    _618 = _1758;
                    continue;
                }
                else
                {
                    _620 = _1754;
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
        float3 _631 = ((_615 * (((PER_MATERIAL.MatDifColor.xyz * _243.xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _613) + _201;
        float4 _632 = float4(_631.x, _631.y, _631.z, float4(0.0).w);
        _632.w = 1.0;
        _1777 = float4(_632.x, _632.y, _632.z, _632.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1777;
    return out;
}

