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
    char _m4_pad[48];
    float _0CapOpacityFalloff_1_2_3;
    float4 TransmittanceColor;
    float2 _0NormalViewDependency_1BackDiffuseMultiplier_2_3;
    char _m7_pad[40];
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

constant float3 _131 = {};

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

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> opacityTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(5)]], texture2d_array<float> Fwd_SpotTexArray [[texture(6)]], texture2d<float> Fwd_RandomRotations [[texture(7)]], texture2d<float> diffuseTex [[texture(8)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(9)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float3 _158 = fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _161 = fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07));
    float4 _168 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _169 = float3(_168.y, _168.x, _131.z);
    float2 _170 = _168.yx;
    _169.z = sqrt(fast::clamp(1.0 + dot(_170, -_170), 0.0, 1.0));
    float4 _183 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _185 = PER_MATERIAL.MatSpecColor.w * _183.x;
    float4 _192 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _200 = fast::normalize(in.in_var_TEXCOORD1.xyz);
    float3 _205 = fast::normalize(fast::normalize(float3x3(_158, _161, cross(_158, _161) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) * _169) - (_200 * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x));
    float4 _211 = opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _218 = PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * _211.x, 0.0, 1.0);
    float2 _223 = in.in_var_TEXCOORD2.xy / float2(in.in_var_TEXCOORD2.w);
    float2 _227 = _223 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _230 = int(_227.x);
    int _231 = int(_227.y);
    int3 _233 = int4(_230, _231, 0, 0).xyz;
    float3 _244 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_233.xy), uint(_233.z), 0).x);
    float3 _246 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _247 = dot(_205, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _248 = fast::clamp(_247, 0.0, 1.0);
    float _249 = 1.0 - _185;
    float _251 = precise::max(_249 * _249, 0.001000000047497451305389404296875);
    float _252 = _251 * _251;
    float3 _254 = fast::normalize(_246 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _256 = fast::clamp(dot(_205, _254), 0.0, 1.0);
    float _260 = (((_256 * _252) - _256) * _256) + 1.0;
    float _264 = abs(dot(_205, _246));
    float _265 = _264 + 9.9999997473787516355514526367188e-06;
    float _271 = sqrt((((((-9.9999997473787516355514526367188e-06) - _264) * _252) + _265) * _265) + _252);
    float3 _286 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    float _296 = mix(0.0, 0.5, dot(_218, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float _297 = 1.0 + _296;
    float _299 = 1.0 / (_297 * _297);
    uint2 _316 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _318 = _316.x;
    uint _329 = ((uint(_223.y * float(_316.y)) * _318) + uint(_223.x * float(_318))) * 8u;
    float _332 = 6.0 - (_185 * 6.0);
    float _334 = fast::clamp(dot(-_200, _205), 0.0, 1.0);
    float4 _338 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_334, _185), level(0.0));
    float3 _341 = mix(_338.xxx, _338.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _344 = Fwd_RandomRotations.read(uint2(uint2(_227)), 0u);
    float _345 = _344.w;
    float _347 = fast::clamp(1.0 - _345, 0.0, 1.0);
    float _350 = fast::clamp(1.0 - (_345 * 1.5), 0.0, 1.0);
    float _351 = _347 * _347;
    float _353 = precise::max(_350 * _350, 0.300000011920928955078125);
    float _358 = fast::clamp((powr(_334 + _353, _185) - 1.0) + _353, 0.0, 1.0);
    float3 _362;
    float3 _365;
    _362 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _286, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _254), 0.0, 1.0), 5.0))) * ((_252 / (_260 * _260)) * (0.5 / ((_248 * _271) + (_265 * sqrt(((((-_248) * _252) + _248) * _248) + _252)))))) * _248) * _244;
    _365 = _244 * ((_218 * fast::clamp(((-_247) + _296) * _299, 0.0, 1.0)) + float3(fast::clamp((_247 + _296) * _299, 0.0, 1.0))).x;
    float3 _363;
    float3 _366;
    float _368;
    int _370;
    uint _372;
    uint _374;
    int _377;
    float _367 = 0.0;
    int _369 = -1;
    uint _371 = Fwd_TileLightMask._m0[_329];
    uint _373 = 0u;
    for (;;)
    {
        _377 = _369;
        _372 = _371;
        _374 = _373;
        int _378;
        uint _380;
        uint _381;
        for (;;)
        {
            if (_374 < 8u)
            {
                _378 = int(spvFindLSB(_372 & uint((_377 < 31) ? (~((1 << ((_377 + 1) & 31)) - 1)) : 0)));
                if (_378 >= 0)
                {
                    _370 = _378;
                    break;
                }
                _381 = _374 + 1u;
                _380 = Fwd_TileLightMask._m0[_381 + _329];
                _377 = _378;
                _372 = _380;
                _374 = _381;
                continue;
            }
            else
            {
                _370 = _377;
                break;
            }
        }
        uint _402 = uint(_370) + (_374 * 32u);
        int _405 = int(Fwd_TiledLightsShadeInfo._m0[_402].lightType);
        if ((_370 < 0) || (_405 > 4))
        {
            break;
        }
        if (((_405 == 1) && (_367 < 1.0)) && true)
        {
            float3 _428 = Fwd_TiledLightsShadeInfo._m0[_402].posRad.xyz - (in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _432 = dot(Fwd_TiledLightsShadeInfo._m0[_402].projectorMatrix[0u].xyz, _428);
            float _436 = dot(Fwd_TiledLightsShadeInfo._m0[_402].projectorMatrix[1u].xyz, _428);
            float _440 = dot(Fwd_TiledLightsShadeInfo._m0[_402].projectorMatrix[2u].xyz, _428);
            float3 _441 = float3(_432, _436, _440);
            float3 _552;
            float3 _553;
            float _554;
            if (((abs(_432) < 1.0) && (abs(_436) < 1.0)) && (abs(_440) < 1.0))
            {
                float3 _452 = _441 * _441;
                float3 _453 = _452.yzx;
                float3 _454 = _452.zxy;
                float3 _467 = (_441 * sqrt((float3(1.0) - ((_453 + _454) * 0.5)) + ((_453 * _454) * 0.3333333432674407958984375))) * 1.0;
                float _473 = fast::clamp(fast::clamp(1.0 + dot(_467, -_467), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_402].attenuationParams)[1], 0.0, 1.0);
                float _489 = (1.0 - _367) * (((_473 * _473) * (3.0 - (2.0 * _473))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_402].attenuationParams)[0]);
                float _491 = float(Fwd_TiledLightsShadeInfo._m0[_402].resIndex & 65535u);
                float4 _495 = float4(_205, _491);
                float3 _505 = Fwd_TiledLightsShadeInfo._m0[_402].color.xyz * _489;
                float3 _516 = fast::normalize(reflect(_200, _205));
                float3 _522 = select((_428 + Fwd_TiledLightsShadeInfo._m0[_402].shadowMatrix[0u].xyz) / _516, (_428 + Fwd_TiledLightsShadeInfo._m0[_402].shadowMatrix[1u].xyz) / _516, _516 > float3(0.0));
                float3 _530 = (-_428) + (_516 * precise::min(precise::min(_522.x, _522.y), _522.z));
                float4 _535 = float4(_530, _491);
                _552 = _362 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _535.xyz, uint(rint(_535.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_402].resIndex >> 24u) & 255u), _332))).xyz) * _341).xyz * _505) * _358) * Fwd_TiledLightsShadeInfo._m0[_402].color.w);
                _553 = _365 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _495.xyz, uint(rint(_495.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_402].resIndex >> 16u) & 255u))).xyz).xyz * _505) * _351);
                _554 = _367 + _489;
            }
            else
            {
                _552 = _362;
                _553 = _365;
                _554 = _367;
            }
            _363 = _552;
            _366 = _553;
            _368 = _554;
        }
        else
        {
            _363 = _362;
            _366 = _365;
            _368 = _367;
        }
        _362 = _363;
        _365 = _366;
        _367 = _368;
        _369 = _370;
        _371 = _372;
        _373 = _374;
        continue;
    }
    float3 _558;
    float3 _560;
    _558 = _362;
    _560 = _365;
    uint _556;
    float3 _559;
    float3 _561;
    uint _563;
    int _565;
    uint _555 = _372;
    uint _562 = _374;
    int _564 = _370;
    for (;;)
    {
        if (_564 < 0)
        {
            break;
        }
        uint _580 = uint(_564) + (_562 * 32u);
        int _583 = int(Fwd_TiledLightsShadeInfo._m0[_580].lightType);
        float3 _594 = in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _595 = Fwd_TiledLightsShadeInfo._m0[_580].posRad.xyz - _594;
        float _598 = length(_595);
        if ((true && (_583 > 4)) && (_598 < Fwd_TiledLightsShadeInfo._m0[_580].posRad.w))
        {
            float3 _604 = fast::normalize(_595);
            float _613 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_580].posRad.w - _598) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_580].posRad.w), 0.0, 1.0);
            float _617 = 1.0 + (precise::max(_598 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_580].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_580].attenuationParams)[0]);
            float _620 = (_613 * _613) / (_617 * _617);
            float3 _621 = Fwd_TiledLightsShadeInfo._m0[_580].color.xyz * _620;
            float3 _718;
            bool _719;
            bool _720;
            if (_583 == 6)
            {
                float3 _715;
                bool _716;
                bool _717;
                if (_620 > 0.0)
                {
                    float4 _679 = float4(_594, 1.0) * Fwd_TiledLightsShadeInfo._m0[_580].projectorMatrix;
                    float _680 = _679.w;
                    float2 _683 = _679.xy / float2(_680);
                    float _685 = _683.x;
                    float _686 = _683.y;
                    bool _692 = ((_680 < 0.0) || (precise::min(_685, _686) < 0.0)) || (precise::max(_685, _686) > 1.0);
                    float3 _709;
                    if (_692)
                    {
                        _709 = _621;
                    }
                    else
                    {
                        float3 _703 = float3(_685, _686, float(Fwd_TiledLightsShadeInfo._m0[_580].resIndex & 65535u));
                        _709 = _621 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _703.xy, uint(rint(_703.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_580].resIndex >> 16u) & 255u))).xxx;
                    }
                    _715 = _709;
                    _716 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_580].shadowParams)[0] > 0.0) ? true : false;
                    _717 = _692 ? true : false;
                }
                else
                {
                    _715 = _621;
                    _716 = false;
                    _717 = false;
                }
                _718 = _715;
                _719 = _716;
                _720 = _717;
            }
            else
            {
                bool _626 = _583 == 7;
                bool _668;
                if (_626)
                {
                    float3 _629 = abs(_595);
                    float _630 = _629.x;
                    float _631 = _629.y;
                    float _633 = _629.z;
                    _668 = Fwd_TiledLightsShadeInfo._m0[_580].resIndex != uint((((int(_630 > _631) * int(_630 > _633)) * int(_595.x == _630)) + ((int(_630 <= _631) * int(_631 > _633)) * (2 + int(_595.y == _631)))) + ((int(_630 <= _633) * int(_631 <= _633)) * (4 + int(_595.z == _633))));
                }
                else
                {
                    _668 = false;
                }
                _718 = _621;
                _719 = _626 ? true : false;
                _720 = _668;
            }
            float3 _783;
            float3 _784;
            if (!_720)
            {
                float _735;
                if (_719)
                {
                    uint3 _730 = uint3(int3(_230, _231, int(Fwd_TiledLightsShadeInfo._m0[_580].shadowMaskIndex)));
                    _735 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_730.xy), uint(_730.z), 0u)).x;
                }
                else
                {
                    _735 = 1.0;
                }
                float3 _736 = _718 * _735;
                float _737 = dot(_205, _604);
                float _738 = fast::clamp(_737, 0.0, 1.0);
                float3 _740 = fast::normalize(_246 + _604);
                float _742 = fast::clamp(dot(_205, _740), 0.0, 1.0);
                float _746 = (((_742 * _252) - _742) * _742) + 1.0;
                _783 = _558 + (((mix(PER_MATERIAL.MatSpecColor.xyz, _286, float3(powr(1.0 - fast::clamp(dot(_604, _740), 0.0, 1.0), 5.0))) * ((_252 / (_746 * _746)) * (0.5 / ((_738 * _271) + (_265 * sqrt(((((-_738) * _252) + _738) * _738) + _252)))))) * _738) * _736);
                _784 = _560 + (_736 * ((_218 * fast::clamp(((-_737) + _296) * _299, 0.0, 1.0)) + float3(fast::clamp((_737 + _296) * _299, 0.0, 1.0))).x);
            }
            else
            {
                _783 = _558;
                _784 = _560;
            }
            _559 = _783;
            _561 = _784;
        }
        else
        {
            _559 = _558;
            _561 = _560;
        }
        _556 = _555;
        _563 = _562;
        int _787;
        uint _789;
        uint _790;
        int _786 = _564;
        for (;;)
        {
            if (_563 < 8u)
            {
                _787 = int(spvFindLSB(_556 & uint((_786 < 31) ? (~((1 << ((_786 + 1) & 31)) - 1)) : 0)));
                if (_787 >= 0)
                {
                    _565 = _787;
                    break;
                }
                _790 = _563 + 1u;
                _789 = Fwd_TileLightMask._m0[_790 + _329];
                _786 = _787;
                _556 = _789;
                _563 = _790;
                continue;
            }
            else
            {
                _565 = _786;
                break;
            }
        }
        _555 = _556;
        _558 = _559;
        _560 = _561;
        _562 = _563;
        _564 = _565;
        continue;
    }
    float3 _575 = (_560 * ((PER_MATERIAL.MatDifColor.xyz * _192.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _558;
    float4 _576 = float4(_575.x, _575.y, _575.z, float4(0.0).w);
    _576.w = 1.0;
    out.out_var_SV_Target0 = _576;
    return out;
}

