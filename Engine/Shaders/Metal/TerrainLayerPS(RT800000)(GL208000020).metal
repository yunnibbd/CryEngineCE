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

constant float3 _152 = {};

struct TerrainLayerPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TerrainLayerPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3_centroid [[user(locn3)]];
};

fragment TerrainLayerPS_out TerrainLayerPS(TerrainLayerPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(1)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(2)]], texture2d<float> LTCTex_2 [[texture(0)]], texture2d_array<float> Fwd_SunShadowMask [[texture(1)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(2)]], texture2d<float> LTCTex_1 [[texture(3)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(4)]], texture2d_array<float> Fwd_SpotTexArray [[texture(5)]], texture2d<float> terrainBaseTex [[texture(6)]], texture2d<float> Fwd_RandomRotations [[texture(7)]], texture2d<float> terrainNormTex [[texture(8)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(9)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialBilinearClamp [[sampler(2)]])
{
    TerrainLayerPS_out out = {};
    float4 _162 = terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float4 _174 = terrainNormTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float2 _177 = (_174.xz - float2(0.5)) * 2.0;
    float3 _178 = float3(_177.x, _177.y, _174.y);
    float _179 = _177.x;
    float _181 = _177.y;
    _178.z = sqrt(fast::clamp(1.019999980926513671875 - ((_179 * _179) + (_181 * _181)), 0.0, 1.0));
    float3 _191 = mix(float3(in.in_var_TEXCOORD1.xyz), _178, float3(in.in_var_TEXCOORD0.z));
    float2 _196 = in.in_var_TEXCOORD3_centroid.xy / float2(in.in_var_TEXCOORD3_centroid.w);
    float2 _201 = _196 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _204 = int(_201.x);
    int _205 = int(_201.y);
    int3 _207 = int4(_204, _205, 0, 0).xyz;
    float3 _218 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_207.xy), uint(_207.z), 0).x);
    float3 _220 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _222 = fast::clamp(dot(_191, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _224 = 1.0 - precise::min(0.100000001490116119384765625, 1.0);
    float _225 = _224 * _224;
    float3 _227 = fast::normalize(_220 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _231 = abs(dot(_191, _220));
    float _232 = _231 + 9.9999997473787516355514526367188e-06;
    float3 _233 = float3(_222);
    float3 _235 = float3(fast::clamp(dot(_220, _227), 0.0, 1.0));
    float _238 = mix(1.0, 0.662251651287078857421875, _225);
    float3 _239 = float3(0.5 * _225);
    float3 _243 = _239 + (((_235 * 2.0) * _235) * _225);
    float _244 = _243.x;
    float3 _245 = float3(1.0) - _233;
    float _246 = _245.x;
    float3 _252 = float3(1.0) - precise::max(float3(_232), float3(0.100000001490116119384765625));
    float _253 = _252.x;
    float _257 = (((_253 * _253) * _253) * _253) * _253;
    float _263 = precise::max(0.809999942779541015625, 0.001000000047497451305389404296875);
    float _264 = _263 * _263;
    float _266 = fast::clamp(dot(_191, _227), 0.0, 1.0);
    float _270 = (((_266 * _264) - _266) * _266) + 1.0;
    float _278 = sqrt((((((-9.9999997473787516355514526367188e-06) - _231) * _264) + _232) * _232) + _264);
    uint2 _303 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _305 = _303.x;
    uint _316 = ((uint(_196.y * float(_303.y)) * _305) + uint(_196.x * float(_305))) * 8u;
    float3 _317 = fast::normalize(in.in_var_TEXCOORD2.xyz);
    float3 _318 = -_317;
    float _320 = fast::clamp(dot(_318, _191), 0.0, 1.0);
    float4 _324 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_320, 0.100000001490116119384765625), level(0.0));
    float3 _327 = mix(_324.xxx, _324.yyy, float3(0.001000000047497451305389404296875));
    float4 _330 = Fwd_RandomRotations.read(uint2(uint2(_201)), 0u);
    float _331 = _330.w;
    float _333 = fast::clamp(1.0 - _331, 0.0, 1.0);
    float _336 = fast::clamp(1.0 - (_331 * 1.5), 0.0, 1.0);
    float _337 = _333 * _333;
    float _339 = precise::max(_336 * _336, 0.300000011920928955078125);
    float _344 = fast::clamp((powr(_320 + _339, 0.100000001490116119384765625) - 1.0) + _339, 0.0, 1.0);
    float3 _348;
    float3 _351;
    _348 = ((mix(float3(0.001000000047497451305389404296875), float3(0.0499995015561580657958984375), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _227), 0.0, 1.0), 5.0))) * ((_264 / (_270 * _270)) * (0.5 / ((_222 * _278) + (_232 * sqrt(((((-_222) * _264) + _222) * _222) + _264)))))) * _222) * _218;
    _351 = _218 * (_233 * ((mix(1.0, _244, (((_246 * _246) * _246) * _246) * _246) * mix(1.0, _244, _257)) * _238)).x;
    float3 _349;
    float3 _352;
    float _354;
    int _356;
    uint _358;
    uint _360;
    int _363;
    float _353 = 0.0;
    int _355 = -1;
    uint _357 = Fwd_TileLightMask._m0[_316];
    uint _359 = 0u;
    for (;;)
    {
        _363 = _355;
        _358 = _357;
        _360 = _359;
        int _364;
        uint _366;
        uint _367;
        for (;;)
        {
            if (_360 < 8u)
            {
                _364 = int(spvFindLSB(_358 & uint((_363 < 31) ? (~((1 << ((_363 + 1) & 31)) - 1)) : 0)));
                if (_364 >= 0)
                {
                    _356 = _364;
                    break;
                }
                _367 = _360 + 1u;
                _366 = Fwd_TileLightMask._m0[_367 + _316];
                _363 = _364;
                _358 = _366;
                _360 = _367;
                continue;
            }
            else
            {
                _356 = _363;
                break;
            }
        }
        uint _388 = uint(_356) + (_360 * 32u);
        int _391 = int(Fwd_TiledLightsShadeInfo._m0[_388].lightType);
        if ((_356 < 0) || (_391 > 4))
        {
            break;
        }
        if (((_391 == 1) && (_353 < 1.0)) && true)
        {
            float3 _414 = Fwd_TiledLightsShadeInfo._m0[_388].posRad.xyz - (in.in_var_TEXCOORD2.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _418 = dot(Fwd_TiledLightsShadeInfo._m0[_388].projectorMatrix[0u].xyz, _414);
            float _422 = dot(Fwd_TiledLightsShadeInfo._m0[_388].projectorMatrix[1u].xyz, _414);
            float _426 = dot(Fwd_TiledLightsShadeInfo._m0[_388].projectorMatrix[2u].xyz, _414);
            float3 _427 = float3(_418, _422, _426);
            float3 _538;
            float3 _539;
            float _540;
            if (((abs(_418) < 1.0) && (abs(_422) < 1.0)) && (abs(_426) < 1.0))
            {
                float3 _438 = _427 * _427;
                float3 _439 = _438.yzx;
                float3 _440 = _438.zxy;
                float3 _453 = (_427 * sqrt((float3(1.0) - ((_439 + _440) * 0.5)) + ((_439 * _440) * 0.3333333432674407958984375))) * 1.0;
                float _459 = fast::clamp(fast::clamp(1.0 + dot(_453, -_453), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_388].attenuationParams)[1], 0.0, 1.0);
                float _475 = (1.0 - _353) * (((_459 * _459) * (3.0 - (2.0 * _459))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_388].attenuationParams)[0]);
                float _477 = float(Fwd_TiledLightsShadeInfo._m0[_388].resIndex & 65535u);
                float4 _481 = float4(_191, _477);
                float3 _491 = Fwd_TiledLightsShadeInfo._m0[_388].color.xyz * _475;
                float3 _502 = fast::normalize(reflect(_317, _191));
                float3 _508 = select((_414 + Fwd_TiledLightsShadeInfo._m0[_388].shadowMatrix[0u].xyz) / _502, (_414 + Fwd_TiledLightsShadeInfo._m0[_388].shadowMatrix[1u].xyz) / _502, _502 > float3(0.0));
                float4 _521 = float4((-_414) + (_502 * precise::min(precise::min(_508.x, _508.y), _508.z)), _477);
                _538 = _348 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _521.xyz, uint(rint(_521.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_388].resIndex >> 24u) & 255u), 5.400000095367431640625))).xyz) * _327).xyz * _491) * _344) * Fwd_TiledLightsShadeInfo._m0[_388].color.w);
                _539 = _351 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _481.xyz, uint(rint(_481.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_388].resIndex >> 16u) & 255u))).xyz).xyz * _491) * _337);
                _540 = _353 + _475;
            }
            else
            {
                _538 = _348;
                _539 = _351;
                _540 = _353;
            }
            _349 = _538;
            _352 = _539;
            _354 = _540;
        }
        else
        {
            _349 = _348;
            _352 = _351;
            _354 = _353;
        }
        _348 = _349;
        _351 = _352;
        _353 = _354;
        _355 = _356;
        _357 = _358;
        _359 = _360;
        continue;
    }
    float3 _544;
    float3 _546;
    _544 = _348;
    _546 = _351;
    uint _542;
    float3 _545;
    float3 _547;
    uint _549;
    int _551;
    uint _541 = _358;
    uint _548 = _360;
    int _550 = _356;
    for (;;)
    {
        if (_550 < 0)
        {
            break;
        }
        uint _564 = uint(_550) + (_548 * 32u);
        int _567 = int(Fwd_TiledLightsShadeInfo._m0[_564].lightType);
        float3 _578 = in.in_var_TEXCOORD2.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _579 = Fwd_TiledLightsShadeInfo._m0[_564].posRad.xyz - _578;
        float _582 = length(_579);
        if ((true && (_567 > 4)) && (_582 < Fwd_TiledLightsShadeInfo._m0[_564].posRad.w))
        {
            float3 _588 = fast::normalize(_579);
            float _597 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_564].posRad.w - _582) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_564].posRad.w), 0.0, 1.0);
            float _601 = 1.0 + (precise::max(_582 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_564].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_564].attenuationParams)[0]);
            float _604 = (_597 * _597) / (_601 * _601);
            float3 _605 = Fwd_TiledLightsShadeInfo._m0[_564].color.xyz * _604;
            float3 _702;
            bool _703;
            bool _704;
            if (_567 == 6)
            {
                float3 _699;
                bool _700;
                bool _701;
                if (_604 > 0.0)
                {
                    float4 _663 = float4(_578, 1.0) * Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix;
                    float _664 = _663.w;
                    float2 _667 = _663.xy / float2(_664);
                    float _669 = _667.x;
                    float _670 = _667.y;
                    bool _676 = ((_664 < 0.0) || (precise::min(_669, _670) < 0.0)) || (precise::max(_669, _670) > 1.0);
                    float3 _693;
                    if (_676)
                    {
                        _693 = _605;
                    }
                    else
                    {
                        float3 _687 = float3(_669, _670, float(Fwd_TiledLightsShadeInfo._m0[_564].resIndex & 65535u));
                        _693 = _605 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _687.xy, uint(rint(_687.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_564].resIndex >> 16u) & 255u))).xxx;
                    }
                    _699 = _693;
                    _700 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_564].shadowParams)[0] > 0.0) ? true : false;
                    _701 = _676 ? true : false;
                }
                else
                {
                    _699 = _605;
                    _700 = false;
                    _701 = false;
                }
                _702 = _699;
                _703 = _700;
                _704 = _701;
            }
            else
            {
                bool _610 = _567 == 7;
                bool _652;
                if (_610)
                {
                    float3 _613 = abs(_579);
                    float _614 = _613.x;
                    float _615 = _613.y;
                    float _617 = _613.z;
                    _652 = Fwd_TiledLightsShadeInfo._m0[_564].resIndex != uint((((int(_614 > _615) * int(_614 > _617)) * int(_579.x == _614)) + ((int(_614 <= _615) * int(_615 > _617)) * (2 + int(_579.y == _615)))) + ((int(_614 <= _617) * int(_615 <= _617)) * (4 + int(_579.z == _617))));
                }
                else
                {
                    _652 = false;
                }
                _702 = _605;
                _703 = _610 ? true : false;
                _704 = _652;
            }
            float3 _1677;
            float3 _1678;
            if (!_704)
            {
                float _719;
                if (_703)
                {
                    uint3 _714 = uint3(int3(_204, _205, int(Fwd_TiledLightsShadeInfo._m0[_564].shadowMaskIndex)));
                    _719 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_714.xy), uint(_714.z), 0u)).x;
                }
                else
                {
                    _719 = 1.0;
                }
                float3 _720 = _702 * _719;
                float _727 = fast::clamp(dot(_191, _588), 0.0, 1.0);
                float3 _1670;
                float3 _1671;
                if (_567 == 8)
                {
                    float _783 = float(Fwd_TiledLightsShadeInfo._m0[_564].resIndex & 65535u);
                    float3 _1668;
                    float3 _1669;
                    do
                    {
                        float3 _790 = float3(Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[0].z);
                        float3 _794 = float3(Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[1].z);
                        float3 _798 = float3(Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[2].z);
                        float3 _802 = float3(Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[3].z);
                        uint _804 = uint(Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[0].w);
                        bool _806 = Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[1].w != 0.0;
                        bool _808 = Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[2].w != 0.0;
                        float3 _818 = _790 - in.in_var_TEXCOORD2.xyz;
                        bool _820 = dot(_818, cross(_794 - _790, _802 - _790)) < 0.0;
                        bool _821 = !_806;
                        if (_820 && _821)
                        {
                            _1668 = float3(0.0);
                            _1669 = float3(0.0);
                            break;
                        }
                        float _827 = fast::clamp(dot(_191, _318), 0.0, 1.0);
                        float2 _832 = (float2(precise::max(0.809999942779541015625, 0.0199999995529651641845703125), sqrt(1.0 - _827)) * 0.984375) + float2(0.0078125);
                        float4 _836 = LTCTex_1.sample(SampStateTrilinearClamp, _832, level(0.0));
                        float4 _840 = LTCTex_2.sample(SampStateTrilinearClamp, _832, level(0.0));
                        float3x3 _847 = float3x3(float3(_836.x, 0.0, _836.z), float3(0.0, 1.0, 0.0), float3(_836.y, 0.0, _836.w));
                        float3 _850 = fast::normalize(_318 - (_191 * _827));
                        float3 _851 = cross(_191, _850);
                        float3 _1659;
                        float3 _1660;
                        if (_804 == 1u)
                        {
                            float3x3 _1349 = float3x3(_850, _851, _191);
                            float3x3 _1350 = _1349 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1351 = _818 * _1350;
                            float3 _1352 = _794 - in.in_var_TEXCOORD2.xyz;
                            float3 _1353 = _1352 * _1350;
                            float3 _1354 = _798 - in.in_var_TEXCOORD2.xyz;
                            float3 _1356 = _802 - in.in_var_TEXCOORD2.xyz;
                            float3 _1357 = _1356 * _1350;
                            float3 _1400;
                            if (_808)
                            {
                                float3 _1360 = _1353 - _1351;
                                float3 _1361 = _1357 - _1351;
                                float3 _1362 = cross(_1360, _1361);
                                float _1363 = dot(_1362, _1362);
                                float _1364 = dot(_1362, _1351);
                                float3 _1368 = ((_1362 * _1364) / float3(_1363)) - _1351;
                                float _1369 = dot(_1360, _1361);
                                float _1371 = 1.0 / dot(_1360, _1360);
                                float3 _1374 = _1361 - ((_1360 * _1369) * _1371);
                                float _1377 = dot(_1374, _1368) / dot(_1374, _1374);
                                float3 _1392 = float3(float2(0.125) + (float2((dot(_1360, _1368) * _1371) - ((_1369 * _1371) * _1377), _1377) * 0.75), _783);
                                _1400 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1392.xy, uint(rint(_1392.z)), level(log(2048.0 * (abs(_1364) / powr(_1363, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1400 = float3(1.0);
                            }
                            float3 _1401 = fast::normalize(_1351);
                            float3 _1402 = fast::normalize(_1353);
                            float3 _1403 = fast::normalize(_1354 * _1350);
                            float3 _1404 = fast::normalize(_1357);
                            float _1405 = dot(_1401, _1402);
                            float _1406 = abs(_1405);
                            float _1414 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1406)) * _1406)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1406) * _1406));
                            float _1425 = dot(_1402, _1403);
                            float _1426 = abs(_1425);
                            float _1434 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1426)) * _1426)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1426) * _1426));
                            float _1446 = dot(_1403, _1404);
                            float _1447 = abs(_1446);
                            float _1455 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1447)) * _1447)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1447) * _1447));
                            float _1467 = dot(_1404, _1401);
                            float _1468 = abs(_1467);
                            float _1476 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1468)) * _1468)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1468) * _1468));
                            float3 _1487 = (((cross(_1401, _1402) * ((_1405 > 0.0) ? _1414 : ((0.5 * rsqrt(precise::max(1.0 - (_1405 * _1405), 1.0000000116860974230803549289703e-07))) - _1414))) + (cross(_1402, _1403) * ((_1425 > 0.0) ? _1434 : ((0.5 * rsqrt(precise::max(1.0 - (_1425 * _1425), 1.0000000116860974230803549289703e-07))) - _1434)))) + (cross(_1403, _1404) * ((_1446 > 0.0) ? _1455 : ((0.5 * rsqrt(precise::max(1.0 - (_1446 * _1446), 1.0000000116860974230803549289703e-07))) - _1455)))) + (cross(_1404, _1401) * ((_1467 > 0.0) ? _1476 : ((0.5 * rsqrt(precise::max(1.0 - (_1467 * _1467), 1.0000000116860974230803549289703e-07))) - _1476)));
                            float _1488 = length(_1487);
                            float _1489 = _1487.z;
                            float3x3 _1506 = _1349 * _847;
                            float3 _1507 = _818 * _1506;
                            float3 _1508 = _1352 * _1506;
                            float3 _1510 = _1356 * _1506;
                            float3 _1553;
                            if (_808)
                            {
                                float3 _1513 = _1508 - _1507;
                                float3 _1514 = _1510 - _1507;
                                float3 _1515 = cross(_1513, _1514);
                                float _1516 = dot(_1515, _1515);
                                float _1517 = dot(_1515, _1507);
                                float3 _1521 = ((_1515 * _1517) / float3(_1516)) - _1507;
                                float _1522 = dot(_1513, _1514);
                                float _1524 = 1.0 / dot(_1513, _1513);
                                float3 _1527 = _1514 - ((_1513 * _1522) * _1524);
                                float _1530 = dot(_1527, _1521) / dot(_1527, _1527);
                                float3 _1545 = float3(float2(0.125) + (float2((dot(_1513, _1521) * _1524) - ((_1522 * _1524) * _1530), _1530) * 0.75), _783);
                                _1553 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1545.xy, uint(rint(_1545.z)), level(log(2048.0 * (abs(_1517) / powr(_1516, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1553 = float3(1.0);
                            }
                            float3 _1554 = fast::normalize(_1507);
                            float3 _1555 = fast::normalize(_1508);
                            float3 _1556 = fast::normalize(_1354 * _1506);
                            float3 _1557 = fast::normalize(_1510);
                            float _1558 = dot(_1554, _1555);
                            float _1559 = abs(_1558);
                            float _1567 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1559)) * _1559)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1559) * _1559));
                            float _1578 = dot(_1555, _1556);
                            float _1579 = abs(_1578);
                            float _1587 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1579)) * _1579)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1579) * _1579));
                            float _1599 = dot(_1556, _1557);
                            float _1600 = abs(_1599);
                            float _1608 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1600)) * _1600)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1600) * _1600));
                            float _1620 = dot(_1557, _1554);
                            float _1621 = abs(_1620);
                            float _1629 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1621)) * _1621)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1621) * _1621));
                            float3 _1640 = (((cross(_1554, _1555) * ((_1558 > 0.0) ? _1567 : ((0.5 * rsqrt(precise::max(1.0 - (_1558 * _1558), 1.0000000116860974230803549289703e-07))) - _1567))) + (cross(_1555, _1556) * ((_1578 > 0.0) ? _1587 : ((0.5 * rsqrt(precise::max(1.0 - (_1578 * _1578), 1.0000000116860974230803549289703e-07))) - _1587)))) + (cross(_1556, _1557) * ((_1599 > 0.0) ? _1608 : ((0.5 * rsqrt(precise::max(1.0 - (_1599 * _1599), 1.0000000116860974230803549289703e-07))) - _1608)))) + (cross(_1557, _1554) * ((_1620 > 0.0) ? _1629 : ((0.5 * rsqrt(precise::max(1.0 - (_1620 * _1620), 1.0000000116860974230803549289703e-07))) - _1629)));
                            float _1641 = length(_1640);
                            float _1642 = _1640.z;
                            _1659 = float3(_1488 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_820 ? (-_1489) : _1489) / _1488) * 0.5) + 0.5, _1488) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1400;
                            _1660 = float3(_1641 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_820 ? (-_1642) : _1642) / _1641) * 0.5) + 0.5, _1641) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1553;
                        }
                        else
                        {
                            float3 _1347;
                            float3 _1348;
                            if (_804 == 2u)
                            {
                                float3 _870;
                                float3 _872;
                                float3 _874;
                                float3 _1109;
                                do
                                {
                                    float3x3 _863 = float3x3(_850, _851, _191);
                                    float3 _864 = _818 * _863;
                                    float3 _866 = (_794 - in.in_var_TEXCOORD2.xyz) * _863;
                                    float3 _868 = (_798 - in.in_var_TEXCOORD2.xyz) * _863;
                                    _870 = (_864 + _868) * 0.5;
                                    _872 = (_866 - _868) * 0.5;
                                    _874 = (_866 - _864) * 0.5;
                                    float3 _875 = _870 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _876 = _872 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _877 = _874 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _879 = dot(cross(_876, _877), _875);
                                    bool _880 = _879 < 9.9999999747524270787835121154785e-07;
                                    if (_821 && _880)
                                    {
                                        _1109 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_806 && _880) && (_879 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1109 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _890 = dot(_876, _876);
                                    float _891 = dot(_877, _877);
                                    float _892 = dot(_876, _877);
                                    float _894 = _890 * _891;
                                    float _947;
                                    float _948;
                                    float3 _949;
                                    float3 _950;
                                    if ((abs(_892) / sqrt(_894)) > 0.001000000047497451305389404296875)
                                    {
                                        float _907 = _890 + _891;
                                        float _912 = 2.0 * sqrt(((-_892) * _892) + _894);
                                        float _915 = 0.5 * sqrt(_907 - _912);
                                        float _918 = 0.5 * sqrt(_907 + _912);
                                        float _919 = _915 + _918;
                                        float _920 = _915 - _918;
                                        float _921 = _919 * _919;
                                        float _922 = _920 * _920;
                                        float3 _941;
                                        float3 _942;
                                        if (_890 > _891)
                                        {
                                            float3 _934 = _876 * _892;
                                            _941 = _934 + (_877 * (_922 - _890));
                                            _942 = _934 + (_877 * (_921 - _890));
                                        }
                                        else
                                        {
                                            float3 _927 = _877 * _892;
                                            _941 = _927 + (_876 * (_922 - _891));
                                            _942 = _927 + (_876 * (_921 - _891));
                                        }
                                        _947 = 1.0 / _922;
                                        _948 = 1.0 / _921;
                                        _949 = fast::normalize(_941);
                                        _950 = fast::normalize(_942);
                                    }
                                    else
                                    {
                                        float _901 = 1.0 / _890;
                                        float _902 = 1.0 / _891;
                                        _947 = _902;
                                        _948 = _901;
                                        _949 = _877 * sqrt(_902);
                                        _950 = _876 * sqrt(_901);
                                    }
                                    float3 _951 = cross(_950, _949);
                                    float3 _957;
                                    if (dot(_875, _951) < 0.0)
                                    {
                                        _957 = _951 * (-1.0);
                                    }
                                    else
                                    {
                                        _957 = _951;
                                    }
                                    float _958 = dot(_957, _875);
                                    float _960 = dot(_950, _875) / _958;
                                    float _962 = dot(_949, _875) / _958;
                                    float _963 = _958 * _958;
                                    float _964 = _948 * _963;
                                    float _965 = _947 * _963;
                                    float _966 = _964 * _965;
                                    float _968 = 1.0 + (_960 * _960);
                                    float _969 = _962 * _962;
                                    float4 _979 = float4(_966, ((_966 * (_968 + _969)) - _964) - _965, (1.0 - (_964 * _968)) - (_965 * (1.0 + _969)), 1.0);
                                    float2 _981 = _979.yz * float2(0.3333333432674407958984375);
                                    float _983 = _981.y;
                                    float _984 = _981.x;
                                    float _985 = -_983;
                                    float _987 = (_985 * _983) + _984;
                                    float _988 = -_984;
                                    float _990 = (_988 * _983) + _966;
                                    float _993 = dot(float2(_983, _988), float4(_979.x, _981.x, _981.y, _979.w).xy);
                                    float _1003 = sqrt(dot(float2(4.0 * _987, -_990), float3(_987, _990, _993).zy));
                                    float _1006 = precise::atan2(_1003, -((((-2.0) * _983) * _987) + _990)) * 0.3333333432674407958984375;
                                    float _1009 = 2.0 * sqrt(-_987);
                                    float _1011 = _1009 * cos(_1006);
                                    float _1014 = _1009 * cos(_1006 + 2.0943334102630615234375);
                                    float _1019 = (((_1011 + _1014) > (2.0 * _983)) ? _1011 : _1014) - _983;
                                    float _1020 = -_966;
                                    float _1022 = 2.0 * _984;
                                    float _1028 = precise::atan2(_966 * _1003, -((_1020 * _990) + (_1022 * _993))) * 0.3333333432674407958984375;
                                    float _1031 = 2.0 * sqrt(-_993);
                                    float _1033 = _1031 * cos(_1028);
                                    float _1036 = _1031 * cos(_1028 + 2.0943334102630615234375);
                                    float _1040 = (((_1033 + _1036) < _1022) ? _1033 : _1036) + _984;
                                    float _1043 = ((-_1019) * _1040) - _1020;
                                    float _1051 = _1020 / _1040;
                                    float _1052 = ((_984 * _1043) - (_983 * (_1019 * _1020))) / ((_985 * _1043) + (_984 * _1040));
                                    float3 _1053 = float3(_1051, _1052, _1019);
                                    float3 _1068;
                                    if ((_1051 < _1052) && (_1051 < _1019))
                                    {
                                        _1068 = _1053.yxz;
                                    }
                                    else
                                    {
                                        float3 _1066;
                                        if ((_1019 < _1051) && (_1019 < _1052))
                                        {
                                            _1066 = _1053.xzy;
                                        }
                                        else
                                        {
                                            _1066 = _1053;
                                        }
                                        _1068 = _1066;
                                    }
                                    float _1083 = -_1068.y;
                                    float _1085 = sqrt(_1083 / _1068.z);
                                    float _1087 = sqrt(_1083 / _1068.x);
                                    float _1095 = (_1085 * _1087) * rsqrt((1.0 + (_1085 * _1085)) * (1.0 + (_1087 * _1087)));
                                    _1109 = float3(_1095 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_964 * _960) / (_964 - _1068.y), (_965 * _962) / (_965 - _1068.y), 1.0) * transpose(float3x3(_950, _949, _957))).z * 0.5) + 0.5, _1095) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1346;
                                do
                                {
                                    float3 _1112 = _870 * _847;
                                    float3 _1113 = _872 * _847;
                                    float3 _1114 = _874 * _847;
                                    float _1116 = dot(cross(_1113, _1114), _1112);
                                    bool _1117 = _1116 < 9.9999999747524270787835121154785e-07;
                                    if (_821 && _1117)
                                    {
                                        _1346 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_806 && _1117) && (_1116 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1346 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1127 = dot(_1113, _1113);
                                    float _1128 = dot(_1114, _1114);
                                    float _1129 = dot(_1113, _1114);
                                    float _1131 = _1127 * _1128;
                                    float _1184;
                                    float _1185;
                                    float3 _1186;
                                    float3 _1187;
                                    if ((abs(_1129) / sqrt(_1131)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1144 = _1127 + _1128;
                                        float _1149 = 2.0 * sqrt(((-_1129) * _1129) + _1131);
                                        float _1152 = 0.5 * sqrt(_1144 - _1149);
                                        float _1155 = 0.5 * sqrt(_1144 + _1149);
                                        float _1156 = _1152 + _1155;
                                        float _1157 = _1152 - _1155;
                                        float _1158 = _1156 * _1156;
                                        float _1159 = _1157 * _1157;
                                        float3 _1178;
                                        float3 _1179;
                                        if (_1127 > _1128)
                                        {
                                            float3 _1171 = _1113 * _1129;
                                            _1178 = _1171 + (_1114 * (_1159 - _1127));
                                            _1179 = _1171 + (_1114 * (_1158 - _1127));
                                        }
                                        else
                                        {
                                            float3 _1164 = _1114 * _1129;
                                            _1178 = _1164 + (_1113 * (_1159 - _1128));
                                            _1179 = _1164 + (_1113 * (_1158 - _1128));
                                        }
                                        _1184 = 1.0 / _1159;
                                        _1185 = 1.0 / _1158;
                                        _1186 = fast::normalize(_1178);
                                        _1187 = fast::normalize(_1179);
                                    }
                                    else
                                    {
                                        float _1138 = 1.0 / _1127;
                                        float _1139 = 1.0 / _1128;
                                        _1184 = _1139;
                                        _1185 = _1138;
                                        _1186 = _1114 * sqrt(_1139);
                                        _1187 = _1113 * sqrt(_1138);
                                    }
                                    float3 _1188 = cross(_1187, _1186);
                                    float3 _1194;
                                    if (dot(_1112, _1188) < 0.0)
                                    {
                                        _1194 = _1188 * (-1.0);
                                    }
                                    else
                                    {
                                        _1194 = _1188;
                                    }
                                    float _1195 = dot(_1194, _1112);
                                    float _1197 = dot(_1187, _1112) / _1195;
                                    float _1199 = dot(_1186, _1112) / _1195;
                                    float _1200 = _1195 * _1195;
                                    float _1201 = _1185 * _1200;
                                    float _1202 = _1184 * _1200;
                                    float _1203 = _1201 * _1202;
                                    float _1205 = 1.0 + (_1197 * _1197);
                                    float _1206 = _1199 * _1199;
                                    float4 _1216 = float4(_1203, ((_1203 * (_1205 + _1206)) - _1201) - _1202, (1.0 - (_1201 * _1205)) - (_1202 * (1.0 + _1206)), 1.0);
                                    float2 _1218 = _1216.yz * float2(0.3333333432674407958984375);
                                    float _1220 = _1218.y;
                                    float _1221 = _1218.x;
                                    float _1222 = -_1220;
                                    float _1224 = (_1222 * _1220) + _1221;
                                    float _1225 = -_1221;
                                    float _1227 = (_1225 * _1220) + _1203;
                                    float _1230 = dot(float2(_1220, _1225), float4(_1216.x, _1218.x, _1218.y, _1216.w).xy);
                                    float _1240 = sqrt(dot(float2(4.0 * _1224, -_1227), float3(_1224, _1227, _1230).zy));
                                    float _1243 = precise::atan2(_1240, -((((-2.0) * _1220) * _1224) + _1227)) * 0.3333333432674407958984375;
                                    float _1246 = 2.0 * sqrt(-_1224);
                                    float _1248 = _1246 * cos(_1243);
                                    float _1251 = _1246 * cos(_1243 + 2.0943334102630615234375);
                                    float _1256 = (((_1248 + _1251) > (2.0 * _1220)) ? _1248 : _1251) - _1220;
                                    float _1257 = -_1203;
                                    float _1259 = 2.0 * _1221;
                                    float _1265 = precise::atan2(_1203 * _1240, -((_1257 * _1227) + (_1259 * _1230))) * 0.3333333432674407958984375;
                                    float _1268 = 2.0 * sqrt(-_1230);
                                    float _1270 = _1268 * cos(_1265);
                                    float _1273 = _1268 * cos(_1265 + 2.0943334102630615234375);
                                    float _1277 = (((_1270 + _1273) < _1259) ? _1270 : _1273) + _1221;
                                    float _1280 = ((-_1256) * _1277) - _1257;
                                    float _1288 = _1257 / _1277;
                                    float _1289 = ((_1221 * _1280) - (_1220 * (_1256 * _1257))) / ((_1222 * _1280) + (_1221 * _1277));
                                    float3 _1290 = float3(_1288, _1289, _1256);
                                    float3 _1305;
                                    if ((_1288 < _1289) && (_1288 < _1256))
                                    {
                                        _1305 = _1290.yxz;
                                    }
                                    else
                                    {
                                        float3 _1303;
                                        if ((_1256 < _1288) && (_1256 < _1289))
                                        {
                                            _1303 = _1290.xzy;
                                        }
                                        else
                                        {
                                            _1303 = _1290;
                                        }
                                        _1305 = _1303;
                                    }
                                    float _1320 = -_1305.y;
                                    float _1322 = sqrt(_1320 / _1305.z);
                                    float _1324 = sqrt(_1320 / _1305.x);
                                    float _1332 = (_1322 * _1324) * rsqrt((1.0 + (_1322 * _1322)) * (1.0 + (_1324 * _1324)));
                                    _1346 = float3(_1332 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1201 * _1197) / (_1201 - _1305.y), (_1202 * _1199) / (_1202 - _1305.y), 1.0) * transpose(float3x3(_1187, _1186, _1194))).z * 0.5) + 0.5, _1332) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1347 = _1109;
                                _1348 = _1346;
                            }
                            else
                            {
                                _1347 = float3(0.0);
                                _1348 = float3(0.0);
                            }
                            _1659 = _1347;
                            _1660 = _1348;
                        }
                        _1668 = _1659;
                        _1669 = _1660 * (((float3(0.001000000047497451305389404296875) * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD2.xyz, _191), 0.0, 1.0)) * _840.x) + (float3(0.999000012874603271484375) * _840.y));
                        break;
                    } while(false);
                    _1670 = _1668;
                    _1671 = _1669;
                }
                else
                {
                    float3 _733 = fast::normalize(_220 + _588);
                    float3 _736 = float3(_727);
                    float3 _737 = float3(fast::clamp(dot(_220, _733), 0.0, 1.0));
                    float3 _741 = _239 + (((_737 * 2.0) * _737) * _225);
                    float _742 = _741.x;
                    float3 _743 = float3(1.0) - _736;
                    float _744 = _743.x;
                    float3 _755;
                    _755.x = (_736 * ((mix(1.0, _742, (((_744 * _744) * _744) * _744) * _744) * mix(1.0, _742, _257)) * _238)).x;
                    float _757 = fast::clamp(dot(_191, _733), 0.0, 1.0);
                    float _761 = (((_757 * _264) - _757) * _757) + 1.0;
                    _1670 = _755;
                    _1671 = (mix(float3(0.001000000047497451305389404296875), float3(0.0499995015561580657958984375), float3(powr(1.0 - fast::clamp(dot(_588, _733), 0.0, 1.0), 5.0))) * ((_264 / (_761 * _761)) * (0.5 / ((_727 * _278) + (_232 * sqrt(((((-_727) * _264) + _727) * _727) + _264)))))) * _727;
                }
                _1677 = _544 + (_1671 * _720);
                _1678 = _546 + (_720 * _1670.x);
            }
            else
            {
                _1677 = _544;
                _1678 = _546;
            }
            _545 = _1677;
            _547 = _1678;
        }
        else
        {
            _545 = _544;
            _547 = _546;
        }
        _542 = _541;
        _549 = _548;
        int _1681;
        uint _1683;
        uint _1684;
        int _1680 = _550;
        for (;;)
        {
            if (_549 < 8u)
            {
                _1681 = int(spvFindLSB(_542 & uint((_1680 < 31) ? (~((1 << ((_1680 + 1) & 31)) - 1)) : 0)));
                if (_1681 >= 0)
                {
                    _551 = _1681;
                    break;
                }
                _1684 = _549 + 1u;
                _1683 = Fwd_TileLightMask._m0[_1684 + _316];
                _1680 = _1681;
                _542 = _1683;
                _549 = _1684;
                continue;
            }
            else
            {
                _551 = _1680;
                break;
            }
        }
        _541 = _542;
        _544 = _545;
        _546 = _547;
        _548 = _549;
        _550 = _551;
        continue;
    }
    float3 _558 = (_546 * ((_162 * CBPerViewGlobal.CV_TerrainInfo.x).xyz * 0.999000012874603271484375)) + _544;
    float4 _559 = float4(_558.x, _558.y, _558.z, float4(0.0).w);
    _559.w = 1.0;
    out.out_var_SV_Target0 = float4(_559.x, _559.y, _559.z, _559.w);
    return out;
}

