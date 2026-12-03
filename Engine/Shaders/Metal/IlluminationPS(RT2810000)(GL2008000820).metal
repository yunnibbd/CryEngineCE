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
    float3 _0EmittanceMapGamma_1_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m7_pad[64];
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
    float4 in_var_COLOR0 [[user(locn5)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> DecalOpacityTex [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], texture_buffer<uint> Fwd_TileLightMask [[texture(13)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1804;
    do
    {
        float3 _176 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _178 = dot(_176, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _202;
        if (_178)
        {
            float4 _187 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _188 = _187.xyz;
            _202 = _176 * precise::max((_188 * powr(precise::max(dot(_188, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.x - 1.0)).xyz * _187.w, float3(0.0)).xyz;
        }
        else
        {
            _202 = _176;
        }
        if (_178 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1804 = float4(_202.x, _202.y, _202.z, float4(0.0).w);
            break;
        }
        float4 _221 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _222 = float3(_221.y, _221.x, _159.z);
        float2 _223 = _221.yx;
        _222.z = sqrt(fast::clamp(1.0 + dot(_223, -_223), 0.0, 1.0));
        float4 _236 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _238 = PER_MATERIAL.MatSpecColor.w * _236.x;
        float4 _244 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _253 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _222);
        float2 _258 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _263 = _258 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _266 = int(_263.x);
        int _267 = int(_263.y);
        int3 _269 = int4(_266, _267, 0, 0).xyz;
        float3 _280 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_269.xy), uint(_269.z), 0).x);
        float3 _282 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _284 = fast::clamp(dot(_253, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _286 = 1.0 - precise::min(_238, 1.0);
        float _287 = _286 * _286;
        float3 _289 = fast::normalize(_282 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _293 = abs(dot(_253, _282));
        float _294 = _293 + 9.9999997473787516355514526367188e-06;
        float3 _295 = float3(_284);
        float3 _297 = float3(fast::clamp(dot(_282, _289), 0.0, 1.0));
        float _300 = mix(1.0, 0.662251651287078857421875, _287);
        float3 _301 = float3(0.5 * _287);
        float3 _305 = _301 + (((_297 * 2.0) * _297) * _287);
        float _306 = _305.x;
        float3 _307 = float3(1.0) - _295;
        float _308 = _307.x;
        float3 _314 = float3(1.0) - precise::max(float3(_294), float3(0.100000001490116119384765625));
        float _315 = _314.x;
        float _319 = (((_315 * _315) * _315) * _315) * _315;
        float _325 = 1.0 - _238;
        float _326 = _325 * _325;
        float _327 = precise::max(_326, 0.001000000047497451305389404296875);
        float _328 = _327 * _327;
        float _330 = fast::clamp(dot(_253, _289), 0.0, 1.0);
        float _334 = (((_330 * _328) - _330) * _330) + 1.0;
        float _342 = sqrt((((((-9.9999997473787516355514526367188e-06) - _293) * _328) + _294) * _294) + _328);
        float3 _357 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _371 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _373 = _371.x;
        uint _384 = ((uint(_258.y * float(_371.y)) * _373) + uint(_258.x * float(_373))) * 8u;
        float3 _385 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _386 = -_385;
        float _388 = 6.0 - (_238 * 6.0);
        float _390 = fast::clamp(dot(_386, _253), 0.0, 1.0);
        float4 _394 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_390, _238), level(0.0));
        float3 _397 = mix(_394.xxx, _394.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _400 = Fwd_RandomRotations.read(uint2(uint2(_263)), 0u);
        float _401 = _400.w;
        float _403 = fast::clamp(1.0 - _401, 0.0, 1.0);
        float _406 = fast::clamp(1.0 - (_401 * 1.5), 0.0, 1.0);
        float _407 = _403 * _403;
        float _409 = precise::max(_406 * _406, 0.300000011920928955078125);
        float _414 = fast::clamp((powr(_390 + _409, _238) - 1.0) + _409, 0.0, 1.0);
        uint4 _416 = Fwd_TileLightMask.read(uint(_384));
        uint _417 = _416.x;
        float3 _419;
        float3 _422;
        _419 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _357, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _289), 0.0, 1.0), 5.0))) * ((_328 / (_334 * _334)) * (0.5 / ((_284 * _342) + (_294 * sqrt(((((-_284) * _328) + _284) * _284) + _328)))))) * _284) * _280;
        _422 = _280 * (_295 * ((mix(1.0, _306, (((_308 * _308) * _308) * _308) * _308) * mix(1.0, _306, _319)) * _300)).x;
        float3 _420;
        float3 _423;
        float _425;
        int _427;
        uint _429;
        uint _431;
        int _434;
        float _424 = 0.0;
        int _426 = -1;
        uint _428 = _417;
        uint _430 = 0u;
        for (;;)
        {
            _434 = _426;
            _429 = _428;
            _431 = _430;
            int _435;
            uint _437;
            uint _438;
            for (;;)
            {
                if (_431 < 8u)
                {
                    _435 = int(spvFindLSB(_429 & uint((_434 < 31) ? (~((1 << ((_434 + 1) & 31)) - 1)) : 0)));
                    if (_435 >= 0)
                    {
                        _427 = _435;
                        break;
                    }
                    _438 = _431 + 1u;
                    _437 = Fwd_TileLightMask.read(uint((_438 + _384))).x;
                    _434 = _435;
                    _429 = _437;
                    _431 = _438;
                    continue;
                }
                else
                {
                    _427 = _434;
                    break;
                }
            }
            uint _460 = uint(_427) + (_431 * 32u);
            int _463 = int(Fwd_TiledLightsShadeInfo._m0[_460].lightType);
            if ((_427 < 0) || (_463 > 4))
            {
                break;
            }
            if (((_463 == 1) && (_424 < 1.0)) && true)
            {
                float3 _486 = Fwd_TiledLightsShadeInfo._m0[_460].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _490 = dot(Fwd_TiledLightsShadeInfo._m0[_460].projectorMatrix[0u].xyz, _486);
                float _494 = dot(Fwd_TiledLightsShadeInfo._m0[_460].projectorMatrix[1u].xyz, _486);
                float _498 = dot(Fwd_TiledLightsShadeInfo._m0[_460].projectorMatrix[2u].xyz, _486);
                float3 _499 = float3(_490, _494, _498);
                float3 _610;
                float3 _611;
                float _612;
                if (((abs(_490) < 1.0) && (abs(_494) < 1.0)) && (abs(_498) < 1.0))
                {
                    float3 _510 = _499 * _499;
                    float3 _511 = _510.yzx;
                    float3 _512 = _510.zxy;
                    float3 _525 = (_499 * sqrt((float3(1.0) - ((_511 + _512) * 0.5)) + ((_511 * _512) * 0.3333333432674407958984375))) * 1.0;
                    float _531 = fast::clamp(fast::clamp(1.0 + dot(_525, -_525), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_460].attenuationParams)[1], 0.0, 1.0);
                    float _547 = (1.0 - _424) * (((_531 * _531) * (3.0 - (2.0 * _531))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_460].attenuationParams)[0]);
                    float _549 = float(Fwd_TiledLightsShadeInfo._m0[_460].resIndex & 65535u);
                    float4 _553 = float4(_253, _549);
                    float3 _563 = Fwd_TiledLightsShadeInfo._m0[_460].color.xyz * _547;
                    float3 _574 = fast::normalize(reflect(_385, _253));
                    float3 _580 = select((_486 + Fwd_TiledLightsShadeInfo._m0[_460].shadowMatrix[0u].xyz) / _574, (_486 + Fwd_TiledLightsShadeInfo._m0[_460].shadowMatrix[1u].xyz) / _574, _574 > float3(0.0));
                    float4 _593 = float4((-_486) + (_574 * precise::min(precise::min(_580.x, _580.y), _580.z)), _549);
                    float4 _597 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _593.xyz, uint(rint(_593.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_460].resIndex >> 24u) & 255u), _388)));
                    _610 = _419 + ((((float3(_597.xyz) * _397).xyz * _563) * _414) * Fwd_TiledLightsShadeInfo._m0[_460].color.w);
                    _611 = _422 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _553.xyz, uint(rint(_553.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_460].resIndex >> 16u) & 255u))).xyz).xyz * _563) * _407);
                    _612 = _424 + _547;
                }
                else
                {
                    _610 = _419;
                    _611 = _422;
                    _612 = _424;
                }
                _420 = _610;
                _423 = _611;
                _425 = _612;
            }
            else
            {
                _420 = _419;
                _423 = _422;
                _425 = _424;
            }
            _419 = _420;
            _422 = _423;
            _424 = _425;
            _426 = _427;
            _428 = _429;
            _430 = _431;
            continue;
        }
        float3 _616;
        float3 _618;
        _616 = _419;
        _618 = _422;
        uint _614;
        float3 _617;
        float3 _619;
        uint _621;
        int _623;
        uint _613 = _429;
        uint _620 = _431;
        int _622 = _427;
        for (;;)
        {
            if (_622 < 0)
            {
                break;
            }
            uint _663 = uint(_622) + (_620 * 32u);
            int _666 = int(Fwd_TiledLightsShadeInfo._m0[_663].lightType);
            float3 _677 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _678 = Fwd_TiledLightsShadeInfo._m0[_663].posRad.xyz - _677;
            float _681 = length(_678);
            if ((true && (_666 > 4)) && (_681 < Fwd_TiledLightsShadeInfo._m0[_663].posRad.w))
            {
                float3 _687 = fast::normalize(_678);
                float _696 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_663].posRad.w - _681) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_663].posRad.w), 0.0, 1.0);
                float _700 = 1.0 + (precise::max(_681 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_663].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_663].attenuationParams)[0]);
                float _703 = (_696 * _696) / (_700 * _700);
                float3 _704 = Fwd_TiledLightsShadeInfo._m0[_663].color.xyz * _703;
                float3 _801;
                bool _802;
                bool _803;
                if (_666 == 6)
                {
                    float3 _798;
                    bool _799;
                    bool _800;
                    if (_703 > 0.0)
                    {
                        float4 _762 = float4(_677, 1.0) * Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix;
                        float _763 = _762.w;
                        float2 _766 = _762.xy / float2(_763);
                        float _768 = _766.x;
                        float _769 = _766.y;
                        bool _775 = ((_763 < 0.0) || (precise::min(_768, _769) < 0.0)) || (precise::max(_768, _769) > 1.0);
                        float3 _792;
                        if (_775)
                        {
                            _792 = _704;
                        }
                        else
                        {
                            float3 _786 = float3(_768, _769, float(Fwd_TiledLightsShadeInfo._m0[_663].resIndex & 65535u));
                            _792 = _704 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _786.xy, uint(rint(_786.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_663].resIndex >> 16u) & 255u))).xxx;
                        }
                        _798 = _792;
                        _799 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_663].shadowParams)[0] > 0.0) ? true : false;
                        _800 = _775 ? true : false;
                    }
                    else
                    {
                        _798 = _704;
                        _799 = false;
                        _800 = false;
                    }
                    _801 = _798;
                    _802 = _799;
                    _803 = _800;
                }
                else
                {
                    bool _709 = _666 == 7;
                    bool _751;
                    if (_709)
                    {
                        float3 _712 = abs(_678);
                        float _713 = _712.x;
                        float _714 = _712.y;
                        float _716 = _712.z;
                        _751 = Fwd_TiledLightsShadeInfo._m0[_663].resIndex != uint((((int(_713 > _714) * int(_713 > _716)) * int(_678.x == _713)) + ((int(_713 <= _714) * int(_714 > _716)) * (2 + int(_678.y == _714)))) + ((int(_713 <= _716) * int(_714 <= _716)) * (4 + int(_678.z == _716))));
                    }
                    else
                    {
                        _751 = false;
                    }
                    _801 = _704;
                    _802 = _709 ? true : false;
                    _803 = _751;
                }
                float3 _1777;
                float3 _1778;
                if (!_803)
                {
                    float _818;
                    if (_802)
                    {
                        uint3 _813 = uint3(int3(_266, _267, int(Fwd_TiledLightsShadeInfo._m0[_663].shadowMaskIndex)));
                        _818 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_813.xy), uint(_813.z), 0u)).x;
                    }
                    else
                    {
                        _818 = 1.0;
                    }
                    float3 _819 = _801 * _818;
                    float _826 = fast::clamp(dot(_253, _687), 0.0, 1.0);
                    float3 _1770;
                    float3 _1771;
                    if (_666 == 8)
                    {
                        float _882 = float(Fwd_TiledLightsShadeInfo._m0[_663].resIndex & 65535u);
                        float3 _1768;
                        float3 _1769;
                        do
                        {
                            float3 _889 = float3(Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[0].z);
                            float3 _893 = float3(Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[1].z);
                            float3 _897 = float3(Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[2].z);
                            float3 _901 = float3(Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[3].z);
                            uint _903 = uint(Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[0].w);
                            bool _905 = Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[1].w != 0.0;
                            bool _907 = Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[2].w != 0.0;
                            float3 _917 = _889 - in.in_var_TEXCOORD3.xyz;
                            bool _919 = dot(_917, cross(_893 - _889, _901 - _889)) < 0.0;
                            bool _920 = !_905;
                            if (_919 && _920)
                            {
                                _1768 = float3(0.0);
                                _1769 = float3(0.0);
                                break;
                            }
                            float _926 = fast::clamp(dot(_253, _386), 0.0, 1.0);
                            float2 _931 = (float2(precise::max(_326, 0.0199999995529651641845703125), sqrt(1.0 - _926)) * 0.984375) + float2(0.0078125);
                            float4 _935 = LTCTex_1.sample(SampStateTrilinearClamp, _931, level(0.0));
                            float4 _939 = LTCTex_2.sample(SampStateTrilinearClamp, _931, level(0.0));
                            float3x3 _946 = float3x3(float3(_935.x, 0.0, _935.z), float3(0.0, 1.0, 0.0), float3(_935.y, 0.0, _935.w));
                            float3 _949 = fast::normalize(_386 - (_253 * _926));
                            float3 _950 = cross(_253, _949);
                            float3 _1758;
                            float3 _1759;
                            if (_903 == 1u)
                            {
                                float3x3 _1448 = float3x3(_949, _950, _253);
                                float3x3 _1449 = _1448 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1450 = _917 * _1449;
                                float3 _1451 = _893 - in.in_var_TEXCOORD3.xyz;
                                float3 _1452 = _1451 * _1449;
                                float3 _1453 = _897 - in.in_var_TEXCOORD3.xyz;
                                float3 _1455 = _901 - in.in_var_TEXCOORD3.xyz;
                                float3 _1456 = _1455 * _1449;
                                float3 _1499;
                                if (_907)
                                {
                                    float3 _1459 = _1452 - _1450;
                                    float3 _1460 = _1456 - _1450;
                                    float3 _1461 = cross(_1459, _1460);
                                    float _1462 = dot(_1461, _1461);
                                    float _1463 = dot(_1461, _1450);
                                    float3 _1467 = ((_1461 * _1463) / float3(_1462)) - _1450;
                                    float _1468 = dot(_1459, _1460);
                                    float _1470 = 1.0 / dot(_1459, _1459);
                                    float3 _1473 = _1460 - ((_1459 * _1468) * _1470);
                                    float _1476 = dot(_1473, _1467) / dot(_1473, _1473);
                                    float3 _1491 = float3(float2(0.125) + (float2((dot(_1459, _1467) * _1470) - ((_1468 * _1470) * _1476), _1476) * 0.75), _882);
                                    _1499 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1491.xy, uint(rint(_1491.z)), level(log(2048.0 * (abs(_1463) / powr(_1462, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1499 = float3(1.0);
                                }
                                float3 _1500 = fast::normalize(_1450);
                                float3 _1501 = fast::normalize(_1452);
                                float3 _1502 = fast::normalize(_1453 * _1449);
                                float3 _1503 = fast::normalize(_1456);
                                float _1504 = dot(_1500, _1501);
                                float _1505 = abs(_1504);
                                float _1513 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1505)) * _1505)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1505) * _1505));
                                float _1524 = dot(_1501, _1502);
                                float _1525 = abs(_1524);
                                float _1533 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1525)) * _1525)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1525) * _1525));
                                float _1545 = dot(_1502, _1503);
                                float _1546 = abs(_1545);
                                float _1554 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1546)) * _1546)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1546) * _1546));
                                float _1566 = dot(_1503, _1500);
                                float _1567 = abs(_1566);
                                float _1575 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1567)) * _1567)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1567) * _1567));
                                float3 _1586 = (((cross(_1500, _1501) * ((_1504 > 0.0) ? _1513 : ((0.5 * rsqrt(precise::max(1.0 - (_1504 * _1504), 1.0000000116860974230803549289703e-07))) - _1513))) + (cross(_1501, _1502) * ((_1524 > 0.0) ? _1533 : ((0.5 * rsqrt(precise::max(1.0 - (_1524 * _1524), 1.0000000116860974230803549289703e-07))) - _1533)))) + (cross(_1502, _1503) * ((_1545 > 0.0) ? _1554 : ((0.5 * rsqrt(precise::max(1.0 - (_1545 * _1545), 1.0000000116860974230803549289703e-07))) - _1554)))) + (cross(_1503, _1500) * ((_1566 > 0.0) ? _1575 : ((0.5 * rsqrt(precise::max(1.0 - (_1566 * _1566), 1.0000000116860974230803549289703e-07))) - _1575)));
                                float _1587 = length(_1586);
                                float3x3 _1605 = _1448 * _946;
                                float3 _1606 = _917 * _1605;
                                float3 _1607 = _1451 * _1605;
                                float3 _1609 = _1455 * _1605;
                                float3 _1652;
                                if (_907)
                                {
                                    float3 _1612 = _1607 - _1606;
                                    float3 _1613 = _1609 - _1606;
                                    float3 _1614 = cross(_1612, _1613);
                                    float _1615 = dot(_1614, _1614);
                                    float _1616 = dot(_1614, _1606);
                                    float3 _1620 = ((_1614 * _1616) / float3(_1615)) - _1606;
                                    float _1621 = dot(_1612, _1613);
                                    float _1623 = 1.0 / dot(_1612, _1612);
                                    float3 _1626 = _1613 - ((_1612 * _1621) * _1623);
                                    float _1629 = dot(_1626, _1620) / dot(_1626, _1626);
                                    float3 _1644 = float3(float2(0.125) + (float2((dot(_1612, _1620) * _1623) - ((_1621 * _1623) * _1629), _1629) * 0.75), _882);
                                    _1652 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1644.xy, uint(rint(_1644.z)), level(log(2048.0 * (abs(_1616) / powr(_1615, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1652 = float3(1.0);
                                }
                                float3 _1653 = fast::normalize(_1606);
                                float3 _1654 = fast::normalize(_1607);
                                float3 _1655 = fast::normalize(_1453 * _1605);
                                float3 _1656 = fast::normalize(_1609);
                                float _1657 = dot(_1653, _1654);
                                float _1658 = abs(_1657);
                                float _1666 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1658)) * _1658)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1658) * _1658));
                                float _1677 = dot(_1654, _1655);
                                float _1678 = abs(_1677);
                                float _1686 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1678)) * _1678)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1678) * _1678));
                                float _1698 = dot(_1655, _1656);
                                float _1699 = abs(_1698);
                                float _1707 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1699)) * _1699)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1699) * _1699));
                                float _1719 = dot(_1656, _1653);
                                float _1720 = abs(_1719);
                                float _1728 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1720)) * _1720)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1720) * _1720));
                                float3 _1739 = (((cross(_1653, _1654) * ((_1657 > 0.0) ? _1666 : ((0.5 * rsqrt(precise::max(1.0 - (_1657 * _1657), 1.0000000116860974230803549289703e-07))) - _1666))) + (cross(_1654, _1655) * ((_1677 > 0.0) ? _1686 : ((0.5 * rsqrt(precise::max(1.0 - (_1677 * _1677), 1.0000000116860974230803549289703e-07))) - _1686)))) + (cross(_1655, _1656) * ((_1698 > 0.0) ? _1707 : ((0.5 * rsqrt(precise::max(1.0 - (_1698 * _1698), 1.0000000116860974230803549289703e-07))) - _1707)))) + (cross(_1656, _1653) * ((_1719 > 0.0) ? _1728 : ((0.5 * rsqrt(precise::max(1.0 - (_1719 * _1719), 1.0000000116860974230803549289703e-07))) - _1728)));
                                float _1740 = length(_1739);
                                float _1741 = _1739.z;
                                _1758 = float3(_1587 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_919 ? (-_1586.z) : _1586.z) / _1587) * 0.5) + 0.5, _1587) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1499;
                                _1759 = float3(_1740 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_919 ? (-_1741) : _1741) / _1740) * 0.5) + 0.5, _1740) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1652;
                            }
                            else
                            {
                                float3 _1446;
                                float3 _1447;
                                if (_903 == 2u)
                                {
                                    float3 _969;
                                    float3 _971;
                                    float3 _973;
                                    float3 _1208;
                                    do
                                    {
                                        float3x3 _962 = float3x3(_949, _950, _253);
                                        float3 _963 = _917 * _962;
                                        float3 _965 = (_893 - in.in_var_TEXCOORD3.xyz) * _962;
                                        float3 _967 = (_897 - in.in_var_TEXCOORD3.xyz) * _962;
                                        _969 = (_963 + _967) * 0.5;
                                        _971 = (_965 - _967) * 0.5;
                                        _973 = (_965 - _963) * 0.5;
                                        float3 _974 = _969 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _975 = _971 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _976 = _973 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _978 = dot(cross(_975, _976), _974);
                                        bool _979 = _978 < 9.9999999747524270787835121154785e-07;
                                        if (_920 && _979)
                                        {
                                            _1208 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_905 && _979) && (_978 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1208 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _989 = dot(_975, _975);
                                        float _990 = dot(_976, _976);
                                        float _991 = dot(_975, _976);
                                        float _993 = _989 * _990;
                                        float _1046;
                                        float _1047;
                                        float3 _1048;
                                        float3 _1049;
                                        if ((abs(_991) / sqrt(_993)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1006 = _989 + _990;
                                            float _1011 = 2.0 * sqrt(((-_991) * _991) + _993);
                                            float _1014 = 0.5 * sqrt(_1006 - _1011);
                                            float _1017 = 0.5 * sqrt(_1006 + _1011);
                                            float _1018 = _1014 + _1017;
                                            float _1019 = _1014 - _1017;
                                            float _1020 = _1018 * _1018;
                                            float _1021 = _1019 * _1019;
                                            float3 _1040;
                                            float3 _1041;
                                            if (_989 > _990)
                                            {
                                                float3 _1033 = _975 * _991;
                                                _1040 = _1033 + (_976 * (_1021 - _989));
                                                _1041 = _1033 + (_976 * (_1020 - _989));
                                            }
                                            else
                                            {
                                                float3 _1026 = _976 * _991;
                                                _1040 = _1026 + (_975 * (_1021 - _990));
                                                _1041 = _1026 + (_975 * (_1020 - _990));
                                            }
                                            _1046 = 1.0 / _1021;
                                            _1047 = 1.0 / _1020;
                                            _1048 = fast::normalize(_1040);
                                            _1049 = fast::normalize(_1041);
                                        }
                                        else
                                        {
                                            float _1000 = 1.0 / _989;
                                            float _1001 = 1.0 / _990;
                                            _1046 = _1001;
                                            _1047 = _1000;
                                            _1048 = _976 * sqrt(_1001);
                                            _1049 = _975 * sqrt(_1000);
                                        }
                                        float3 _1050 = cross(_1049, _1048);
                                        float3 _1056;
                                        if (dot(_974, _1050) < 0.0)
                                        {
                                            _1056 = _1050 * (-1.0);
                                        }
                                        else
                                        {
                                            _1056 = _1050;
                                        }
                                        float _1057 = dot(_1056, _974);
                                        float _1059 = dot(_1049, _974) / _1057;
                                        float _1061 = dot(_1048, _974) / _1057;
                                        float _1062 = _1057 * _1057;
                                        float _1063 = _1047 * _1062;
                                        float _1064 = _1046 * _1062;
                                        float _1065 = _1063 * _1064;
                                        float _1067 = 1.0 + (_1059 * _1059);
                                        float _1068 = _1061 * _1061;
                                        float4 _1078 = float4(_1065, ((_1065 * (_1067 + _1068)) - _1063) - _1064, (1.0 - (_1063 * _1067)) - (_1064 * (1.0 + _1068)), 1.0);
                                        float2 _1080 = _1078.yz * float2(0.3333333432674407958984375);
                                        float _1082 = _1080.y;
                                        float _1083 = _1080.x;
                                        float _1084 = -_1082;
                                        float _1086 = (_1084 * _1082) + _1083;
                                        float _1087 = -_1083;
                                        float _1089 = (_1087 * _1082) + _1065;
                                        float _1092 = dot(float2(_1082, _1087), float4(_1078.x, _1080.x, _1080.y, _1078.w).xy);
                                        float _1102 = sqrt(dot(float2(4.0 * _1086, -_1089), float3(_1086, _1089, _1092).zy));
                                        float _1105 = precise::atan2(_1102, -((((-2.0) * _1082) * _1086) + _1089)) * 0.3333333432674407958984375;
                                        float _1108 = 2.0 * sqrt(-_1086);
                                        float _1110 = _1108 * cos(_1105);
                                        float _1113 = _1108 * cos(_1105 + 2.0943334102630615234375);
                                        float _1118 = (((_1110 + _1113) > (2.0 * _1082)) ? _1110 : _1113) - _1082;
                                        float _1119 = -_1065;
                                        float _1121 = 2.0 * _1083;
                                        float _1127 = precise::atan2(_1065 * _1102, -((_1119 * _1089) + (_1121 * _1092))) * 0.3333333432674407958984375;
                                        float _1130 = 2.0 * sqrt(-_1092);
                                        float _1132 = _1130 * cos(_1127);
                                        float _1135 = _1130 * cos(_1127 + 2.0943334102630615234375);
                                        float _1139 = (((_1132 + _1135) < _1121) ? _1132 : _1135) + _1083;
                                        float _1142 = ((-_1118) * _1139) - _1119;
                                        float _1150 = _1119 / _1139;
                                        float _1151 = ((_1083 * _1142) - (_1082 * (_1118 * _1119))) / ((_1084 * _1142) + (_1083 * _1139));
                                        float3 _1152 = float3(_1150, _1151, _1118);
                                        float3 _1167;
                                        if ((_1150 < _1151) && (_1150 < _1118))
                                        {
                                            _1167 = _1152.yxz;
                                        }
                                        else
                                        {
                                            float3 _1165;
                                            if ((_1118 < _1150) && (_1118 < _1151))
                                            {
                                                _1165 = _1152.xzy;
                                            }
                                            else
                                            {
                                                _1165 = _1152;
                                            }
                                            _1167 = _1165;
                                        }
                                        float _1182 = -_1167.y;
                                        float _1184 = sqrt(_1182 / _1167.z);
                                        float _1186 = sqrt(_1182 / _1167.x);
                                        float _1194 = (_1184 * _1186) * rsqrt((1.0 + (_1184 * _1184)) * (1.0 + (_1186 * _1186)));
                                        _1208 = float3(_1194 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1063 * _1059) / (_1063 - _1167.y), (_1064 * _1061) / (_1064 - _1167.y), 1.0) * transpose(float3x3(_1049, _1048, _1056))).z * 0.5) + 0.5, _1194) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1445;
                                    do
                                    {
                                        float3 _1211 = _969 * _946;
                                        float3 _1212 = _971 * _946;
                                        float3 _1213 = _973 * _946;
                                        float _1215 = dot(cross(_1212, _1213), _1211);
                                        bool _1216 = _1215 < 9.9999999747524270787835121154785e-07;
                                        if (_920 && _1216)
                                        {
                                            _1445 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_905 && _1216) && (_1215 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1445 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1226 = dot(_1212, _1212);
                                        float _1227 = dot(_1213, _1213);
                                        float _1228 = dot(_1212, _1213);
                                        float _1230 = _1226 * _1227;
                                        float _1283;
                                        float _1284;
                                        float3 _1285;
                                        float3 _1286;
                                        if ((abs(_1228) / sqrt(_1230)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1243 = _1226 + _1227;
                                            float _1248 = 2.0 * sqrt(((-_1228) * _1228) + _1230);
                                            float _1251 = 0.5 * sqrt(_1243 - _1248);
                                            float _1254 = 0.5 * sqrt(_1243 + _1248);
                                            float _1255 = _1251 + _1254;
                                            float _1256 = _1251 - _1254;
                                            float _1257 = _1255 * _1255;
                                            float _1258 = _1256 * _1256;
                                            float3 _1277;
                                            float3 _1278;
                                            if (_1226 > _1227)
                                            {
                                                float3 _1270 = _1212 * _1228;
                                                _1277 = _1270 + (_1213 * (_1258 - _1226));
                                                _1278 = _1270 + (_1213 * (_1257 - _1226));
                                            }
                                            else
                                            {
                                                float3 _1263 = _1213 * _1228;
                                                _1277 = _1263 + (_1212 * (_1258 - _1227));
                                                _1278 = _1263 + (_1212 * (_1257 - _1227));
                                            }
                                            _1283 = 1.0 / _1258;
                                            _1284 = 1.0 / _1257;
                                            _1285 = fast::normalize(_1277);
                                            _1286 = fast::normalize(_1278);
                                        }
                                        else
                                        {
                                            float _1237 = 1.0 / _1226;
                                            float _1238 = 1.0 / _1227;
                                            _1283 = _1238;
                                            _1284 = _1237;
                                            _1285 = _1213 * sqrt(_1238);
                                            _1286 = _1212 * sqrt(_1237);
                                        }
                                        float3 _1287 = cross(_1286, _1285);
                                        float3 _1293;
                                        if (dot(_1211, _1287) < 0.0)
                                        {
                                            _1293 = _1287 * (-1.0);
                                        }
                                        else
                                        {
                                            _1293 = _1287;
                                        }
                                        float _1294 = dot(_1293, _1211);
                                        float _1296 = dot(_1286, _1211) / _1294;
                                        float _1298 = dot(_1285, _1211) / _1294;
                                        float _1299 = _1294 * _1294;
                                        float _1300 = _1284 * _1299;
                                        float _1301 = _1283 * _1299;
                                        float _1302 = _1300 * _1301;
                                        float _1304 = 1.0 + (_1296 * _1296);
                                        float _1305 = _1298 * _1298;
                                        float4 _1315 = float4(_1302, ((_1302 * (_1304 + _1305)) - _1300) - _1301, (1.0 - (_1300 * _1304)) - (_1301 * (1.0 + _1305)), 1.0);
                                        float2 _1317 = _1315.yz * float2(0.3333333432674407958984375);
                                        float _1319 = _1317.y;
                                        float _1320 = _1317.x;
                                        float _1321 = -_1319;
                                        float _1323 = (_1321 * _1319) + _1320;
                                        float _1324 = -_1320;
                                        float _1326 = (_1324 * _1319) + _1302;
                                        float _1329 = dot(float2(_1319, _1324), float4(_1315.x, _1317.x, _1317.y, _1315.w).xy);
                                        float _1339 = sqrt(dot(float2(4.0 * _1323, -_1326), float3(_1323, _1326, _1329).zy));
                                        float _1342 = precise::atan2(_1339, -((((-2.0) * _1319) * _1323) + _1326)) * 0.3333333432674407958984375;
                                        float _1345 = 2.0 * sqrt(-_1323);
                                        float _1347 = _1345 * cos(_1342);
                                        float _1350 = _1345 * cos(_1342 + 2.0943334102630615234375);
                                        float _1355 = (((_1347 + _1350) > (2.0 * _1319)) ? _1347 : _1350) - _1319;
                                        float _1356 = -_1302;
                                        float _1358 = 2.0 * _1320;
                                        float _1364 = precise::atan2(_1302 * _1339, -((_1356 * _1326) + (_1358 * _1329))) * 0.3333333432674407958984375;
                                        float _1367 = 2.0 * sqrt(-_1329);
                                        float _1369 = _1367 * cos(_1364);
                                        float _1372 = _1367 * cos(_1364 + 2.0943334102630615234375);
                                        float _1376 = (((_1369 + _1372) < _1358) ? _1369 : _1372) + _1320;
                                        float _1379 = ((-_1355) * _1376) - _1356;
                                        float _1387 = _1356 / _1376;
                                        float _1388 = ((_1320 * _1379) - (_1319 * (_1355 * _1356))) / ((_1321 * _1379) + (_1320 * _1376));
                                        float3 _1389 = float3(_1387, _1388, _1355);
                                        float3 _1404;
                                        if ((_1387 < _1388) && (_1387 < _1355))
                                        {
                                            _1404 = _1389.yxz;
                                        }
                                        else
                                        {
                                            float3 _1402;
                                            if ((_1355 < _1387) && (_1355 < _1388))
                                            {
                                                _1402 = _1389.xzy;
                                            }
                                            else
                                            {
                                                _1402 = _1389;
                                            }
                                            _1404 = _1402;
                                        }
                                        float _1419 = -_1404.y;
                                        float _1421 = sqrt(_1419 / _1404.z);
                                        float _1423 = sqrt(_1419 / _1404.x);
                                        float _1431 = (_1421 * _1423) * rsqrt((1.0 + (_1421 * _1421)) * (1.0 + (_1423 * _1423)));
                                        _1445 = float3(_1431 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1300 * _1296) / (_1300 - _1404.y), (_1301 * _1298) / (_1301 - _1404.y), 1.0) * transpose(float3x3(_1286, _1285, _1293))).z * 0.5) + 0.5, _1431) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1446 = _1208;
                                    _1447 = _1445;
                                }
                                else
                                {
                                    _1446 = float3(0.0);
                                    _1447 = float3(0.0);
                                }
                                _1758 = _1446;
                                _1759 = _1447;
                            }
                            _1768 = _1758;
                            _1769 = _1759 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_663].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _253), 0.0, 1.0)) * _939.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _939.y));
                            break;
                        } while(false);
                        _1770 = _1768;
                        _1771 = _1769;
                    }
                    else
                    {
                        float3 _832 = fast::normalize(_282 + _687);
                        float3 _835 = float3(_826);
                        float3 _836 = float3(fast::clamp(dot(_282, _832), 0.0, 1.0));
                        float3 _840 = _301 + (((_836 * 2.0) * _836) * _287);
                        float _841 = _840.x;
                        float3 _842 = float3(1.0) - _835;
                        float _843 = _842.x;
                        float3 _854;
                        _854.x = (_835 * ((mix(1.0, _841, (((_843 * _843) * _843) * _843) * _843) * mix(1.0, _841, _319)) * _300)).x;
                        float _856 = fast::clamp(dot(_253, _832), 0.0, 1.0);
                        float _860 = (((_856 * _328) - _856) * _856) + 1.0;
                        _1770 = _854;
                        _1771 = (mix(PER_MATERIAL.MatSpecColor.xyz, _357, float3(powr(1.0 - fast::clamp(dot(_687, _832), 0.0, 1.0), 5.0))) * ((_328 / (_860 * _860)) * (0.5 / ((_826 * _342) + (_294 * sqrt(((((-_826) * _328) + _826) * _826) + _328)))))) * _826;
                    }
                    _1777 = _616 + (_1771 * _819);
                    _1778 = _618 + (_819 * _1770.x);
                }
                else
                {
                    _1777 = _616;
                    _1778 = _618;
                }
                _617 = _1777;
                _619 = _1778;
            }
            else
            {
                _617 = _616;
                _619 = _618;
            }
            _614 = _613;
            _621 = _620;
            int _1781;
            uint _1783;
            uint _1784;
            int _1780 = _622;
            for (;;)
            {
                if (_621 < 8u)
                {
                    _1781 = int(spvFindLSB(_614 & uint((_1780 < 31) ? (~((1 << ((_1780 + 1) & 31)) - 1)) : 0)));
                    if (_1781 >= 0)
                    {
                        _623 = _1781;
                        break;
                    }
                    _1784 = _621 + 1u;
                    _1783 = Fwd_TileLightMask.read(uint((_1784 + _384))).x;
                    _1780 = _1781;
                    _614 = _1783;
                    _621 = _1784;
                    continue;
                }
                else
                {
                    _623 = _1780;
                    break;
                }
            }
            _613 = _614;
            _616 = _617;
            _618 = _619;
            _620 = _621;
            _622 = _623;
            continue;
        }
        float3 _634 = ((_618 * (((PER_MATERIAL.MatDifColor.xyz * _244.xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _616) + _202;
        float4 _635 = float4(_634.x, _634.y, _634.z, float4(0.0).w);
        _635.w = fast::clamp(powr((((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * in.in_var_COLOR0.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
        _1804 = float4(_635.x, _635.y, _635.z, _635.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1804;
    return out;
}

