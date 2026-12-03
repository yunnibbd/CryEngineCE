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
    char _m2_pad[96];
    float4 CM_DetailTilingAndAlphaRef;
    char _m3_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m4_pad[128];
    float _0VertexAlphaBlendFactor_1_2_3;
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

constant float3 _133 = {};

struct VegetationPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct VegetationPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(3)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(4)]], texture2d_array<float> Fwd_SpotTexArray [[texture(5)]], texture2d<float> Fwd_RandomRotations [[texture(6)]], texture2d<float> diffuseTex [[texture(7)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(8)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    float3 _148 = fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _151 = fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07));
    float4 _158 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _159 = float3(_158.y, _158.x, _133.z);
    float2 _160 = _158.yx;
    _159.z = sqrt(fast::clamp(1.0 + dot(_160, -_160), 0.0, 1.0));
    float4 _173 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _175 = PER_MATERIAL.MatSpecColor.w * _173.x;
    float4 _182 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _189 = fast::normalize(float3x3(_148, _151, cross(_148, _151) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) * _159);
    float2 _194 = in.in_var_TEXCOORD2.xy / float2(in.in_var_TEXCOORD2.w);
    float2 _199 = _194 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _202 = int(_199.x);
    int _203 = int(_199.y);
    int3 _205 = int4(_202, _203, 0, 0).xyz;
    float3 _216 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_205.xy), uint(_205.z), 0).x);
    float3 _218 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _220 = fast::clamp(dot(_189, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _221 = 1.0 - _175;
    float _223 = precise::max(_221 * _221, 0.001000000047497451305389404296875);
    float _224 = _223 * _223;
    float3 _226 = fast::normalize(_218 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _228 = fast::clamp(dot(_189, _226), 0.0, 1.0);
    float _232 = (((_228 * _224) - _228) * _228) + 1.0;
    float _236 = abs(dot(_189, _218));
    float _237 = _236 + 9.9999997473787516355514526367188e-06;
    float _243 = sqrt((((((-9.9999997473787516355514526367188e-06) - _236) * _224) + _237) * _237) + _224);
    float3 _258 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    float _268 = 1.0 - precise::min(_175, 1.0);
    float _269 = _268 * _268;
    float3 _272 = float3(_220);
    float3 _274 = float3(fast::clamp(dot(_218, _226), 0.0, 1.0));
    float _277 = mix(1.0, 0.662251651287078857421875, _269);
    float3 _278 = float3(0.5 * _269);
    float3 _282 = _278 + (((_274 * 2.0) * _274) * _269);
    float _283 = _282.x;
    float3 _284 = float3(1.0) - _272;
    float _285 = _284.x;
    float3 _291 = float3(1.0) - precise::max(float3(_237), float3(0.100000001490116119384765625));
    float _292 = _291.x;
    float _296 = (((_292 * _292) * _292) * _292) * _292;
    uint2 _307 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _309 = _307.x;
    uint _320 = ((uint(_194.y * float(_307.y)) * _309) + uint(_194.x * float(_309))) * 8u;
    float3 _321 = fast::normalize(in.in_var_TEXCOORD1.xyz);
    float _324 = 6.0 - (_175 * 6.0);
    float _326 = fast::clamp(dot(-_321, _189), 0.0, 1.0);
    float4 _330 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_326, _175), level(0.0));
    float3 _333 = mix(_330.xxx, _330.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _336 = Fwd_RandomRotations.read(uint2(uint2(_199)), 0u);
    float _337 = _336.w;
    float _339 = fast::clamp(1.0 - _337, 0.0, 1.0);
    float _342 = fast::clamp(1.0 - (_337 * 1.5), 0.0, 1.0);
    float _343 = _339 * _339;
    float _345 = precise::max(_342 * _342, 0.300000011920928955078125);
    float _350 = fast::clamp((powr(_326 + _345, _175) - 1.0) + _345, 0.0, 1.0);
    float3 _354;
    float3 _357;
    _354 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _258, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _226), 0.0, 1.0), 5.0))) * ((_224 / (_232 * _232)) * (0.5 / ((_220 * _243) + (_237 * sqrt(((((-_220) * _224) + _220) * _220) + _224)))))) * _220) * _216;
    _357 = _216 * (_272 * ((mix(1.0, _283, (((_285 * _285) * _285) * _285) * _285) * mix(1.0, _283, _296)) * _277)).x;
    float3 _355;
    float3 _358;
    float _360;
    int _362;
    uint _364;
    uint _366;
    int _369;
    float _359 = 0.0;
    int _361 = -1;
    uint _363 = Fwd_TileLightMask._m0[_320];
    uint _365 = 0u;
    for (;;)
    {
        _369 = _361;
        _364 = _363;
        _366 = _365;
        int _370;
        uint _372;
        uint _373;
        for (;;)
        {
            if (_366 < 8u)
            {
                _370 = int(spvFindLSB(_364 & uint((_369 < 31) ? (~((1 << ((_369 + 1) & 31)) - 1)) : 0)));
                if (_370 >= 0)
                {
                    _362 = _370;
                    break;
                }
                _373 = _366 + 1u;
                _372 = Fwd_TileLightMask._m0[_373 + _320];
                _369 = _370;
                _364 = _372;
                _366 = _373;
                continue;
            }
            else
            {
                _362 = _369;
                break;
            }
        }
        uint _394 = uint(_362) + (_366 * 32u);
        int _397 = int(Fwd_TiledLightsShadeInfo._m0[_394].lightType);
        if ((_362 < 0) || (_397 > 4))
        {
            break;
        }
        if (((_397 == 1) && (_359 < 1.0)) && true)
        {
            float3 _420 = Fwd_TiledLightsShadeInfo._m0[_394].posRad.xyz - (in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _424 = dot(Fwd_TiledLightsShadeInfo._m0[_394].projectorMatrix[0u].xyz, _420);
            float _428 = dot(Fwd_TiledLightsShadeInfo._m0[_394].projectorMatrix[1u].xyz, _420);
            float _432 = dot(Fwd_TiledLightsShadeInfo._m0[_394].projectorMatrix[2u].xyz, _420);
            float3 _433 = float3(_424, _428, _432);
            float3 _544;
            float3 _545;
            float _546;
            if (((abs(_424) < 1.0) && (abs(_428) < 1.0)) && (abs(_432) < 1.0))
            {
                float3 _444 = _433 * _433;
                float3 _445 = _444.yzx;
                float3 _446 = _444.zxy;
                float3 _459 = (_433 * sqrt((float3(1.0) - ((_445 + _446) * 0.5)) + ((_445 * _446) * 0.3333333432674407958984375))) * 1.0;
                float _465 = fast::clamp(fast::clamp(1.0 + dot(_459, -_459), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_394].attenuationParams)[1], 0.0, 1.0);
                float _481 = (1.0 - _359) * (((_465 * _465) * (3.0 - (2.0 * _465))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_394].attenuationParams)[0]);
                float _483 = float(Fwd_TiledLightsShadeInfo._m0[_394].resIndex & 65535u);
                float4 _487 = float4(_189, _483);
                float3 _497 = Fwd_TiledLightsShadeInfo._m0[_394].color.xyz * _481;
                float3 _508 = fast::normalize(reflect(_321, _189));
                float3 _514 = select((_420 + Fwd_TiledLightsShadeInfo._m0[_394].shadowMatrix[0u].xyz) / _508, (_420 + Fwd_TiledLightsShadeInfo._m0[_394].shadowMatrix[1u].xyz) / _508, _508 > float3(0.0));
                float4 _527 = float4((-_420) + (_508 * precise::min(precise::min(_514.x, _514.y), _514.z)), _483);
                _544 = _354 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _527.xyz, uint(rint(_527.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_394].resIndex >> 24u) & 255u), _324))).xyz) * _333).xyz * _497) * _350) * Fwd_TiledLightsShadeInfo._m0[_394].color.w);
                _545 = _357 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _487.xyz, uint(rint(_487.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_394].resIndex >> 16u) & 255u))).xyz).xyz * _497) * _343);
                _546 = _359 + _481;
            }
            else
            {
                _544 = _354;
                _545 = _357;
                _546 = _359;
            }
            _355 = _544;
            _358 = _545;
            _360 = _546;
        }
        else
        {
            _355 = _354;
            _358 = _357;
            _360 = _359;
        }
        _354 = _355;
        _357 = _358;
        _359 = _360;
        _361 = _362;
        _363 = _364;
        _365 = _366;
        continue;
    }
    float3 _550;
    float3 _552;
    _550 = _354;
    _552 = _357;
    uint _548;
    float3 _551;
    float3 _553;
    uint _555;
    int _557;
    uint _547 = _364;
    uint _554 = _366;
    int _556 = _362;
    for (;;)
    {
        if (_556 < 0)
        {
            break;
        }
        uint _572 = uint(_556) + (_554 * 32u);
        int _575 = int(Fwd_TiledLightsShadeInfo._m0[_572].lightType);
        float3 _586 = in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _587 = Fwd_TiledLightsShadeInfo._m0[_572].posRad.xyz - _586;
        float _590 = length(_587);
        if ((true && (_575 > 4)) && (_590 < Fwd_TiledLightsShadeInfo._m0[_572].posRad.w))
        {
            float3 _596 = fast::normalize(_587);
            float _605 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_572].posRad.w - _590) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_572].posRad.w), 0.0, 1.0);
            float _609 = 1.0 + (precise::max(_590 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_572].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_572].attenuationParams)[0]);
            float _612 = (_605 * _605) / (_609 * _609);
            float3 _613 = Fwd_TiledLightsShadeInfo._m0[_572].color.xyz * _612;
            float3 _710;
            bool _711;
            bool _712;
            if (_575 == 6)
            {
                float3 _707;
                bool _708;
                bool _709;
                if (_612 > 0.0)
                {
                    float4 _671 = float4(_586, 1.0) * Fwd_TiledLightsShadeInfo._m0[_572].projectorMatrix;
                    float _672 = _671.w;
                    float2 _675 = _671.xy / float2(_672);
                    float _677 = _675.x;
                    float _678 = _675.y;
                    bool _684 = ((_672 < 0.0) || (precise::min(_677, _678) < 0.0)) || (precise::max(_677, _678) > 1.0);
                    float3 _701;
                    if (_684)
                    {
                        _701 = _613;
                    }
                    else
                    {
                        float3 _695 = float3(_677, _678, float(Fwd_TiledLightsShadeInfo._m0[_572].resIndex & 65535u));
                        _701 = _613 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _695.xy, uint(rint(_695.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_572].resIndex >> 16u) & 255u))).xxx;
                    }
                    _707 = _701;
                    _708 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_572].shadowParams)[0] > 0.0) ? true : false;
                    _709 = _684 ? true : false;
                }
                else
                {
                    _707 = _613;
                    _708 = false;
                    _709 = false;
                }
                _710 = _707;
                _711 = _708;
                _712 = _709;
            }
            else
            {
                bool _618 = _575 == 7;
                bool _660;
                if (_618)
                {
                    float3 _621 = abs(_587);
                    float _622 = _621.x;
                    float _623 = _621.y;
                    float _625 = _621.z;
                    _660 = Fwd_TiledLightsShadeInfo._m0[_572].resIndex != uint((((int(_622 > _623) * int(_622 > _625)) * int(_587.x == _622)) + ((int(_622 <= _623) * int(_623 > _625)) * (2 + int(_587.y == _623)))) + ((int(_622 <= _625) * int(_623 <= _625)) * (4 + int(_587.z == _625))));
                }
                else
                {
                    _660 = false;
                }
                _710 = _613;
                _711 = _618 ? true : false;
                _712 = _660;
            }
            float3 _785;
            float3 _786;
            if (!_712)
            {
                float _727;
                if (_711)
                {
                    uint3 _722 = uint3(int3(_202, _203, int(Fwd_TiledLightsShadeInfo._m0[_572].shadowMaskIndex)));
                    _727 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_722.xy), uint(_722.z), 0u)).x;
                }
                else
                {
                    _727 = 1.0;
                }
                float3 _728 = _710 * _727;
                float _730 = fast::clamp(dot(_189, _596), 0.0, 1.0);
                float3 _732 = fast::normalize(_218 + _596);
                float _734 = fast::clamp(dot(_189, _732), 0.0, 1.0);
                float _738 = (((_734 * _224) - _734) * _734) + 1.0;
                float3 _762 = float3(_730);
                float3 _763 = float3(fast::clamp(dot(_218, _732), 0.0, 1.0));
                float3 _767 = _278 + (((_763 * 2.0) * _763) * _269);
                float _768 = _767.x;
                float3 _769 = float3(1.0) - _762;
                float _770 = _769.x;
                _785 = _550 + (((mix(PER_MATERIAL.MatSpecColor.xyz, _258, float3(powr(1.0 - fast::clamp(dot(_596, _732), 0.0, 1.0), 5.0))) * ((_224 / (_738 * _738)) * (0.5 / ((_730 * _243) + (_237 * sqrt(((((-_730) * _224) + _730) * _730) + _224)))))) * _730) * _728);
                _786 = _552 + (_728 * (_762 * ((mix(1.0, _768, (((_770 * _770) * _770) * _770) * _770) * mix(1.0, _768, _296)) * _277)).x);
            }
            else
            {
                _785 = _550;
                _786 = _552;
            }
            _551 = _785;
            _553 = _786;
        }
        else
        {
            _551 = _550;
            _553 = _552;
        }
        _548 = _547;
        _555 = _554;
        int _789;
        uint _791;
        uint _792;
        int _788 = _556;
        for (;;)
        {
            if (_555 < 8u)
            {
                _789 = int(spvFindLSB(_548 & uint((_788 < 31) ? (~((1 << ((_788 + 1) & 31)) - 1)) : 0)));
                if (_789 >= 0)
                {
                    _557 = _789;
                    break;
                }
                _792 = _555 + 1u;
                _791 = Fwd_TileLightMask._m0[_792 + _320];
                _788 = _789;
                _548 = _791;
                _555 = _792;
                continue;
            }
            else
            {
                _557 = _788;
                break;
            }
        }
        _547 = _548;
        _550 = _551;
        _552 = _553;
        _554 = _555;
        _556 = _557;
        continue;
    }
    float3 _567 = (_552 * ((PER_MATERIAL.MatDifColor.xyz * _182.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _550;
    float4 _568 = float4(_567.x, _567.y, _567.z, float4(0.0).w);
    _568.w = 1.0;
    out.out_var_SV_Target0 = _568;
    return out;
}

