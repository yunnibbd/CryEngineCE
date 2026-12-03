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

constant float3 _160 = {};
constant float3 _161 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> detailTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(6)]], texture2d<float> LTCTex_1 [[texture(7)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(8)]], texture2d_array<float> Fwd_SpotTexArray [[texture(9)]], texture2d<float> Fwd_RandomRotations [[texture(10)]], texture2d<float> DecalOpacityTex [[texture(11)]], texture2d<float> diffuseTex [[texture(12)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(13)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1832;
    do
    {
        float3 _177 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _179 = dot(_177, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _203;
        if (_179)
        {
            float4 _188 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _189 = _188.xyz;
            _203 = _177 * precise::max((_189 * powr(precise::max(dot(_189, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _188.w, float3(0.0)).xyz;
        }
        else
        {
            _203 = _177;
        }
        if (_179 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1832 = float4(_203.x, _203.y, _203.z, float4(0.0).w);
            break;
        }
        float4 _222 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _223 = float3(_222.y, _222.x, _160.z);
        float2 _224 = _222.yx;
        _223.z = sqrt(fast::clamp(1.0 + dot(_224, -_224), 0.0, 1.0));
        float4 _237 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _239 = PER_MATERIAL.MatSpecColor.w * _237.x;
        float4 _245 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _251 = (PER_MATERIAL.MatDifColor.xyz * _245.xyz) * in.in_var_COLOR0.xyz;
        float4 _266 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _271 = ((_266.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _274 = _223.xy + _271.xy;
        float _278 = _239 + (_239 * _271.w);
        float3 _284 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_274.x, _274.y, _223.z));
        float2 _289 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _294 = _289 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _297 = int(_294.x);
        int _298 = int(_294.y);
        int3 _300 = int4(_297, _298, 0, 0).xyz;
        float3 _311 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_300.xy), uint(_300.z), 0).x);
        float3 _313 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _315 = fast::clamp(dot(_284, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _317 = 1.0 - precise::min(_278, 1.0);
        float _318 = _317 * _317;
        float3 _320 = fast::normalize(_313 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _324 = abs(dot(_284, _313));
        float _325 = _324 + 9.9999997473787516355514526367188e-06;
        float3 _326 = float3(_315);
        float3 _328 = float3(fast::clamp(dot(_313, _320), 0.0, 1.0));
        float _331 = mix(1.0, 0.662251651287078857421875, _318);
        float3 _332 = float3(0.5 * _318);
        float3 _336 = _332 + (((_328 * 2.0) * _328) * _318);
        float _337 = _336.x;
        float3 _338 = float3(1.0) - _326;
        float _339 = _338.x;
        float3 _345 = float3(1.0) - precise::max(float3(_325), float3(0.100000001490116119384765625));
        float _346 = _345.x;
        float _350 = (((_346 * _346) * _346) * _346) * _346;
        float _356 = 1.0 - _278;
        float _357 = _356 * _356;
        float _358 = precise::max(_357, 0.001000000047497451305389404296875);
        float _359 = _358 * _358;
        float _361 = fast::clamp(dot(_284, _320), 0.0, 1.0);
        float _365 = (((_361 * _359) - _361) * _361) + 1.0;
        float _373 = sqrt((((((-9.9999997473787516355514526367188e-06) - _324) * _359) + _325) * _325) + _359);
        float3 _388 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _402 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _404 = _402.x;
        uint _415 = ((uint(_289.y * float(_402.y)) * _404) + uint(_289.x * float(_404))) * 8u;
        float3 _416 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _417 = -_416;
        float _419 = 6.0 - (_278 * 6.0);
        float _421 = fast::clamp(dot(_417, _284), 0.0, 1.0);
        float4 _425 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_421, _278), level(0.0));
        float3 _428 = mix(_425.xxx, _425.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _431 = Fwd_RandomRotations.read(uint2(uint2(_294)), 0u);
        float _432 = _431.w;
        float _434 = fast::clamp(1.0 - _432, 0.0, 1.0);
        float _437 = fast::clamp(1.0 - (_432 * 1.5), 0.0, 1.0);
        float _438 = _434 * _434;
        float _440 = precise::max(_437 * _437, 0.300000011920928955078125);
        float _445 = fast::clamp((powr(_421 + _440, _278) - 1.0) + _440, 0.0, 1.0);
        float3 _449;
        float3 _452;
        _449 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _388, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _320), 0.0, 1.0), 5.0))) * ((_359 / (_365 * _365)) * (0.5 / ((_315 * _373) + (_325 * sqrt(((((-_315) * _359) + _315) * _315) + _359)))))) * _315) * _311;
        _452 = _311 * (_326 * ((mix(1.0, _337, (((_339 * _339) * _339) * _339) * _339) * mix(1.0, _337, _350)) * _331)).x;
        float3 _450;
        float3 _453;
        float _455;
        int _457;
        uint _459;
        uint _461;
        int _464;
        float _454 = 0.0;
        int _456 = -1;
        uint _458 = Fwd_TileLightMask._m0[_415];
        uint _460 = 0u;
        for (;;)
        {
            _464 = _456;
            _459 = _458;
            _461 = _460;
            int _465;
            uint _467;
            uint _468;
            for (;;)
            {
                if (_461 < 8u)
                {
                    _465 = int(spvFindLSB(_459 & uint((_464 < 31) ? (~((1 << ((_464 + 1) & 31)) - 1)) : 0)));
                    if (_465 >= 0)
                    {
                        _457 = _465;
                        break;
                    }
                    _468 = _461 + 1u;
                    _467 = Fwd_TileLightMask._m0[_468 + _415];
                    _464 = _465;
                    _459 = _467;
                    _461 = _468;
                    continue;
                }
                else
                {
                    _457 = _464;
                    break;
                }
            }
            uint _489 = uint(_457) + (_461 * 32u);
            int _492 = int(Fwd_TiledLightsShadeInfo._m0[_489].lightType);
            if ((_457 < 0) || (_492 > 4))
            {
                break;
            }
            if (((_492 == 1) && (_454 < 1.0)) && true)
            {
                float3 _515 = Fwd_TiledLightsShadeInfo._m0[_489].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _519 = dot(Fwd_TiledLightsShadeInfo._m0[_489].projectorMatrix[0u].xyz, _515);
                float _523 = dot(Fwd_TiledLightsShadeInfo._m0[_489].projectorMatrix[1u].xyz, _515);
                float _527 = dot(Fwd_TiledLightsShadeInfo._m0[_489].projectorMatrix[2u].xyz, _515);
                float3 _528 = float3(_519, _523, _527);
                float3 _639;
                float3 _640;
                float _641;
                if (((abs(_519) < 1.0) && (abs(_523) < 1.0)) && (abs(_527) < 1.0))
                {
                    float3 _539 = _528 * _528;
                    float3 _540 = _539.yzx;
                    float3 _541 = _539.zxy;
                    float3 _554 = (_528 * sqrt((float3(1.0) - ((_540 + _541) * 0.5)) + ((_540 * _541) * 0.3333333432674407958984375))) * 1.0;
                    float _560 = fast::clamp(fast::clamp(1.0 + dot(_554, -_554), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_489].attenuationParams)[1], 0.0, 1.0);
                    float _576 = (1.0 - _454) * (((_560 * _560) * (3.0 - (2.0 * _560))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_489].attenuationParams)[0]);
                    float _578 = float(Fwd_TiledLightsShadeInfo._m0[_489].resIndex & 65535u);
                    float4 _582 = float4(_284, _578);
                    float3 _592 = Fwd_TiledLightsShadeInfo._m0[_489].color.xyz * _576;
                    float3 _603 = fast::normalize(reflect(_416, _284));
                    float3 _609 = select((_515 + Fwd_TiledLightsShadeInfo._m0[_489].shadowMatrix[0u].xyz) / _603, (_515 + Fwd_TiledLightsShadeInfo._m0[_489].shadowMatrix[1u].xyz) / _603, _603 > float3(0.0));
                    float4 _622 = float4((-_515) + (_603 * precise::min(precise::min(_609.x, _609.y), _609.z)), _578);
                    _639 = _449 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _622.xyz, uint(rint(_622.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_489].resIndex >> 24u) & 255u), _419))).xyz) * _428).xyz * _592) * _445) * Fwd_TiledLightsShadeInfo._m0[_489].color.w);
                    _640 = _452 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _582.xyz, uint(rint(_582.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_489].resIndex >> 16u) & 255u))).xyz).xyz * _592) * _438);
                    _641 = _454 + _576;
                }
                else
                {
                    _639 = _449;
                    _640 = _452;
                    _641 = _454;
                }
                _450 = _639;
                _453 = _640;
                _455 = _641;
            }
            else
            {
                _450 = _449;
                _453 = _452;
                _455 = _454;
            }
            _449 = _450;
            _452 = _453;
            _454 = _455;
            _456 = _457;
            _458 = _459;
            _460 = _461;
            continue;
        }
        float3 _645;
        float3 _647;
        _645 = _449;
        _647 = _452;
        uint _643;
        float3 _646;
        float3 _648;
        uint _650;
        int _652;
        uint _642 = _459;
        uint _649 = _461;
        int _651 = _457;
        for (;;)
        {
            if (_651 < 0)
            {
                break;
            }
            uint _692 = uint(_651) + (_649 * 32u);
            int _695 = int(Fwd_TiledLightsShadeInfo._m0[_692].lightType);
            float3 _706 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _707 = Fwd_TiledLightsShadeInfo._m0[_692].posRad.xyz - _706;
            float _710 = length(_707);
            if ((true && (_695 > 4)) && (_710 < Fwd_TiledLightsShadeInfo._m0[_692].posRad.w))
            {
                float3 _716 = fast::normalize(_707);
                float _725 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_692].posRad.w - _710) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_692].posRad.w), 0.0, 1.0);
                float _729 = 1.0 + (precise::max(_710 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_692].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_692].attenuationParams)[0]);
                float _732 = (_725 * _725) / (_729 * _729);
                float3 _733 = Fwd_TiledLightsShadeInfo._m0[_692].color.xyz * _732;
                float3 _830;
                bool _831;
                bool _832;
                if (_695 == 6)
                {
                    float3 _827;
                    bool _828;
                    bool _829;
                    if (_732 > 0.0)
                    {
                        float4 _791 = float4(_706, 1.0) * Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix;
                        float _792 = _791.w;
                        float2 _795 = _791.xy / float2(_792);
                        float _797 = _795.x;
                        float _798 = _795.y;
                        bool _804 = ((_792 < 0.0) || (precise::min(_797, _798) < 0.0)) || (precise::max(_797, _798) > 1.0);
                        float3 _821;
                        if (_804)
                        {
                            _821 = _733;
                        }
                        else
                        {
                            float3 _815 = float3(_797, _798, float(Fwd_TiledLightsShadeInfo._m0[_692].resIndex & 65535u));
                            _821 = _733 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _815.xy, uint(rint(_815.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_692].resIndex >> 16u) & 255u))).xxx;
                        }
                        _827 = _821;
                        _828 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_692].shadowParams)[0] > 0.0) ? true : false;
                        _829 = _804 ? true : false;
                    }
                    else
                    {
                        _827 = _733;
                        _828 = false;
                        _829 = false;
                    }
                    _830 = _827;
                    _831 = _828;
                    _832 = _829;
                }
                else
                {
                    bool _738 = _695 == 7;
                    bool _780;
                    if (_738)
                    {
                        float3 _741 = abs(_707);
                        float _742 = _741.x;
                        float _743 = _741.y;
                        float _745 = _741.z;
                        _780 = Fwd_TiledLightsShadeInfo._m0[_692].resIndex != uint((((int(_742 > _743) * int(_742 > _745)) * int(_707.x == _742)) + ((int(_742 <= _743) * int(_743 > _745)) * (2 + int(_707.y == _743)))) + ((int(_742 <= _745) * int(_743 <= _745)) * (4 + int(_707.z == _745))));
                    }
                    else
                    {
                        _780 = false;
                    }
                    _830 = _733;
                    _831 = _738 ? true : false;
                    _832 = _780;
                }
                float3 _1806;
                float3 _1807;
                if (!_832)
                {
                    float _847;
                    if (_831)
                    {
                        uint3 _842 = uint3(int3(_297, _298, int(Fwd_TiledLightsShadeInfo._m0[_692].shadowMaskIndex)));
                        _847 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_842.xy), uint(_842.z), 0u)).x;
                    }
                    else
                    {
                        _847 = 1.0;
                    }
                    float3 _848 = _830 * _847;
                    float _855 = fast::clamp(dot(_284, _716), 0.0, 1.0);
                    float3 _1799;
                    float3 _1800;
                    if (_695 == 8)
                    {
                        float _911 = float(Fwd_TiledLightsShadeInfo._m0[_692].resIndex & 65535u);
                        float3 _1797;
                        float3 _1798;
                        do
                        {
                            float3 _918 = float3(Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[0].z);
                            float3 _922 = float3(Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[1].z);
                            float3 _926 = float3(Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[2].z);
                            float3 _930 = float3(Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[3].z);
                            uint _932 = uint(Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[0].w);
                            bool _934 = Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[1].w != 0.0;
                            bool _936 = Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[2].w != 0.0;
                            float3 _946 = _918 - in.in_var_TEXCOORD3.xyz;
                            bool _948 = dot(_946, cross(_922 - _918, _930 - _918)) < 0.0;
                            bool _949 = !_934;
                            if (_948 && _949)
                            {
                                _1797 = float3(0.0);
                                _1798 = float3(0.0);
                                break;
                            }
                            float _955 = fast::clamp(dot(_284, _417), 0.0, 1.0);
                            float2 _960 = (float2(precise::max(_357, 0.0199999995529651641845703125), sqrt(1.0 - _955)) * 0.984375) + float2(0.0078125);
                            float4 _964 = LTCTex_1.sample(SampStateTrilinearClamp, _960, level(0.0));
                            float4 _968 = LTCTex_2.sample(SampStateTrilinearClamp, _960, level(0.0));
                            float3x3 _975 = float3x3(float3(_964.x, 0.0, _964.z), float3(0.0, 1.0, 0.0), float3(_964.y, 0.0, _964.w));
                            float3 _978 = fast::normalize(_417 - (_284 * _955));
                            float3 _979 = cross(_284, _978);
                            float3 _1787;
                            float3 _1788;
                            if (_932 == 1u)
                            {
                                float3x3 _1477 = float3x3(_978, _979, _284);
                                float3x3 _1478 = _1477 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1479 = _946 * _1478;
                                float3 _1480 = _922 - in.in_var_TEXCOORD3.xyz;
                                float3 _1481 = _1480 * _1478;
                                float3 _1482 = _926 - in.in_var_TEXCOORD3.xyz;
                                float3 _1484 = _930 - in.in_var_TEXCOORD3.xyz;
                                float3 _1485 = _1484 * _1478;
                                float3 _1528;
                                if (_936)
                                {
                                    float3 _1488 = _1481 - _1479;
                                    float3 _1489 = _1485 - _1479;
                                    float3 _1490 = cross(_1488, _1489);
                                    float _1491 = dot(_1490, _1490);
                                    float _1492 = dot(_1490, _1479);
                                    float3 _1496 = ((_1490 * _1492) / float3(_1491)) - _1479;
                                    float _1497 = dot(_1488, _1489);
                                    float _1499 = 1.0 / dot(_1488, _1488);
                                    float3 _1502 = _1489 - ((_1488 * _1497) * _1499);
                                    float _1505 = dot(_1502, _1496) / dot(_1502, _1502);
                                    float3 _1520 = float3(float2(0.125) + (float2((dot(_1488, _1496) * _1499) - ((_1497 * _1499) * _1505), _1505) * 0.75), _911);
                                    _1528 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1520.xy, uint(rint(_1520.z)), level(log(2048.0 * (abs(_1492) / powr(_1491, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1528 = float3(1.0);
                                }
                                float3 _1529 = fast::normalize(_1479);
                                float3 _1530 = fast::normalize(_1481);
                                float3 _1531 = fast::normalize(_1482 * _1478);
                                float3 _1532 = fast::normalize(_1485);
                                float _1533 = dot(_1529, _1530);
                                float _1534 = abs(_1533);
                                float _1542 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1534)) * _1534)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1534) * _1534));
                                float _1553 = dot(_1530, _1531);
                                float _1554 = abs(_1553);
                                float _1562 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1554)) * _1554)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1554) * _1554));
                                float _1574 = dot(_1531, _1532);
                                float _1575 = abs(_1574);
                                float _1583 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1575)) * _1575)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1575) * _1575));
                                float _1595 = dot(_1532, _1529);
                                float _1596 = abs(_1595);
                                float _1604 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1596)) * _1596)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1596) * _1596));
                                float3 _1615 = (((cross(_1529, _1530) * ((_1533 > 0.0) ? _1542 : ((0.5 * rsqrt(precise::max(1.0 - (_1533 * _1533), 1.0000000116860974230803549289703e-07))) - _1542))) + (cross(_1530, _1531) * ((_1553 > 0.0) ? _1562 : ((0.5 * rsqrt(precise::max(1.0 - (_1553 * _1553), 1.0000000116860974230803549289703e-07))) - _1562)))) + (cross(_1531, _1532) * ((_1574 > 0.0) ? _1583 : ((0.5 * rsqrt(precise::max(1.0 - (_1574 * _1574), 1.0000000116860974230803549289703e-07))) - _1583)))) + (cross(_1532, _1529) * ((_1595 > 0.0) ? _1604 : ((0.5 * rsqrt(precise::max(1.0 - (_1595 * _1595), 1.0000000116860974230803549289703e-07))) - _1604)));
                                float _1616 = length(_1615);
                                float _1617 = _1615.z;
                                float3x3 _1634 = _1477 * _975;
                                float3 _1635 = _946 * _1634;
                                float3 _1636 = _1480 * _1634;
                                float3 _1638 = _1484 * _1634;
                                float3 _1681;
                                if (_936)
                                {
                                    float3 _1641 = _1636 - _1635;
                                    float3 _1642 = _1638 - _1635;
                                    float3 _1643 = cross(_1641, _1642);
                                    float _1644 = dot(_1643, _1643);
                                    float _1645 = dot(_1643, _1635);
                                    float3 _1649 = ((_1643 * _1645) / float3(_1644)) - _1635;
                                    float _1650 = dot(_1641, _1642);
                                    float _1652 = 1.0 / dot(_1641, _1641);
                                    float3 _1655 = _1642 - ((_1641 * _1650) * _1652);
                                    float _1658 = dot(_1655, _1649) / dot(_1655, _1655);
                                    float3 _1673 = float3(float2(0.125) + (float2((dot(_1641, _1649) * _1652) - ((_1650 * _1652) * _1658), _1658) * 0.75), _911);
                                    _1681 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1673.xy, uint(rint(_1673.z)), level(log(2048.0 * (abs(_1645) / powr(_1644, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1681 = float3(1.0);
                                }
                                float3 _1682 = fast::normalize(_1635);
                                float3 _1683 = fast::normalize(_1636);
                                float3 _1684 = fast::normalize(_1482 * _1634);
                                float3 _1685 = fast::normalize(_1638);
                                float _1686 = dot(_1682, _1683);
                                float _1687 = abs(_1686);
                                float _1695 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1687)) * _1687)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1687) * _1687));
                                float _1706 = dot(_1683, _1684);
                                float _1707 = abs(_1706);
                                float _1715 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1707)) * _1707)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1707) * _1707));
                                float _1727 = dot(_1684, _1685);
                                float _1728 = abs(_1727);
                                float _1736 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1728)) * _1728)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1728) * _1728));
                                float _1748 = dot(_1685, _1682);
                                float _1749 = abs(_1748);
                                float _1757 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1749)) * _1749)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1749) * _1749));
                                float3 _1768 = (((cross(_1682, _1683) * ((_1686 > 0.0) ? _1695 : ((0.5 * rsqrt(precise::max(1.0 - (_1686 * _1686), 1.0000000116860974230803549289703e-07))) - _1695))) + (cross(_1683, _1684) * ((_1706 > 0.0) ? _1715 : ((0.5 * rsqrt(precise::max(1.0 - (_1706 * _1706), 1.0000000116860974230803549289703e-07))) - _1715)))) + (cross(_1684, _1685) * ((_1727 > 0.0) ? _1736 : ((0.5 * rsqrt(precise::max(1.0 - (_1727 * _1727), 1.0000000116860974230803549289703e-07))) - _1736)))) + (cross(_1685, _1682) * ((_1748 > 0.0) ? _1757 : ((0.5 * rsqrt(precise::max(1.0 - (_1748 * _1748), 1.0000000116860974230803549289703e-07))) - _1757)));
                                float _1769 = length(_1768);
                                float _1770 = _1768.z;
                                _1787 = float3(_1616 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_948 ? (-_1617) : _1617) / _1616) * 0.5) + 0.5, _1616) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1528;
                                _1788 = float3(_1769 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_948 ? (-_1770) : _1770) / _1769) * 0.5) + 0.5, _1769) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1681;
                            }
                            else
                            {
                                float3 _1475;
                                float3 _1476;
                                if (_932 == 2u)
                                {
                                    float3 _998;
                                    float3 _1000;
                                    float3 _1002;
                                    float3 _1237;
                                    do
                                    {
                                        float3x3 _991 = float3x3(_978, _979, _284);
                                        float3 _992 = _946 * _991;
                                        float3 _994 = (_922 - in.in_var_TEXCOORD3.xyz) * _991;
                                        float3 _996 = (_926 - in.in_var_TEXCOORD3.xyz) * _991;
                                        _998 = (_992 + _996) * 0.5;
                                        _1000 = (_994 - _996) * 0.5;
                                        _1002 = (_994 - _992) * 0.5;
                                        float3 _1003 = _998 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1004 = _1000 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1005 = _1002 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1007 = dot(cross(_1004, _1005), _1003);
                                        bool _1008 = _1007 < 9.9999999747524270787835121154785e-07;
                                        if (_949 && _1008)
                                        {
                                            _1237 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_934 && _1008) && (_1007 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1237 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1018 = dot(_1004, _1004);
                                        float _1019 = dot(_1005, _1005);
                                        float _1020 = dot(_1004, _1005);
                                        float _1022 = _1018 * _1019;
                                        float _1075;
                                        float _1076;
                                        float3 _1077;
                                        float3 _1078;
                                        if ((abs(_1020) / sqrt(_1022)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1035 = _1018 + _1019;
                                            float _1040 = 2.0 * sqrt(((-_1020) * _1020) + _1022);
                                            float _1043 = 0.5 * sqrt(_1035 - _1040);
                                            float _1046 = 0.5 * sqrt(_1035 + _1040);
                                            float _1047 = _1043 + _1046;
                                            float _1048 = _1043 - _1046;
                                            float _1049 = _1047 * _1047;
                                            float _1050 = _1048 * _1048;
                                            float3 _1069;
                                            float3 _1070;
                                            if (_1018 > _1019)
                                            {
                                                float3 _1062 = _1004 * _1020;
                                                _1069 = _1062 + (_1005 * (_1050 - _1018));
                                                _1070 = _1062 + (_1005 * (_1049 - _1018));
                                            }
                                            else
                                            {
                                                float3 _1055 = _1005 * _1020;
                                                _1069 = _1055 + (_1004 * (_1050 - _1019));
                                                _1070 = _1055 + (_1004 * (_1049 - _1019));
                                            }
                                            _1075 = 1.0 / _1050;
                                            _1076 = 1.0 / _1049;
                                            _1077 = fast::normalize(_1069);
                                            _1078 = fast::normalize(_1070);
                                        }
                                        else
                                        {
                                            float _1029 = 1.0 / _1018;
                                            float _1030 = 1.0 / _1019;
                                            _1075 = _1030;
                                            _1076 = _1029;
                                            _1077 = _1005 * sqrt(_1030);
                                            _1078 = _1004 * sqrt(_1029);
                                        }
                                        float3 _1079 = cross(_1078, _1077);
                                        float3 _1085;
                                        if (dot(_1003, _1079) < 0.0)
                                        {
                                            _1085 = _1079 * (-1.0);
                                        }
                                        else
                                        {
                                            _1085 = _1079;
                                        }
                                        float _1086 = dot(_1085, _1003);
                                        float _1088 = dot(_1078, _1003) / _1086;
                                        float _1090 = dot(_1077, _1003) / _1086;
                                        float _1091 = _1086 * _1086;
                                        float _1092 = _1076 * _1091;
                                        float _1093 = _1075 * _1091;
                                        float _1094 = _1092 * _1093;
                                        float _1096 = 1.0 + (_1088 * _1088);
                                        float _1097 = _1090 * _1090;
                                        float4 _1107 = float4(_1094, ((_1094 * (_1096 + _1097)) - _1092) - _1093, (1.0 - (_1092 * _1096)) - (_1093 * (1.0 + _1097)), 1.0);
                                        float2 _1109 = _1107.yz * float2(0.3333333432674407958984375);
                                        float _1111 = _1109.y;
                                        float _1112 = _1109.x;
                                        float _1113 = -_1111;
                                        float _1115 = (_1113 * _1111) + _1112;
                                        float _1116 = -_1112;
                                        float _1118 = (_1116 * _1111) + _1094;
                                        float _1121 = dot(float2(_1111, _1116), float4(_1107.x, _1109.x, _1109.y, _1107.w).xy);
                                        float _1131 = sqrt(dot(float2(4.0 * _1115, -_1118), float3(_1115, _1118, _1121).zy));
                                        float _1134 = precise::atan2(_1131, -((((-2.0) * _1111) * _1115) + _1118)) * 0.3333333432674407958984375;
                                        float _1137 = 2.0 * sqrt(-_1115);
                                        float _1139 = _1137 * cos(_1134);
                                        float _1142 = _1137 * cos(_1134 + 2.0943334102630615234375);
                                        float _1147 = (((_1139 + _1142) > (2.0 * _1111)) ? _1139 : _1142) - _1111;
                                        float _1148 = -_1094;
                                        float _1150 = 2.0 * _1112;
                                        float _1156 = precise::atan2(_1094 * _1131, -((_1148 * _1118) + (_1150 * _1121))) * 0.3333333432674407958984375;
                                        float _1159 = 2.0 * sqrt(-_1121);
                                        float _1161 = _1159 * cos(_1156);
                                        float _1164 = _1159 * cos(_1156 + 2.0943334102630615234375);
                                        float _1168 = (((_1161 + _1164) < _1150) ? _1161 : _1164) + _1112;
                                        float _1171 = ((-_1147) * _1168) - _1148;
                                        float _1179 = _1148 / _1168;
                                        float _1180 = ((_1112 * _1171) - (_1111 * (_1147 * _1148))) / ((_1113 * _1171) + (_1112 * _1168));
                                        float3 _1181 = float3(_1179, _1180, _1147);
                                        float3 _1196;
                                        if ((_1179 < _1180) && (_1179 < _1147))
                                        {
                                            _1196 = _1181.yxz;
                                        }
                                        else
                                        {
                                            float3 _1194;
                                            if ((_1147 < _1179) && (_1147 < _1180))
                                            {
                                                _1194 = _1181.xzy;
                                            }
                                            else
                                            {
                                                _1194 = _1181;
                                            }
                                            _1196 = _1194;
                                        }
                                        float _1211 = -_1196.y;
                                        float _1213 = sqrt(_1211 / _1196.z);
                                        float _1215 = sqrt(_1211 / _1196.x);
                                        float _1223 = (_1213 * _1215) * rsqrt((1.0 + (_1213 * _1213)) * (1.0 + (_1215 * _1215)));
                                        _1237 = float3(_1223 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1092 * _1088) / (_1092 - _1196.y), (_1093 * _1090) / (_1093 - _1196.y), 1.0) * transpose(float3x3(_1078, _1077, _1085))).z * 0.5) + 0.5, _1223) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1474;
                                    do
                                    {
                                        float3 _1240 = _998 * _975;
                                        float3 _1241 = _1000 * _975;
                                        float3 _1242 = _1002 * _975;
                                        float _1244 = dot(cross(_1241, _1242), _1240);
                                        bool _1245 = _1244 < 9.9999999747524270787835121154785e-07;
                                        if (_949 && _1245)
                                        {
                                            _1474 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_934 && _1245) && (_1244 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1474 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1255 = dot(_1241, _1241);
                                        float _1256 = dot(_1242, _1242);
                                        float _1257 = dot(_1241, _1242);
                                        float _1259 = _1255 * _1256;
                                        float _1312;
                                        float _1313;
                                        float3 _1314;
                                        float3 _1315;
                                        if ((abs(_1257) / sqrt(_1259)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1272 = _1255 + _1256;
                                            float _1277 = 2.0 * sqrt(((-_1257) * _1257) + _1259);
                                            float _1280 = 0.5 * sqrt(_1272 - _1277);
                                            float _1283 = 0.5 * sqrt(_1272 + _1277);
                                            float _1284 = _1280 + _1283;
                                            float _1285 = _1280 - _1283;
                                            float _1286 = _1284 * _1284;
                                            float _1287 = _1285 * _1285;
                                            float3 _1306;
                                            float3 _1307;
                                            if (_1255 > _1256)
                                            {
                                                float3 _1299 = _1241 * _1257;
                                                _1306 = _1299 + (_1242 * (_1287 - _1255));
                                                _1307 = _1299 + (_1242 * (_1286 - _1255));
                                            }
                                            else
                                            {
                                                float3 _1292 = _1242 * _1257;
                                                _1306 = _1292 + (_1241 * (_1287 - _1256));
                                                _1307 = _1292 + (_1241 * (_1286 - _1256));
                                            }
                                            _1312 = 1.0 / _1287;
                                            _1313 = 1.0 / _1286;
                                            _1314 = fast::normalize(_1306);
                                            _1315 = fast::normalize(_1307);
                                        }
                                        else
                                        {
                                            float _1266 = 1.0 / _1255;
                                            float _1267 = 1.0 / _1256;
                                            _1312 = _1267;
                                            _1313 = _1266;
                                            _1314 = _1242 * sqrt(_1267);
                                            _1315 = _1241 * sqrt(_1266);
                                        }
                                        float3 _1316 = cross(_1315, _1314);
                                        float3 _1322;
                                        if (dot(_1240, _1316) < 0.0)
                                        {
                                            _1322 = _1316 * (-1.0);
                                        }
                                        else
                                        {
                                            _1322 = _1316;
                                        }
                                        float _1323 = dot(_1322, _1240);
                                        float _1325 = dot(_1315, _1240) / _1323;
                                        float _1327 = dot(_1314, _1240) / _1323;
                                        float _1328 = _1323 * _1323;
                                        float _1329 = _1313 * _1328;
                                        float _1330 = _1312 * _1328;
                                        float _1331 = _1329 * _1330;
                                        float _1333 = 1.0 + (_1325 * _1325);
                                        float _1334 = _1327 * _1327;
                                        float4 _1344 = float4(_1331, ((_1331 * (_1333 + _1334)) - _1329) - _1330, (1.0 - (_1329 * _1333)) - (_1330 * (1.0 + _1334)), 1.0);
                                        float2 _1346 = _1344.yz * float2(0.3333333432674407958984375);
                                        float _1348 = _1346.y;
                                        float _1349 = _1346.x;
                                        float _1350 = -_1348;
                                        float _1352 = (_1350 * _1348) + _1349;
                                        float _1353 = -_1349;
                                        float _1355 = (_1353 * _1348) + _1331;
                                        float _1358 = dot(float2(_1348, _1353), float4(_1344.x, _1346.x, _1346.y, _1344.w).xy);
                                        float _1368 = sqrt(dot(float2(4.0 * _1352, -_1355), float3(_1352, _1355, _1358).zy));
                                        float _1371 = precise::atan2(_1368, -((((-2.0) * _1348) * _1352) + _1355)) * 0.3333333432674407958984375;
                                        float _1374 = 2.0 * sqrt(-_1352);
                                        float _1376 = _1374 * cos(_1371);
                                        float _1379 = _1374 * cos(_1371 + 2.0943334102630615234375);
                                        float _1384 = (((_1376 + _1379) > (2.0 * _1348)) ? _1376 : _1379) - _1348;
                                        float _1385 = -_1331;
                                        float _1387 = 2.0 * _1349;
                                        float _1393 = precise::atan2(_1331 * _1368, -((_1385 * _1355) + (_1387 * _1358))) * 0.3333333432674407958984375;
                                        float _1396 = 2.0 * sqrt(-_1358);
                                        float _1398 = _1396 * cos(_1393);
                                        float _1401 = _1396 * cos(_1393 + 2.0943334102630615234375);
                                        float _1405 = (((_1398 + _1401) < _1387) ? _1398 : _1401) + _1349;
                                        float _1408 = ((-_1384) * _1405) - _1385;
                                        float _1416 = _1385 / _1405;
                                        float _1417 = ((_1349 * _1408) - (_1348 * (_1384 * _1385))) / ((_1350 * _1408) + (_1349 * _1405));
                                        float3 _1418 = float3(_1416, _1417, _1384);
                                        float3 _1433;
                                        if ((_1416 < _1417) && (_1416 < _1384))
                                        {
                                            _1433 = _1418.yxz;
                                        }
                                        else
                                        {
                                            float3 _1431;
                                            if ((_1384 < _1416) && (_1384 < _1417))
                                            {
                                                _1431 = _1418.xzy;
                                            }
                                            else
                                            {
                                                _1431 = _1418;
                                            }
                                            _1433 = _1431;
                                        }
                                        float _1448 = -_1433.y;
                                        float _1450 = sqrt(_1448 / _1433.z);
                                        float _1452 = sqrt(_1448 / _1433.x);
                                        float _1460 = (_1450 * _1452) * rsqrt((1.0 + (_1450 * _1450)) * (1.0 + (_1452 * _1452)));
                                        _1474 = float3(_1460 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1329 * _1325) / (_1329 - _1433.y), (_1330 * _1327) / (_1330 - _1433.y), 1.0) * transpose(float3x3(_1315, _1314, _1322))).z * 0.5) + 0.5, _1460) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1475 = _1237;
                                    _1476 = _1474;
                                }
                                else
                                {
                                    _1475 = float3(0.0);
                                    _1476 = float3(0.0);
                                }
                                _1787 = _1475;
                                _1788 = _1476;
                            }
                            _1797 = _1787;
                            _1798 = _1788 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_692].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _284), 0.0, 1.0)) * _968.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _968.y));
                            break;
                        } while(false);
                        _1799 = _1797;
                        _1800 = _1798;
                    }
                    else
                    {
                        float3 _861 = fast::normalize(_313 + _716);
                        float3 _864 = float3(_855);
                        float3 _865 = float3(fast::clamp(dot(_313, _861), 0.0, 1.0));
                        float3 _869 = _332 + (((_865 * 2.0) * _865) * _318);
                        float _870 = _869.x;
                        float3 _871 = float3(1.0) - _864;
                        float _872 = _871.x;
                        float3 _883;
                        _883.x = (_864 * ((mix(1.0, _870, (((_872 * _872) * _872) * _872) * _872) * mix(1.0, _870, _350)) * _331)).x;
                        float _885 = fast::clamp(dot(_284, _861), 0.0, 1.0);
                        float _889 = (((_885 * _359) - _885) * _885) + 1.0;
                        _1799 = _883;
                        _1800 = (mix(PER_MATERIAL.MatSpecColor.xyz, _388, float3(powr(1.0 - fast::clamp(dot(_716, _861), 0.0, 1.0), 5.0))) * ((_359 / (_889 * _889)) * (0.5 / ((_855 * _373) + (_325 * sqrt(((((-_855) * _359) + _855) * _855) + _359)))))) * _855;
                    }
                    _1806 = _645 + (_1800 * _848);
                    _1807 = _647 + (_848 * _1799.x);
                }
                else
                {
                    _1806 = _645;
                    _1807 = _647;
                }
                _646 = _1806;
                _648 = _1807;
            }
            else
            {
                _646 = _645;
                _648 = _647;
            }
            _643 = _642;
            _650 = _649;
            int _1810;
            uint _1812;
            uint _1813;
            int _1809 = _651;
            for (;;)
            {
                if (_650 < 8u)
                {
                    _1810 = int(spvFindLSB(_643 & uint((_1809 < 31) ? (~((1 << ((_1809 + 1) & 31)) - 1)) : 0)));
                    if (_1810 >= 0)
                    {
                        _652 = _1810;
                        break;
                    }
                    _1813 = _650 + 1u;
                    _1812 = Fwd_TileLightMask._m0[_1813 + _415];
                    _1809 = _1810;
                    _643 = _1812;
                    _650 = _1813;
                    continue;
                }
                else
                {
                    _652 = _1809;
                    break;
                }
            }
            _642 = _643;
            _645 = _646;
            _647 = _648;
            _649 = _650;
            _651 = _652;
            continue;
        }
        float3 _663 = ((_647 * ((_251 + (_251 * _271.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _645) + _203;
        float4 _664 = float4(_663.x, _663.y, _663.z, float4(0.0).w);
        _664.w = fast::clamp(powr((((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * in.in_var_COLOR0.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
        _1832 = float4(_664.x, _664.y, _664.z, _664.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1832;
    return out;
}

