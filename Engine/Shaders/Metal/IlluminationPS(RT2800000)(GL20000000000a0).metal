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
    float4 _1811;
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
            _1811 = float4(_201.x, _201.y, _201.z, float4(0.0).w);
            break;
        }
        float4 _220 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _221 = float3(_220.y, _220.x, _159.z);
        float2 _222 = _220.yx;
        _221.z = sqrt(fast::clamp(1.0 + dot(_222, -_222), 0.0, 1.0));
        float4 _235 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _237 = PER_MATERIAL.MatSpecColor.w * _235.x;
        float4 _243 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _245 = PER_MATERIAL.MatDifColor.xyz * _243.xyz;
        float4 _251 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _253 = PER_MATERIAL.MatSpecColor.xyz * _251.xyz;
        float4 _268 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _273 = ((_268.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _276 = _221.xy + _273.xy;
        float _280 = _237 + (_237 * _273.w);
        float3 _286 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_276.x, _276.y, _221.z));
        float2 _291 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _296 = _291 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _299 = int(_296.x);
        int _300 = int(_296.y);
        int3 _302 = int4(_299, _300, 0, 0).xyz;
        float3 _313 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_302.xy), uint(_302.z), 0).x);
        float3 _315 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _317 = fast::clamp(dot(_286, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _319 = 1.0 - precise::min(_280, 1.0);
        float _320 = _319 * _319;
        float3 _322 = fast::normalize(_315 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _326 = abs(dot(_286, _315));
        float _327 = _326 + 9.9999997473787516355514526367188e-06;
        float3 _328 = float3(_317);
        float3 _330 = float3(fast::clamp(dot(_315, _322), 0.0, 1.0));
        float _333 = mix(1.0, 0.662251651287078857421875, _320);
        float3 _334 = float3(0.5 * _320);
        float3 _338 = _334 + (((_330 * 2.0) * _330) * _320);
        float _339 = _338.x;
        float3 _340 = float3(1.0) - _328;
        float _341 = _340.x;
        float3 _347 = float3(1.0) - precise::max(float3(_327), float3(0.100000001490116119384765625));
        float _348 = _347.x;
        float _352 = (((_348 * _348) * _348) * _348) * _348;
        float _358 = 1.0 - _280;
        float _359 = _358 * _358;
        float _360 = precise::max(_359, 0.001000000047497451305389404296875);
        float _361 = _360 * _360;
        float _363 = fast::clamp(dot(_286, _322), 0.0, 1.0);
        float _367 = (((_363 * _361) - _363) * _363) + 1.0;
        float _375 = sqrt((((((-9.9999997473787516355514526367188e-06) - _326) * _361) + _327) * _327) + _361);
        float3 _390 = float3(fast::clamp(dot(_253, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _404 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _406 = _404.x;
        uint _417 = ((uint(_291.y * float(_404.y)) * _406) + uint(_291.x * float(_406))) * 8u;
        float3 _418 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _419 = -_418;
        float _421 = 6.0 - (_280 * 6.0);
        float _423 = fast::clamp(dot(_419, _286), 0.0, 1.0);
        float4 _427 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_423, _280), level(0.0));
        float3 _430 = mix(_427.xxx, _427.yyy, _253);
        float4 _433 = Fwd_RandomRotations.read(uint2(uint2(_296)), 0u);
        float _434 = _433.w;
        float _436 = fast::clamp(1.0 - _434, 0.0, 1.0);
        float _439 = fast::clamp(1.0 - (_434 * 1.5), 0.0, 1.0);
        float _440 = _436 * _436;
        float _442 = precise::max(_439 * _439, 0.300000011920928955078125);
        float _447 = fast::clamp((powr(_423 + _442, _280) - 1.0) + _442, 0.0, 1.0);
        float3 _451;
        float3 _454;
        _451 = ((mix(_253, _390, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _322), 0.0, 1.0), 5.0))) * ((_361 / (_367 * _367)) * (0.5 / ((_317 * _375) + (_327 * sqrt(((((-_317) * _361) + _317) * _317) + _361)))))) * _317) * _313;
        _454 = _313 * (_328 * ((mix(1.0, _339, (((_341 * _341) * _341) * _341) * _341) * mix(1.0, _339, _352)) * _333)).x;
        float3 _452;
        float3 _455;
        float _457;
        int _459;
        uint _461;
        uint _463;
        int _466;
        float _456 = 0.0;
        int _458 = -1;
        uint _460 = Fwd_TileLightMask._m0[_417];
        uint _462 = 0u;
        for (;;)
        {
            _466 = _458;
            _461 = _460;
            _463 = _462;
            int _467;
            uint _469;
            uint _470;
            for (;;)
            {
                if (_463 < 8u)
                {
                    _467 = int(spvFindLSB(_461 & uint((_466 < 31) ? (~((1 << ((_466 + 1) & 31)) - 1)) : 0)));
                    if (_467 >= 0)
                    {
                        _459 = _467;
                        break;
                    }
                    _470 = _463 + 1u;
                    _469 = Fwd_TileLightMask._m0[_470 + _417];
                    _466 = _467;
                    _461 = _469;
                    _463 = _470;
                    continue;
                }
                else
                {
                    _459 = _466;
                    break;
                }
            }
            uint _491 = uint(_459) + (_463 * 32u);
            int _494 = int(Fwd_TiledLightsShadeInfo._m0[_491].lightType);
            if ((_459 < 0) || (_494 > 4))
            {
                break;
            }
            if (((_494 == 1) && (_456 < 1.0)) && true)
            {
                float3 _517 = Fwd_TiledLightsShadeInfo._m0[_491].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _521 = dot(Fwd_TiledLightsShadeInfo._m0[_491].projectorMatrix[0u].xyz, _517);
                float _525 = dot(Fwd_TiledLightsShadeInfo._m0[_491].projectorMatrix[1u].xyz, _517);
                float _529 = dot(Fwd_TiledLightsShadeInfo._m0[_491].projectorMatrix[2u].xyz, _517);
                float3 _530 = float3(_521, _525, _529);
                float3 _641;
                float3 _642;
                float _643;
                if (((abs(_521) < 1.0) && (abs(_525) < 1.0)) && (abs(_529) < 1.0))
                {
                    float3 _541 = _530 * _530;
                    float3 _542 = _541.yzx;
                    float3 _543 = _541.zxy;
                    float3 _556 = (_530 * sqrt((float3(1.0) - ((_542 + _543) * 0.5)) + ((_542 * _543) * 0.3333333432674407958984375))) * 1.0;
                    float _562 = fast::clamp(fast::clamp(1.0 + dot(_556, -_556), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_491].attenuationParams)[1], 0.0, 1.0);
                    float _578 = (1.0 - _456) * (((_562 * _562) * (3.0 - (2.0 * _562))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_491].attenuationParams)[0]);
                    float _580 = float(Fwd_TiledLightsShadeInfo._m0[_491].resIndex & 65535u);
                    float4 _584 = float4(_286, _580);
                    float3 _594 = Fwd_TiledLightsShadeInfo._m0[_491].color.xyz * _578;
                    float3 _605 = fast::normalize(reflect(_418, _286));
                    float3 _611 = select((_517 + Fwd_TiledLightsShadeInfo._m0[_491].shadowMatrix[0u].xyz) / _605, (_517 + Fwd_TiledLightsShadeInfo._m0[_491].shadowMatrix[1u].xyz) / _605, _605 > float3(0.0));
                    float4 _624 = float4((-_517) + (_605 * precise::min(precise::min(_611.x, _611.y), _611.z)), _580);
                    _641 = _451 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _624.xyz, uint(rint(_624.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_491].resIndex >> 24u) & 255u), _421))).xyz) * _430).xyz * _594) * _447) * Fwd_TiledLightsShadeInfo._m0[_491].color.w);
                    _642 = _454 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _584.xyz, uint(rint(_584.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_491].resIndex >> 16u) & 255u))).xyz).xyz * _594) * _440);
                    _643 = _456 + _578;
                }
                else
                {
                    _641 = _451;
                    _642 = _454;
                    _643 = _456;
                }
                _452 = _641;
                _455 = _642;
                _457 = _643;
            }
            else
            {
                _452 = _451;
                _455 = _454;
                _457 = _456;
            }
            _451 = _452;
            _454 = _455;
            _456 = _457;
            _458 = _459;
            _460 = _461;
            _462 = _463;
            continue;
        }
        float3 _647;
        float3 _649;
        _647 = _451;
        _649 = _454;
        uint _645;
        float3 _648;
        float3 _650;
        uint _652;
        int _654;
        uint _644 = _461;
        uint _651 = _463;
        int _653 = _459;
        for (;;)
        {
            if (_653 < 0)
            {
                break;
            }
            uint _671 = uint(_653) + (_651 * 32u);
            int _674 = int(Fwd_TiledLightsShadeInfo._m0[_671].lightType);
            float3 _685 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _686 = Fwd_TiledLightsShadeInfo._m0[_671].posRad.xyz - _685;
            float _689 = length(_686);
            if ((true && (_674 > 4)) && (_689 < Fwd_TiledLightsShadeInfo._m0[_671].posRad.w))
            {
                float3 _695 = fast::normalize(_686);
                float _704 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_671].posRad.w - _689) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_671].posRad.w), 0.0, 1.0);
                float _708 = 1.0 + (precise::max(_689 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_671].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_671].attenuationParams)[0]);
                float _711 = (_704 * _704) / (_708 * _708);
                float3 _712 = Fwd_TiledLightsShadeInfo._m0[_671].color.xyz * _711;
                float3 _809;
                bool _810;
                bool _811;
                if (_674 == 6)
                {
                    float3 _806;
                    bool _807;
                    bool _808;
                    if (_711 > 0.0)
                    {
                        float4 _770 = float4(_685, 1.0) * Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix;
                        float _771 = _770.w;
                        float2 _774 = _770.xy / float2(_771);
                        float _776 = _774.x;
                        float _777 = _774.y;
                        bool _783 = ((_771 < 0.0) || (precise::min(_776, _777) < 0.0)) || (precise::max(_776, _777) > 1.0);
                        float3 _800;
                        if (_783)
                        {
                            _800 = _712;
                        }
                        else
                        {
                            float3 _794 = float3(_776, _777, float(Fwd_TiledLightsShadeInfo._m0[_671].resIndex & 65535u));
                            _800 = _712 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _794.xy, uint(rint(_794.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_671].resIndex >> 16u) & 255u))).xxx;
                        }
                        _806 = _800;
                        _807 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_671].shadowParams)[0] > 0.0) ? true : false;
                        _808 = _783 ? true : false;
                    }
                    else
                    {
                        _806 = _712;
                        _807 = false;
                        _808 = false;
                    }
                    _809 = _806;
                    _810 = _807;
                    _811 = _808;
                }
                else
                {
                    bool _717 = _674 == 7;
                    bool _759;
                    if (_717)
                    {
                        float3 _720 = abs(_686);
                        float _721 = _720.x;
                        float _722 = _720.y;
                        float _724 = _720.z;
                        _759 = Fwd_TiledLightsShadeInfo._m0[_671].resIndex != uint((((int(_721 > _722) * int(_721 > _724)) * int(_686.x == _721)) + ((int(_721 <= _722) * int(_722 > _724)) * (2 + int(_686.y == _722)))) + ((int(_721 <= _724) * int(_722 <= _724)) * (4 + int(_686.z == _724))));
                    }
                    else
                    {
                        _759 = false;
                    }
                    _809 = _712;
                    _810 = _717 ? true : false;
                    _811 = _759;
                }
                float3 _1785;
                float3 _1786;
                if (!_811)
                {
                    float _826;
                    if (_810)
                    {
                        uint3 _821 = uint3(int3(_299, _300, int(Fwd_TiledLightsShadeInfo._m0[_671].shadowMaskIndex)));
                        _826 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_821.xy), uint(_821.z), 0u)).x;
                    }
                    else
                    {
                        _826 = 1.0;
                    }
                    float3 _827 = _809 * _826;
                    float _834 = fast::clamp(dot(_286, _695), 0.0, 1.0);
                    float3 _1778;
                    float3 _1779;
                    if (_674 == 8)
                    {
                        float _890 = float(Fwd_TiledLightsShadeInfo._m0[_671].resIndex & 65535u);
                        float3 _1776;
                        float3 _1777;
                        do
                        {
                            float3 _897 = float3(Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[0].z);
                            float3 _901 = float3(Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[1].z);
                            float3 _905 = float3(Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[2].z);
                            float3 _909 = float3(Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[3].z);
                            uint _911 = uint(Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[0].w);
                            bool _913 = Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[1].w != 0.0;
                            bool _915 = Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[2].w != 0.0;
                            float3 _925 = _897 - in.in_var_TEXCOORD3.xyz;
                            bool _927 = dot(_925, cross(_901 - _897, _909 - _897)) < 0.0;
                            bool _928 = !_913;
                            if (_927 && _928)
                            {
                                _1776 = float3(0.0);
                                _1777 = float3(0.0);
                                break;
                            }
                            float _934 = fast::clamp(dot(_286, _419), 0.0, 1.0);
                            float2 _939 = (float2(precise::max(_359, 0.0199999995529651641845703125), sqrt(1.0 - _934)) * 0.984375) + float2(0.0078125);
                            float4 _943 = LTCTex_1.sample(SampStateTrilinearClamp, _939, level(0.0));
                            float4 _947 = LTCTex_2.sample(SampStateTrilinearClamp, _939, level(0.0));
                            float3x3 _954 = float3x3(float3(_943.x, 0.0, _943.z), float3(0.0, 1.0, 0.0), float3(_943.y, 0.0, _943.w));
                            float3 _957 = fast::normalize(_419 - (_286 * _934));
                            float3 _958 = cross(_286, _957);
                            float3 _1766;
                            float3 _1767;
                            if (_911 == 1u)
                            {
                                float3x3 _1456 = float3x3(_957, _958, _286);
                                float3x3 _1457 = _1456 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1458 = _925 * _1457;
                                float3 _1459 = _901 - in.in_var_TEXCOORD3.xyz;
                                float3 _1460 = _1459 * _1457;
                                float3 _1461 = _905 - in.in_var_TEXCOORD3.xyz;
                                float3 _1463 = _909 - in.in_var_TEXCOORD3.xyz;
                                float3 _1464 = _1463 * _1457;
                                float3 _1507;
                                if (_915)
                                {
                                    float3 _1467 = _1460 - _1458;
                                    float3 _1468 = _1464 - _1458;
                                    float3 _1469 = cross(_1467, _1468);
                                    float _1470 = dot(_1469, _1469);
                                    float _1471 = dot(_1469, _1458);
                                    float3 _1475 = ((_1469 * _1471) / float3(_1470)) - _1458;
                                    float _1476 = dot(_1467, _1468);
                                    float _1478 = 1.0 / dot(_1467, _1467);
                                    float3 _1481 = _1468 - ((_1467 * _1476) * _1478);
                                    float _1484 = dot(_1481, _1475) / dot(_1481, _1481);
                                    float3 _1499 = float3(float2(0.125) + (float2((dot(_1467, _1475) * _1478) - ((_1476 * _1478) * _1484), _1484) * 0.75), _890);
                                    _1507 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1499.xy, uint(rint(_1499.z)), level(log(2048.0 * (abs(_1471) / powr(_1470, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1507 = float3(1.0);
                                }
                                float3 _1508 = fast::normalize(_1458);
                                float3 _1509 = fast::normalize(_1460);
                                float3 _1510 = fast::normalize(_1461 * _1457);
                                float3 _1511 = fast::normalize(_1464);
                                float _1512 = dot(_1508, _1509);
                                float _1513 = abs(_1512);
                                float _1521 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1513)) * _1513)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1513) * _1513));
                                float _1532 = dot(_1509, _1510);
                                float _1533 = abs(_1532);
                                float _1541 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1533)) * _1533)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1533) * _1533));
                                float _1553 = dot(_1510, _1511);
                                float _1554 = abs(_1553);
                                float _1562 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1554)) * _1554)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1554) * _1554));
                                float _1574 = dot(_1511, _1508);
                                float _1575 = abs(_1574);
                                float _1583 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1575)) * _1575)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1575) * _1575));
                                float3 _1594 = (((cross(_1508, _1509) * ((_1512 > 0.0) ? _1521 : ((0.5 * rsqrt(precise::max(1.0 - (_1512 * _1512), 1.0000000116860974230803549289703e-07))) - _1521))) + (cross(_1509, _1510) * ((_1532 > 0.0) ? _1541 : ((0.5 * rsqrt(precise::max(1.0 - (_1532 * _1532), 1.0000000116860974230803549289703e-07))) - _1541)))) + (cross(_1510, _1511) * ((_1553 > 0.0) ? _1562 : ((0.5 * rsqrt(precise::max(1.0 - (_1553 * _1553), 1.0000000116860974230803549289703e-07))) - _1562)))) + (cross(_1511, _1508) * ((_1574 > 0.0) ? _1583 : ((0.5 * rsqrt(precise::max(1.0 - (_1574 * _1574), 1.0000000116860974230803549289703e-07))) - _1583)));
                                float _1595 = length(_1594);
                                float _1596 = _1594.z;
                                float3x3 _1613 = _1456 * _954;
                                float3 _1614 = _925 * _1613;
                                float3 _1615 = _1459 * _1613;
                                float3 _1617 = _1463 * _1613;
                                float3 _1660;
                                if (_915)
                                {
                                    float3 _1620 = _1615 - _1614;
                                    float3 _1621 = _1617 - _1614;
                                    float3 _1622 = cross(_1620, _1621);
                                    float _1623 = dot(_1622, _1622);
                                    float _1624 = dot(_1622, _1614);
                                    float3 _1628 = ((_1622 * _1624) / float3(_1623)) - _1614;
                                    float _1629 = dot(_1620, _1621);
                                    float _1631 = 1.0 / dot(_1620, _1620);
                                    float3 _1634 = _1621 - ((_1620 * _1629) * _1631);
                                    float _1637 = dot(_1634, _1628) / dot(_1634, _1634);
                                    float3 _1652 = float3(float2(0.125) + (float2((dot(_1620, _1628) * _1631) - ((_1629 * _1631) * _1637), _1637) * 0.75), _890);
                                    _1660 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1652.xy, uint(rint(_1652.z)), level(log(2048.0 * (abs(_1624) / powr(_1623, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1660 = float3(1.0);
                                }
                                float3 _1661 = fast::normalize(_1614);
                                float3 _1662 = fast::normalize(_1615);
                                float3 _1663 = fast::normalize(_1461 * _1613);
                                float3 _1664 = fast::normalize(_1617);
                                float _1665 = dot(_1661, _1662);
                                float _1666 = abs(_1665);
                                float _1674 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1666)) * _1666)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1666) * _1666));
                                float _1685 = dot(_1662, _1663);
                                float _1686 = abs(_1685);
                                float _1694 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1686)) * _1686)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1686) * _1686));
                                float _1706 = dot(_1663, _1664);
                                float _1707 = abs(_1706);
                                float _1715 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1707)) * _1707)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1707) * _1707));
                                float _1727 = dot(_1664, _1661);
                                float _1728 = abs(_1727);
                                float _1736 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1728)) * _1728)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1728) * _1728));
                                float3 _1747 = (((cross(_1661, _1662) * ((_1665 > 0.0) ? _1674 : ((0.5 * rsqrt(precise::max(1.0 - (_1665 * _1665), 1.0000000116860974230803549289703e-07))) - _1674))) + (cross(_1662, _1663) * ((_1685 > 0.0) ? _1694 : ((0.5 * rsqrt(precise::max(1.0 - (_1685 * _1685), 1.0000000116860974230803549289703e-07))) - _1694)))) + (cross(_1663, _1664) * ((_1706 > 0.0) ? _1715 : ((0.5 * rsqrt(precise::max(1.0 - (_1706 * _1706), 1.0000000116860974230803549289703e-07))) - _1715)))) + (cross(_1664, _1661) * ((_1727 > 0.0) ? _1736 : ((0.5 * rsqrt(precise::max(1.0 - (_1727 * _1727), 1.0000000116860974230803549289703e-07))) - _1736)));
                                float _1748 = length(_1747);
                                float _1749 = _1747.z;
                                _1766 = float3(_1595 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_927 ? (-_1596) : _1596) / _1595) * 0.5) + 0.5, _1595) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1507;
                                _1767 = float3(_1748 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_927 ? (-_1749) : _1749) / _1748) * 0.5) + 0.5, _1748) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1660;
                            }
                            else
                            {
                                float3 _1454;
                                float3 _1455;
                                if (_911 == 2u)
                                {
                                    float3 _977;
                                    float3 _979;
                                    float3 _981;
                                    float3 _1216;
                                    do
                                    {
                                        float3x3 _970 = float3x3(_957, _958, _286);
                                        float3 _971 = _925 * _970;
                                        float3 _973 = (_901 - in.in_var_TEXCOORD3.xyz) * _970;
                                        float3 _975 = (_905 - in.in_var_TEXCOORD3.xyz) * _970;
                                        _977 = (_971 + _975) * 0.5;
                                        _979 = (_973 - _975) * 0.5;
                                        _981 = (_973 - _971) * 0.5;
                                        float3 _982 = _977 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _983 = _979 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _984 = _981 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _986 = dot(cross(_983, _984), _982);
                                        bool _987 = _986 < 9.9999999747524270787835121154785e-07;
                                        if (_928 && _987)
                                        {
                                            _1216 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_913 && _987) && (_986 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1216 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _997 = dot(_983, _983);
                                        float _998 = dot(_984, _984);
                                        float _999 = dot(_983, _984);
                                        float _1001 = _997 * _998;
                                        float _1054;
                                        float _1055;
                                        float3 _1056;
                                        float3 _1057;
                                        if ((abs(_999) / sqrt(_1001)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1014 = _997 + _998;
                                            float _1019 = 2.0 * sqrt(((-_999) * _999) + _1001);
                                            float _1022 = 0.5 * sqrt(_1014 - _1019);
                                            float _1025 = 0.5 * sqrt(_1014 + _1019);
                                            float _1026 = _1022 + _1025;
                                            float _1027 = _1022 - _1025;
                                            float _1028 = _1026 * _1026;
                                            float _1029 = _1027 * _1027;
                                            float3 _1048;
                                            float3 _1049;
                                            if (_997 > _998)
                                            {
                                                float3 _1041 = _983 * _999;
                                                _1048 = _1041 + (_984 * (_1029 - _997));
                                                _1049 = _1041 + (_984 * (_1028 - _997));
                                            }
                                            else
                                            {
                                                float3 _1034 = _984 * _999;
                                                _1048 = _1034 + (_983 * (_1029 - _998));
                                                _1049 = _1034 + (_983 * (_1028 - _998));
                                            }
                                            _1054 = 1.0 / _1029;
                                            _1055 = 1.0 / _1028;
                                            _1056 = fast::normalize(_1048);
                                            _1057 = fast::normalize(_1049);
                                        }
                                        else
                                        {
                                            float _1008 = 1.0 / _997;
                                            float _1009 = 1.0 / _998;
                                            _1054 = _1009;
                                            _1055 = _1008;
                                            _1056 = _984 * sqrt(_1009);
                                            _1057 = _983 * sqrt(_1008);
                                        }
                                        float3 _1058 = cross(_1057, _1056);
                                        float3 _1064;
                                        if (dot(_982, _1058) < 0.0)
                                        {
                                            _1064 = _1058 * (-1.0);
                                        }
                                        else
                                        {
                                            _1064 = _1058;
                                        }
                                        float _1065 = dot(_1064, _982);
                                        float _1067 = dot(_1057, _982) / _1065;
                                        float _1069 = dot(_1056, _982) / _1065;
                                        float _1070 = _1065 * _1065;
                                        float _1071 = _1055 * _1070;
                                        float _1072 = _1054 * _1070;
                                        float _1073 = _1071 * _1072;
                                        float _1075 = 1.0 + (_1067 * _1067);
                                        float _1076 = _1069 * _1069;
                                        float4 _1086 = float4(_1073, ((_1073 * (_1075 + _1076)) - _1071) - _1072, (1.0 - (_1071 * _1075)) - (_1072 * (1.0 + _1076)), 1.0);
                                        float2 _1088 = _1086.yz * float2(0.3333333432674407958984375);
                                        float _1090 = _1088.y;
                                        float _1091 = _1088.x;
                                        float _1092 = -_1090;
                                        float _1094 = (_1092 * _1090) + _1091;
                                        float _1095 = -_1091;
                                        float _1097 = (_1095 * _1090) + _1073;
                                        float _1100 = dot(float2(_1090, _1095), float4(_1086.x, _1088.x, _1088.y, _1086.w).xy);
                                        float _1110 = sqrt(dot(float2(4.0 * _1094, -_1097), float3(_1094, _1097, _1100).zy));
                                        float _1113 = precise::atan2(_1110, -((((-2.0) * _1090) * _1094) + _1097)) * 0.3333333432674407958984375;
                                        float _1116 = 2.0 * sqrt(-_1094);
                                        float _1118 = _1116 * cos(_1113);
                                        float _1121 = _1116 * cos(_1113 + 2.0943334102630615234375);
                                        float _1126 = (((_1118 + _1121) > (2.0 * _1090)) ? _1118 : _1121) - _1090;
                                        float _1127 = -_1073;
                                        float _1129 = 2.0 * _1091;
                                        float _1135 = precise::atan2(_1073 * _1110, -((_1127 * _1097) + (_1129 * _1100))) * 0.3333333432674407958984375;
                                        float _1138 = 2.0 * sqrt(-_1100);
                                        float _1140 = _1138 * cos(_1135);
                                        float _1143 = _1138 * cos(_1135 + 2.0943334102630615234375);
                                        float _1147 = (((_1140 + _1143) < _1129) ? _1140 : _1143) + _1091;
                                        float _1150 = ((-_1126) * _1147) - _1127;
                                        float _1158 = _1127 / _1147;
                                        float _1159 = ((_1091 * _1150) - (_1090 * (_1126 * _1127))) / ((_1092 * _1150) + (_1091 * _1147));
                                        float3 _1160 = float3(_1158, _1159, _1126);
                                        float3 _1175;
                                        if ((_1158 < _1159) && (_1158 < _1126))
                                        {
                                            _1175 = _1160.yxz;
                                        }
                                        else
                                        {
                                            float3 _1173;
                                            if ((_1126 < _1158) && (_1126 < _1159))
                                            {
                                                _1173 = _1160.xzy;
                                            }
                                            else
                                            {
                                                _1173 = _1160;
                                            }
                                            _1175 = _1173;
                                        }
                                        float _1190 = -_1175.y;
                                        float _1192 = sqrt(_1190 / _1175.z);
                                        float _1194 = sqrt(_1190 / _1175.x);
                                        float _1202 = (_1192 * _1194) * rsqrt((1.0 + (_1192 * _1192)) * (1.0 + (_1194 * _1194)));
                                        _1216 = float3(_1202 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1071 * _1067) / (_1071 - _1175.y), (_1072 * _1069) / (_1072 - _1175.y), 1.0) * transpose(float3x3(_1057, _1056, _1064))).z * 0.5) + 0.5, _1202) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1453;
                                    do
                                    {
                                        float3 _1219 = _977 * _954;
                                        float3 _1220 = _979 * _954;
                                        float3 _1221 = _981 * _954;
                                        float _1223 = dot(cross(_1220, _1221), _1219);
                                        bool _1224 = _1223 < 9.9999999747524270787835121154785e-07;
                                        if (_928 && _1224)
                                        {
                                            _1453 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_913 && _1224) && (_1223 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1453 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1234 = dot(_1220, _1220);
                                        float _1235 = dot(_1221, _1221);
                                        float _1236 = dot(_1220, _1221);
                                        float _1238 = _1234 * _1235;
                                        float _1291;
                                        float _1292;
                                        float3 _1293;
                                        float3 _1294;
                                        if ((abs(_1236) / sqrt(_1238)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1251 = _1234 + _1235;
                                            float _1256 = 2.0 * sqrt(((-_1236) * _1236) + _1238);
                                            float _1259 = 0.5 * sqrt(_1251 - _1256);
                                            float _1262 = 0.5 * sqrt(_1251 + _1256);
                                            float _1263 = _1259 + _1262;
                                            float _1264 = _1259 - _1262;
                                            float _1265 = _1263 * _1263;
                                            float _1266 = _1264 * _1264;
                                            float3 _1285;
                                            float3 _1286;
                                            if (_1234 > _1235)
                                            {
                                                float3 _1278 = _1220 * _1236;
                                                _1285 = _1278 + (_1221 * (_1266 - _1234));
                                                _1286 = _1278 + (_1221 * (_1265 - _1234));
                                            }
                                            else
                                            {
                                                float3 _1271 = _1221 * _1236;
                                                _1285 = _1271 + (_1220 * (_1266 - _1235));
                                                _1286 = _1271 + (_1220 * (_1265 - _1235));
                                            }
                                            _1291 = 1.0 / _1266;
                                            _1292 = 1.0 / _1265;
                                            _1293 = fast::normalize(_1285);
                                            _1294 = fast::normalize(_1286);
                                        }
                                        else
                                        {
                                            float _1245 = 1.0 / _1234;
                                            float _1246 = 1.0 / _1235;
                                            _1291 = _1246;
                                            _1292 = _1245;
                                            _1293 = _1221 * sqrt(_1246);
                                            _1294 = _1220 * sqrt(_1245);
                                        }
                                        float3 _1295 = cross(_1294, _1293);
                                        float3 _1301;
                                        if (dot(_1219, _1295) < 0.0)
                                        {
                                            _1301 = _1295 * (-1.0);
                                        }
                                        else
                                        {
                                            _1301 = _1295;
                                        }
                                        float _1302 = dot(_1301, _1219);
                                        float _1304 = dot(_1294, _1219) / _1302;
                                        float _1306 = dot(_1293, _1219) / _1302;
                                        float _1307 = _1302 * _1302;
                                        float _1308 = _1292 * _1307;
                                        float _1309 = _1291 * _1307;
                                        float _1310 = _1308 * _1309;
                                        float _1312 = 1.0 + (_1304 * _1304);
                                        float _1313 = _1306 * _1306;
                                        float4 _1323 = float4(_1310, ((_1310 * (_1312 + _1313)) - _1308) - _1309, (1.0 - (_1308 * _1312)) - (_1309 * (1.0 + _1313)), 1.0);
                                        float2 _1325 = _1323.yz * float2(0.3333333432674407958984375);
                                        float _1327 = _1325.y;
                                        float _1328 = _1325.x;
                                        float _1329 = -_1327;
                                        float _1331 = (_1329 * _1327) + _1328;
                                        float _1332 = -_1328;
                                        float _1334 = (_1332 * _1327) + _1310;
                                        float _1337 = dot(float2(_1327, _1332), float4(_1323.x, _1325.x, _1325.y, _1323.w).xy);
                                        float _1347 = sqrt(dot(float2(4.0 * _1331, -_1334), float3(_1331, _1334, _1337).zy));
                                        float _1350 = precise::atan2(_1347, -((((-2.0) * _1327) * _1331) + _1334)) * 0.3333333432674407958984375;
                                        float _1353 = 2.0 * sqrt(-_1331);
                                        float _1355 = _1353 * cos(_1350);
                                        float _1358 = _1353 * cos(_1350 + 2.0943334102630615234375);
                                        float _1363 = (((_1355 + _1358) > (2.0 * _1327)) ? _1355 : _1358) - _1327;
                                        float _1364 = -_1310;
                                        float _1366 = 2.0 * _1328;
                                        float _1372 = precise::atan2(_1310 * _1347, -((_1364 * _1334) + (_1366 * _1337))) * 0.3333333432674407958984375;
                                        float _1375 = 2.0 * sqrt(-_1337);
                                        float _1377 = _1375 * cos(_1372);
                                        float _1380 = _1375 * cos(_1372 + 2.0943334102630615234375);
                                        float _1384 = (((_1377 + _1380) < _1366) ? _1377 : _1380) + _1328;
                                        float _1387 = ((-_1363) * _1384) - _1364;
                                        float _1395 = _1364 / _1384;
                                        float _1396 = ((_1328 * _1387) - (_1327 * (_1363 * _1364))) / ((_1329 * _1387) + (_1328 * _1384));
                                        float3 _1397 = float3(_1395, _1396, _1363);
                                        float3 _1412;
                                        if ((_1395 < _1396) && (_1395 < _1363))
                                        {
                                            _1412 = _1397.yxz;
                                        }
                                        else
                                        {
                                            float3 _1410;
                                            if ((_1363 < _1395) && (_1363 < _1396))
                                            {
                                                _1410 = _1397.xzy;
                                            }
                                            else
                                            {
                                                _1410 = _1397;
                                            }
                                            _1412 = _1410;
                                        }
                                        float _1427 = -_1412.y;
                                        float _1429 = sqrt(_1427 / _1412.z);
                                        float _1431 = sqrt(_1427 / _1412.x);
                                        float _1439 = (_1429 * _1431) * rsqrt((1.0 + (_1429 * _1429)) * (1.0 + (_1431 * _1431)));
                                        _1453 = float3(_1439 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1308 * _1304) / (_1308 - _1412.y), (_1309 * _1306) / (_1309 - _1412.y), 1.0) * transpose(float3x3(_1294, _1293, _1301))).z * 0.5) + 0.5, _1439) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1454 = _1216;
                                    _1455 = _1453;
                                }
                                else
                                {
                                    _1454 = float3(0.0);
                                    _1455 = float3(0.0);
                                }
                                _1766 = _1454;
                                _1767 = _1455;
                            }
                            _1776 = _1766;
                            _1777 = _1767 * (((_253 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_671].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _286), 0.0, 1.0)) * _947.x) + ((float3(1.0) - _253) * _947.y));
                            break;
                        } while(false);
                        _1778 = _1776;
                        _1779 = _1777;
                    }
                    else
                    {
                        float3 _840 = fast::normalize(_315 + _695);
                        float3 _843 = float3(_834);
                        float3 _844 = float3(fast::clamp(dot(_315, _840), 0.0, 1.0));
                        float3 _848 = _334 + (((_844 * 2.0) * _844) * _320);
                        float _849 = _848.x;
                        float3 _850 = float3(1.0) - _843;
                        float _851 = _850.x;
                        float3 _862;
                        _862.x = (_843 * ((mix(1.0, _849, (((_851 * _851) * _851) * _851) * _851) * mix(1.0, _849, _352)) * _333)).x;
                        float _864 = fast::clamp(dot(_286, _840), 0.0, 1.0);
                        float _868 = (((_864 * _361) - _864) * _864) + 1.0;
                        _1778 = _862;
                        _1779 = (mix(_253, _390, float3(powr(1.0 - fast::clamp(dot(_695, _840), 0.0, 1.0), 5.0))) * ((_361 / (_868 * _868)) * (0.5 / ((_834 * _375) + (_327 * sqrt(((((-_834) * _361) + _834) * _834) + _361)))))) * _834;
                    }
                    _1785 = _647 + (_1779 * _827);
                    _1786 = _649 + (_827 * _1778.x);
                }
                else
                {
                    _1785 = _647;
                    _1786 = _649;
                }
                _648 = _1785;
                _650 = _1786;
            }
            else
            {
                _648 = _647;
                _650 = _649;
            }
            _645 = _644;
            _652 = _651;
            int _1789;
            uint _1791;
            uint _1792;
            int _1788 = _653;
            for (;;)
            {
                if (_652 < 8u)
                {
                    _1789 = int(spvFindLSB(_645 & uint((_1788 < 31) ? (~((1 << ((_1788 + 1) & 31)) - 1)) : 0)));
                    if (_1789 >= 0)
                    {
                        _654 = _1789;
                        break;
                    }
                    _1792 = _652 + 1u;
                    _1791 = Fwd_TileLightMask._m0[_1792 + _417];
                    _1788 = _1789;
                    _645 = _1791;
                    _652 = _1792;
                    continue;
                }
                else
                {
                    _654 = _1788;
                    break;
                }
            }
            _644 = _645;
            _647 = _648;
            _649 = _650;
            _651 = _652;
            _653 = _654;
            continue;
        }
        float3 _665 = ((_649 * ((_245 + (_245 * _273.z)) * fast::clamp(1.0 - dot(_253, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _647) + _201;
        float4 _666 = float4(_665.x, _665.y, _665.z, float4(0.0).w);
        _666.w = 1.0;
        _1811 = float4(_666.x, _666.y, _666.z, _666.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1811;
    return out;
}

