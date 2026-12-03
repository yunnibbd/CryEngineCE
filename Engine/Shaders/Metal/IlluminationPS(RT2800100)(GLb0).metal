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
    float4 _1875;
    do
    {
        float3 _179 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _181 = dot(_179, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _205;
        if (_181)
        {
            float4 _190 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _191 = _190.xyz;
            _205 = _179 * precise::max((_191 * powr(precise::max(dot(_191, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _190.w, float3(0.0)).xyz;
        }
        else
        {
            _205 = _179;
        }
        if (_181 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1875 = float4(_205.x, _205.y, _205.z, float4(0.0).w);
            break;
        }
        if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
        {
            discard_fragment();
        }
        float4 _236 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _237 = float3(_236.y, _236.x, _163.z);
        float2 _238 = _236.yx;
        _237.z = sqrt(fast::clamp(1.0 + dot(_238, -_238), 0.0, 1.0));
        float4 _251 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float4 _259 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _276 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
        float _282 = fast::clamp(powr((in.in_var_COLOR0.w * _276.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
        float2 _286 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float4 _289 = Diffuse2Tex.sample(ssMaterialAnisoHigh, _286);
        float3 _294 = float3(_282);
        float3 _295 = mix(PER_MATERIAL.MatDifColor.xyz * _259.xyz, float3(_289.xyz), _294);
        float4 _299 = smoothness2Tex.sample(ssMaterialTrilinear, _286);
        float _301 = mix(PER_MATERIAL.MatSpecColor.w * _251.x, _299.x, _282);
        float3 _305 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _294);
        float4 _309 = Bump2Tex.sample(ssMaterialAnisoHigh, _286);
        float3 _310 = float3(_309.y, _309.x, _163.z);
        float2 _311 = _309.yx;
        _310.z = sqrt(fast::clamp(1.0 + dot(_311, -_311), 0.0, 1.0));
        float3 _318 = mix(_237, _310, _294);
        float4 _332 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _337 = ((_332.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _340 = _318.xy + _337.xy;
        float _344 = _301 + (_301 * _337.w);
        float3 _350 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_340.x, _340.y, _318.z));
        float2 _355 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _360 = _355 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _363 = int(_360.x);
        int _364 = int(_360.y);
        int3 _366 = int4(_363, _364, 0, 0).xyz;
        float3 _377 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_366.xy), uint(_366.z), 0).x);
        float3 _379 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _381 = fast::clamp(dot(_350, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _383 = 1.0 - precise::min(_344, 1.0);
        float _384 = _383 * _383;
        float3 _386 = fast::normalize(_379 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _390 = abs(dot(_350, _379));
        float _391 = _390 + 9.9999997473787516355514526367188e-06;
        float3 _392 = float3(_381);
        float3 _394 = float3(fast::clamp(dot(_379, _386), 0.0, 1.0));
        float _397 = mix(1.0, 0.662251651287078857421875, _384);
        float3 _398 = float3(0.5 * _384);
        float3 _402 = _398 + (((_394 * 2.0) * _394) * _384);
        float _403 = _402.x;
        float3 _404 = float3(1.0) - _392;
        float _405 = _404.x;
        float3 _411 = float3(1.0) - precise::max(float3(_391), float3(0.100000001490116119384765625));
        float _412 = _411.x;
        float _416 = (((_412 * _412) * _412) * _412) * _412;
        float _422 = 1.0 - _344;
        float _423 = _422 * _422;
        float _424 = precise::max(_423, 0.001000000047497451305389404296875);
        float _425 = _424 * _424;
        float _427 = fast::clamp(dot(_350, _386), 0.0, 1.0);
        float _431 = (((_427 * _425) - _427) * _427) + 1.0;
        float _439 = sqrt((((((-9.9999997473787516355514526367188e-06) - _390) * _425) + _391) * _391) + _425);
        float3 _454 = float3(fast::clamp(dot(_305, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _468 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _470 = _468.x;
        uint _481 = ((uint(_355.y * float(_468.y)) * _470) + uint(_355.x * float(_470))) * 8u;
        float3 _482 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _483 = -_482;
        float _485 = 6.0 - (_344 * 6.0);
        float _487 = fast::clamp(dot(_483, _350), 0.0, 1.0);
        float4 _491 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_487, _344), level(0.0));
        float3 _494 = mix(_491.xxx, _491.yyy, _305);
        float4 _497 = Fwd_RandomRotations.read(uint2(uint2(_360)), 0u);
        float _498 = _497.w;
        float _500 = fast::clamp(1.0 - _498, 0.0, 1.0);
        float _503 = fast::clamp(1.0 - (_498 * 1.5), 0.0, 1.0);
        float _504 = _500 * _500;
        float _506 = precise::max(_503 * _503, 0.300000011920928955078125);
        float _511 = fast::clamp((powr(_487 + _506, _344) - 1.0) + _506, 0.0, 1.0);
        float3 _515;
        float3 _518;
        _515 = ((mix(_305, _454, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _386), 0.0, 1.0), 5.0))) * ((_425 / (_431 * _431)) * (0.5 / ((_381 * _439) + (_391 * sqrt(((((-_381) * _425) + _381) * _381) + _425)))))) * _381) * _377;
        _518 = _377 * (_392 * ((mix(1.0, _403, (((_405 * _405) * _405) * _405) * _405) * mix(1.0, _403, _416)) * _397)).x;
        float3 _516;
        float3 _519;
        float _521;
        int _523;
        uint _525;
        uint _527;
        int _530;
        float _520 = 0.0;
        int _522 = -1;
        uint _524 = Fwd_TileLightMask._m0[_481];
        uint _526 = 0u;
        for (;;)
        {
            _530 = _522;
            _525 = _524;
            _527 = _526;
            int _531;
            uint _533;
            uint _534;
            for (;;)
            {
                if (_527 < 8u)
                {
                    _531 = int(spvFindLSB(_525 & uint((_530 < 31) ? (~((1 << ((_530 + 1) & 31)) - 1)) : 0)));
                    if (_531 >= 0)
                    {
                        _523 = _531;
                        break;
                    }
                    _534 = _527 + 1u;
                    _533 = Fwd_TileLightMask._m0[_534 + _481];
                    _530 = _531;
                    _525 = _533;
                    _527 = _534;
                    continue;
                }
                else
                {
                    _523 = _530;
                    break;
                }
            }
            uint _555 = uint(_523) + (_527 * 32u);
            int _558 = int(Fwd_TiledLightsShadeInfo._m0[_555].lightType);
            if ((_523 < 0) || (_558 > 4))
            {
                break;
            }
            if (((_558 == 1) && (_520 < 1.0)) && true)
            {
                float3 _581 = Fwd_TiledLightsShadeInfo._m0[_555].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _585 = dot(Fwd_TiledLightsShadeInfo._m0[_555].projectorMatrix[0u].xyz, _581);
                float _589 = dot(Fwd_TiledLightsShadeInfo._m0[_555].projectorMatrix[1u].xyz, _581);
                float _593 = dot(Fwd_TiledLightsShadeInfo._m0[_555].projectorMatrix[2u].xyz, _581);
                float3 _594 = float3(_585, _589, _593);
                float3 _705;
                float3 _706;
                float _707;
                if (((abs(_585) < 1.0) && (abs(_589) < 1.0)) && (abs(_593) < 1.0))
                {
                    float3 _605 = _594 * _594;
                    float3 _606 = _605.yzx;
                    float3 _607 = _605.zxy;
                    float3 _620 = (_594 * sqrt((float3(1.0) - ((_606 + _607) * 0.5)) + ((_606 * _607) * 0.3333333432674407958984375))) * 1.0;
                    float _626 = fast::clamp(fast::clamp(1.0 + dot(_620, -_620), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_555].attenuationParams)[1], 0.0, 1.0);
                    float _642 = (1.0 - _520) * (((_626 * _626) * (3.0 - (2.0 * _626))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_555].attenuationParams)[0]);
                    float _644 = float(Fwd_TiledLightsShadeInfo._m0[_555].resIndex & 65535u);
                    float4 _648 = float4(_350, _644);
                    float3 _658 = Fwd_TiledLightsShadeInfo._m0[_555].color.xyz * _642;
                    float3 _669 = fast::normalize(reflect(_482, _350));
                    float3 _675 = select((_581 + Fwd_TiledLightsShadeInfo._m0[_555].shadowMatrix[0u].xyz) / _669, (_581 + Fwd_TiledLightsShadeInfo._m0[_555].shadowMatrix[1u].xyz) / _669, _669 > float3(0.0));
                    float4 _688 = float4((-_581) + (_669 * precise::min(precise::min(_675.x, _675.y), _675.z)), _644);
                    float4 _692 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _688.xyz, uint(rint(_688.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_555].resIndex >> 24u) & 255u), _485)));
                    _705 = _515 + ((((float3(_692.xyz) * _494).xyz * _658) * _511) * Fwd_TiledLightsShadeInfo._m0[_555].color.w);
                    _706 = _518 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _648.xyz, uint(rint(_648.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_555].resIndex >> 16u) & 255u))).xyz).xyz * _658) * _504);
                    _707 = _520 + _642;
                }
                else
                {
                    _705 = _515;
                    _706 = _518;
                    _707 = _520;
                }
                _516 = _705;
                _519 = _706;
                _521 = _707;
            }
            else
            {
                _516 = _515;
                _519 = _518;
                _521 = _520;
            }
            _515 = _516;
            _518 = _519;
            _520 = _521;
            _522 = _523;
            _524 = _525;
            _526 = _527;
            continue;
        }
        float3 _711;
        float3 _713;
        _711 = _515;
        _713 = _518;
        uint _709;
        float3 _712;
        float3 _714;
        uint _716;
        int _718;
        uint _708 = _525;
        uint _715 = _527;
        int _717 = _523;
        for (;;)
        {
            if (_717 < 0)
            {
                break;
            }
            uint _735 = uint(_717) + (_715 * 32u);
            int _738 = int(Fwd_TiledLightsShadeInfo._m0[_735].lightType);
            float3 _749 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _750 = Fwd_TiledLightsShadeInfo._m0[_735].posRad.xyz - _749;
            float _753 = length(_750);
            if ((true && (_738 > 4)) && (_753 < Fwd_TiledLightsShadeInfo._m0[_735].posRad.w))
            {
                float3 _759 = fast::normalize(_750);
                float _768 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_735].posRad.w - _753) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_735].posRad.w), 0.0, 1.0);
                float _772 = 1.0 + (precise::max(_753 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_735].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_735].attenuationParams)[0]);
                float _775 = (_768 * _768) / (_772 * _772);
                float3 _776 = Fwd_TiledLightsShadeInfo._m0[_735].color.xyz * _775;
                float3 _873;
                bool _874;
                bool _875;
                if (_738 == 6)
                {
                    float3 _870;
                    bool _871;
                    bool _872;
                    if (_775 > 0.0)
                    {
                        float4 _834 = float4(_749, 1.0) * Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix;
                        float _835 = _834.w;
                        float2 _838 = _834.xy / float2(_835);
                        float _840 = _838.x;
                        float _841 = _838.y;
                        bool _847 = ((_835 < 0.0) || (precise::min(_840, _841) < 0.0)) || (precise::max(_840, _841) > 1.0);
                        float3 _864;
                        if (_847)
                        {
                            _864 = _776;
                        }
                        else
                        {
                            float3 _858 = float3(_840, _841, float(Fwd_TiledLightsShadeInfo._m0[_735].resIndex & 65535u));
                            _864 = _776 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _858.xy, uint(rint(_858.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_735].resIndex >> 16u) & 255u))).xxx;
                        }
                        _870 = _864;
                        _871 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_735].shadowParams)[0] > 0.0) ? true : false;
                        _872 = _847 ? true : false;
                    }
                    else
                    {
                        _870 = _776;
                        _871 = false;
                        _872 = false;
                    }
                    _873 = _870;
                    _874 = _871;
                    _875 = _872;
                }
                else
                {
                    bool _781 = _738 == 7;
                    bool _823;
                    if (_781)
                    {
                        float3 _784 = abs(_750);
                        float _785 = _784.x;
                        float _786 = _784.y;
                        float _788 = _784.z;
                        _823 = Fwd_TiledLightsShadeInfo._m0[_735].resIndex != uint((((int(_785 > _786) * int(_785 > _788)) * int(_750.x == _785)) + ((int(_785 <= _786) * int(_786 > _788)) * (2 + int(_750.y == _786)))) + ((int(_785 <= _788) * int(_786 <= _788)) * (4 + int(_750.z == _788))));
                    }
                    else
                    {
                        _823 = false;
                    }
                    _873 = _776;
                    _874 = _781 ? true : false;
                    _875 = _823;
                }
                float3 _1849;
                float3 _1850;
                if (!_875)
                {
                    float _890;
                    if (_874)
                    {
                        uint3 _885 = uint3(int3(_363, _364, int(Fwd_TiledLightsShadeInfo._m0[_735].shadowMaskIndex)));
                        _890 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_885.xy), uint(_885.z), 0u)).x;
                    }
                    else
                    {
                        _890 = 1.0;
                    }
                    float3 _891 = _873 * _890;
                    float _898 = fast::clamp(dot(_350, _759), 0.0, 1.0);
                    float3 _1842;
                    float3 _1843;
                    if (_738 == 8)
                    {
                        float _954 = float(Fwd_TiledLightsShadeInfo._m0[_735].resIndex & 65535u);
                        float3 _1840;
                        float3 _1841;
                        do
                        {
                            float3 _961 = float3(Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[0].z);
                            float3 _965 = float3(Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[1].z);
                            float3 _969 = float3(Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[2].z);
                            float3 _973 = float3(Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[3].z);
                            uint _975 = uint(Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[0].w);
                            bool _977 = Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[1].w != 0.0;
                            bool _979 = Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[2].w != 0.0;
                            float3 _989 = _961 - in.in_var_TEXCOORD3.xyz;
                            bool _991 = dot(_989, cross(_965 - _961, _973 - _961)) < 0.0;
                            bool _992 = !_977;
                            if (_991 && _992)
                            {
                                _1840 = float3(0.0);
                                _1841 = float3(0.0);
                                break;
                            }
                            float _998 = fast::clamp(dot(_350, _483), 0.0, 1.0);
                            float2 _1003 = (float2(precise::max(_423, 0.0199999995529651641845703125), sqrt(1.0 - _998)) * 0.984375) + float2(0.0078125);
                            float4 _1007 = LTCTex_1.sample(SampStateTrilinearClamp, _1003, level(0.0));
                            float4 _1011 = LTCTex_2.sample(SampStateTrilinearClamp, _1003, level(0.0));
                            float3x3 _1018 = float3x3(float3(_1007.x, 0.0, _1007.z), float3(0.0, 1.0, 0.0), float3(_1007.y, 0.0, _1007.w));
                            float3 _1021 = fast::normalize(_483 - (_350 * _998));
                            float3 _1022 = cross(_350, _1021);
                            float3 _1830;
                            float3 _1831;
                            if (_975 == 1u)
                            {
                                float3x3 _1520 = float3x3(_1021, _1022, _350);
                                float3x3 _1521 = _1520 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1522 = _989 * _1521;
                                float3 _1523 = _965 - in.in_var_TEXCOORD3.xyz;
                                float3 _1524 = _1523 * _1521;
                                float3 _1525 = _969 - in.in_var_TEXCOORD3.xyz;
                                float3 _1527 = _973 - in.in_var_TEXCOORD3.xyz;
                                float3 _1528 = _1527 * _1521;
                                float3 _1571;
                                if (_979)
                                {
                                    float3 _1531 = _1524 - _1522;
                                    float3 _1532 = _1528 - _1522;
                                    float3 _1533 = cross(_1531, _1532);
                                    float _1534 = dot(_1533, _1533);
                                    float _1535 = dot(_1533, _1522);
                                    float3 _1539 = ((_1533 * _1535) / float3(_1534)) - _1522;
                                    float _1540 = dot(_1531, _1532);
                                    float _1542 = 1.0 / dot(_1531, _1531);
                                    float3 _1545 = _1532 - ((_1531 * _1540) * _1542);
                                    float _1548 = dot(_1545, _1539) / dot(_1545, _1545);
                                    float3 _1563 = float3(float2(0.125) + (float2((dot(_1531, _1539) * _1542) - ((_1540 * _1542) * _1548), _1548) * 0.75), _954);
                                    _1571 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1563.xy, uint(rint(_1563.z)), level(log(2048.0 * (abs(_1535) / powr(_1534, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1571 = float3(1.0);
                                }
                                float3 _1572 = fast::normalize(_1522);
                                float3 _1573 = fast::normalize(_1524);
                                float3 _1574 = fast::normalize(_1525 * _1521);
                                float3 _1575 = fast::normalize(_1528);
                                float _1576 = dot(_1572, _1573);
                                float _1577 = abs(_1576);
                                float _1585 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1577)) * _1577)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1577) * _1577));
                                float _1596 = dot(_1573, _1574);
                                float _1597 = abs(_1596);
                                float _1605 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1597)) * _1597)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1597) * _1597));
                                float _1617 = dot(_1574, _1575);
                                float _1618 = abs(_1617);
                                float _1626 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1618)) * _1618)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1618) * _1618));
                                float _1638 = dot(_1575, _1572);
                                float _1639 = abs(_1638);
                                float _1647 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1639)) * _1639)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1639) * _1639));
                                float3 _1658 = (((cross(_1572, _1573) * ((_1576 > 0.0) ? _1585 : ((0.5 * rsqrt(precise::max(1.0 - (_1576 * _1576), 1.0000000116860974230803549289703e-07))) - _1585))) + (cross(_1573, _1574) * ((_1596 > 0.0) ? _1605 : ((0.5 * rsqrt(precise::max(1.0 - (_1596 * _1596), 1.0000000116860974230803549289703e-07))) - _1605)))) + (cross(_1574, _1575) * ((_1617 > 0.0) ? _1626 : ((0.5 * rsqrt(precise::max(1.0 - (_1617 * _1617), 1.0000000116860974230803549289703e-07))) - _1626)))) + (cross(_1575, _1572) * ((_1638 > 0.0) ? _1647 : ((0.5 * rsqrt(precise::max(1.0 - (_1638 * _1638), 1.0000000116860974230803549289703e-07))) - _1647)));
                                float _1659 = length(_1658);
                                float _1660 = _1658.z;
                                float3x3 _1677 = _1520 * _1018;
                                float3 _1678 = _989 * _1677;
                                float3 _1679 = _1523 * _1677;
                                float3 _1681 = _1527 * _1677;
                                float3 _1724;
                                if (_979)
                                {
                                    float3 _1684 = _1679 - _1678;
                                    float3 _1685 = _1681 - _1678;
                                    float3 _1686 = cross(_1684, _1685);
                                    float _1687 = dot(_1686, _1686);
                                    float _1688 = dot(_1686, _1678);
                                    float3 _1692 = ((_1686 * _1688) / float3(_1687)) - _1678;
                                    float _1693 = dot(_1684, _1685);
                                    float _1695 = 1.0 / dot(_1684, _1684);
                                    float3 _1698 = _1685 - ((_1684 * _1693) * _1695);
                                    float _1701 = dot(_1698, _1692) / dot(_1698, _1698);
                                    float3 _1716 = float3(float2(0.125) + (float2((dot(_1684, _1692) * _1695) - ((_1693 * _1695) * _1701), _1701) * 0.75), _954);
                                    _1724 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1716.xy, uint(rint(_1716.z)), level(log(2048.0 * (abs(_1688) / powr(_1687, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1724 = float3(1.0);
                                }
                                float3 _1725 = fast::normalize(_1678);
                                float3 _1726 = fast::normalize(_1679);
                                float3 _1727 = fast::normalize(_1525 * _1677);
                                float3 _1728 = fast::normalize(_1681);
                                float _1729 = dot(_1725, _1726);
                                float _1730 = abs(_1729);
                                float _1738 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1730)) * _1730)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1730) * _1730));
                                float _1749 = dot(_1726, _1727);
                                float _1750 = abs(_1749);
                                float _1758 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1750)) * _1750)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1750) * _1750));
                                float _1770 = dot(_1727, _1728);
                                float _1771 = abs(_1770);
                                float _1779 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1771)) * _1771)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1771) * _1771));
                                float _1791 = dot(_1728, _1725);
                                float _1792 = abs(_1791);
                                float _1800 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1792)) * _1792)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1792) * _1792));
                                float3 _1811 = (((cross(_1725, _1726) * ((_1729 > 0.0) ? _1738 : ((0.5 * rsqrt(precise::max(1.0 - (_1729 * _1729), 1.0000000116860974230803549289703e-07))) - _1738))) + (cross(_1726, _1727) * ((_1749 > 0.0) ? _1758 : ((0.5 * rsqrt(precise::max(1.0 - (_1749 * _1749), 1.0000000116860974230803549289703e-07))) - _1758)))) + (cross(_1727, _1728) * ((_1770 > 0.0) ? _1779 : ((0.5 * rsqrt(precise::max(1.0 - (_1770 * _1770), 1.0000000116860974230803549289703e-07))) - _1779)))) + (cross(_1728, _1725) * ((_1791 > 0.0) ? _1800 : ((0.5 * rsqrt(precise::max(1.0 - (_1791 * _1791), 1.0000000116860974230803549289703e-07))) - _1800)));
                                float _1812 = length(_1811);
                                float _1813 = _1811.z;
                                _1830 = float3(_1659 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_991 ? (-_1660) : _1660) / _1659) * 0.5) + 0.5, _1659) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1571;
                                _1831 = float3(_1812 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_991 ? (-_1813) : _1813) / _1812) * 0.5) + 0.5, _1812) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1724;
                            }
                            else
                            {
                                float3 _1518;
                                float3 _1519;
                                if (_975 == 2u)
                                {
                                    float3 _1041;
                                    float3 _1043;
                                    float3 _1045;
                                    float3 _1280;
                                    do
                                    {
                                        float3x3 _1034 = float3x3(_1021, _1022, _350);
                                        float3 _1035 = _989 * _1034;
                                        float3 _1037 = (_965 - in.in_var_TEXCOORD3.xyz) * _1034;
                                        float3 _1039 = (_969 - in.in_var_TEXCOORD3.xyz) * _1034;
                                        _1041 = (_1035 + _1039) * 0.5;
                                        _1043 = (_1037 - _1039) * 0.5;
                                        _1045 = (_1037 - _1035) * 0.5;
                                        float3 _1046 = _1041 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1047 = _1043 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1048 = _1045 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1050 = dot(cross(_1047, _1048), _1046);
                                        bool _1051 = _1050 < 9.9999999747524270787835121154785e-07;
                                        if (_992 && _1051)
                                        {
                                            _1280 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_977 && _1051) && (_1050 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1280 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1061 = dot(_1047, _1047);
                                        float _1062 = dot(_1048, _1048);
                                        float _1063 = dot(_1047, _1048);
                                        float _1065 = _1061 * _1062;
                                        float _1118;
                                        float _1119;
                                        float3 _1120;
                                        float3 _1121;
                                        if ((abs(_1063) / sqrt(_1065)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1078 = _1061 + _1062;
                                            float _1083 = 2.0 * sqrt(((-_1063) * _1063) + _1065);
                                            float _1086 = 0.5 * sqrt(_1078 - _1083);
                                            float _1089 = 0.5 * sqrt(_1078 + _1083);
                                            float _1090 = _1086 + _1089;
                                            float _1091 = _1086 - _1089;
                                            float _1092 = _1090 * _1090;
                                            float _1093 = _1091 * _1091;
                                            float3 _1112;
                                            float3 _1113;
                                            if (_1061 > _1062)
                                            {
                                                float3 _1105 = _1047 * _1063;
                                                _1112 = _1105 + (_1048 * (_1093 - _1061));
                                                _1113 = _1105 + (_1048 * (_1092 - _1061));
                                            }
                                            else
                                            {
                                                float3 _1098 = _1048 * _1063;
                                                _1112 = _1098 + (_1047 * (_1093 - _1062));
                                                _1113 = _1098 + (_1047 * (_1092 - _1062));
                                            }
                                            _1118 = 1.0 / _1093;
                                            _1119 = 1.0 / _1092;
                                            _1120 = fast::normalize(_1112);
                                            _1121 = fast::normalize(_1113);
                                        }
                                        else
                                        {
                                            float _1072 = 1.0 / _1061;
                                            float _1073 = 1.0 / _1062;
                                            _1118 = _1073;
                                            _1119 = _1072;
                                            _1120 = _1048 * sqrt(_1073);
                                            _1121 = _1047 * sqrt(_1072);
                                        }
                                        float3 _1122 = cross(_1121, _1120);
                                        float3 _1128;
                                        if (dot(_1046, _1122) < 0.0)
                                        {
                                            _1128 = _1122 * (-1.0);
                                        }
                                        else
                                        {
                                            _1128 = _1122;
                                        }
                                        float _1129 = dot(_1128, _1046);
                                        float _1131 = dot(_1121, _1046) / _1129;
                                        float _1133 = dot(_1120, _1046) / _1129;
                                        float _1134 = _1129 * _1129;
                                        float _1135 = _1119 * _1134;
                                        float _1136 = _1118 * _1134;
                                        float _1137 = _1135 * _1136;
                                        float _1139 = 1.0 + (_1131 * _1131);
                                        float _1140 = _1133 * _1133;
                                        float4 _1150 = float4(_1137, ((_1137 * (_1139 + _1140)) - _1135) - _1136, (1.0 - (_1135 * _1139)) - (_1136 * (1.0 + _1140)), 1.0);
                                        float2 _1152 = _1150.yz * float2(0.3333333432674407958984375);
                                        float _1154 = _1152.y;
                                        float _1155 = _1152.x;
                                        float _1156 = -_1154;
                                        float _1158 = (_1156 * _1154) + _1155;
                                        float _1159 = -_1155;
                                        float _1161 = (_1159 * _1154) + _1137;
                                        float _1164 = dot(float2(_1154, _1159), float4(_1150.x, _1152.x, _1152.y, _1150.w).xy);
                                        float _1174 = sqrt(dot(float2(4.0 * _1158, -_1161), float3(_1158, _1161, _1164).zy));
                                        float _1177 = precise::atan2(_1174, -((((-2.0) * _1154) * _1158) + _1161)) * 0.3333333432674407958984375;
                                        float _1180 = 2.0 * sqrt(-_1158);
                                        float _1182 = _1180 * cos(_1177);
                                        float _1185 = _1180 * cos(_1177 + 2.0943334102630615234375);
                                        float _1190 = (((_1182 + _1185) > (2.0 * _1154)) ? _1182 : _1185) - _1154;
                                        float _1191 = -_1137;
                                        float _1193 = 2.0 * _1155;
                                        float _1199 = precise::atan2(_1137 * _1174, -((_1191 * _1161) + (_1193 * _1164))) * 0.3333333432674407958984375;
                                        float _1202 = 2.0 * sqrt(-_1164);
                                        float _1204 = _1202 * cos(_1199);
                                        float _1207 = _1202 * cos(_1199 + 2.0943334102630615234375);
                                        float _1211 = (((_1204 + _1207) < _1193) ? _1204 : _1207) + _1155;
                                        float _1214 = ((-_1190) * _1211) - _1191;
                                        float _1222 = _1191 / _1211;
                                        float _1223 = ((_1155 * _1214) - (_1154 * (_1190 * _1191))) / ((_1156 * _1214) + (_1155 * _1211));
                                        float3 _1224 = float3(_1222, _1223, _1190);
                                        float3 _1239;
                                        if ((_1222 < _1223) && (_1222 < _1190))
                                        {
                                            _1239 = _1224.yxz;
                                        }
                                        else
                                        {
                                            float3 _1237;
                                            if ((_1190 < _1222) && (_1190 < _1223))
                                            {
                                                _1237 = _1224.xzy;
                                            }
                                            else
                                            {
                                                _1237 = _1224;
                                            }
                                            _1239 = _1237;
                                        }
                                        float _1254 = -_1239.y;
                                        float _1256 = sqrt(_1254 / _1239.z);
                                        float _1258 = sqrt(_1254 / _1239.x);
                                        float _1266 = (_1256 * _1258) * rsqrt((1.0 + (_1256 * _1256)) * (1.0 + (_1258 * _1258)));
                                        _1280 = float3(_1266 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1135 * _1131) / (_1135 - _1239.y), (_1136 * _1133) / (_1136 - _1239.y), 1.0) * transpose(float3x3(_1121, _1120, _1128))).z * 0.5) + 0.5, _1266) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1517;
                                    do
                                    {
                                        float3 _1283 = _1041 * _1018;
                                        float3 _1284 = _1043 * _1018;
                                        float3 _1285 = _1045 * _1018;
                                        float _1287 = dot(cross(_1284, _1285), _1283);
                                        bool _1288 = _1287 < 9.9999999747524270787835121154785e-07;
                                        if (_992 && _1288)
                                        {
                                            _1517 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_977 && _1288) && (_1287 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1517 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1298 = dot(_1284, _1284);
                                        float _1299 = dot(_1285, _1285);
                                        float _1300 = dot(_1284, _1285);
                                        float _1302 = _1298 * _1299;
                                        float _1355;
                                        float _1356;
                                        float3 _1357;
                                        float3 _1358;
                                        if ((abs(_1300) / sqrt(_1302)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1315 = _1298 + _1299;
                                            float _1320 = 2.0 * sqrt(((-_1300) * _1300) + _1302);
                                            float _1323 = 0.5 * sqrt(_1315 - _1320);
                                            float _1326 = 0.5 * sqrt(_1315 + _1320);
                                            float _1327 = _1323 + _1326;
                                            float _1328 = _1323 - _1326;
                                            float _1329 = _1327 * _1327;
                                            float _1330 = _1328 * _1328;
                                            float3 _1349;
                                            float3 _1350;
                                            if (_1298 > _1299)
                                            {
                                                float3 _1342 = _1284 * _1300;
                                                _1349 = _1342 + (_1285 * (_1330 - _1298));
                                                _1350 = _1342 + (_1285 * (_1329 - _1298));
                                            }
                                            else
                                            {
                                                float3 _1335 = _1285 * _1300;
                                                _1349 = _1335 + (_1284 * (_1330 - _1299));
                                                _1350 = _1335 + (_1284 * (_1329 - _1299));
                                            }
                                            _1355 = 1.0 / _1330;
                                            _1356 = 1.0 / _1329;
                                            _1357 = fast::normalize(_1349);
                                            _1358 = fast::normalize(_1350);
                                        }
                                        else
                                        {
                                            float _1309 = 1.0 / _1298;
                                            float _1310 = 1.0 / _1299;
                                            _1355 = _1310;
                                            _1356 = _1309;
                                            _1357 = _1285 * sqrt(_1310);
                                            _1358 = _1284 * sqrt(_1309);
                                        }
                                        float3 _1359 = cross(_1358, _1357);
                                        float3 _1365;
                                        if (dot(_1283, _1359) < 0.0)
                                        {
                                            _1365 = _1359 * (-1.0);
                                        }
                                        else
                                        {
                                            _1365 = _1359;
                                        }
                                        float _1366 = dot(_1365, _1283);
                                        float _1368 = dot(_1358, _1283) / _1366;
                                        float _1370 = dot(_1357, _1283) / _1366;
                                        float _1371 = _1366 * _1366;
                                        float _1372 = _1356 * _1371;
                                        float _1373 = _1355 * _1371;
                                        float _1374 = _1372 * _1373;
                                        float _1376 = 1.0 + (_1368 * _1368);
                                        float _1377 = _1370 * _1370;
                                        float4 _1387 = float4(_1374, ((_1374 * (_1376 + _1377)) - _1372) - _1373, (1.0 - (_1372 * _1376)) - (_1373 * (1.0 + _1377)), 1.0);
                                        float2 _1389 = _1387.yz * float2(0.3333333432674407958984375);
                                        float _1391 = _1389.y;
                                        float _1392 = _1389.x;
                                        float _1393 = -_1391;
                                        float _1395 = (_1393 * _1391) + _1392;
                                        float _1396 = -_1392;
                                        float _1398 = (_1396 * _1391) + _1374;
                                        float _1401 = dot(float2(_1391, _1396), float4(_1387.x, _1389.x, _1389.y, _1387.w).xy);
                                        float _1411 = sqrt(dot(float2(4.0 * _1395, -_1398), float3(_1395, _1398, _1401).zy));
                                        float _1414 = precise::atan2(_1411, -((((-2.0) * _1391) * _1395) + _1398)) * 0.3333333432674407958984375;
                                        float _1417 = 2.0 * sqrt(-_1395);
                                        float _1419 = _1417 * cos(_1414);
                                        float _1422 = _1417 * cos(_1414 + 2.0943334102630615234375);
                                        float _1427 = (((_1419 + _1422) > (2.0 * _1391)) ? _1419 : _1422) - _1391;
                                        float _1428 = -_1374;
                                        float _1430 = 2.0 * _1392;
                                        float _1436 = precise::atan2(_1374 * _1411, -((_1428 * _1398) + (_1430 * _1401))) * 0.3333333432674407958984375;
                                        float _1439 = 2.0 * sqrt(-_1401);
                                        float _1441 = _1439 * cos(_1436);
                                        float _1444 = _1439 * cos(_1436 + 2.0943334102630615234375);
                                        float _1448 = (((_1441 + _1444) < _1430) ? _1441 : _1444) + _1392;
                                        float _1451 = ((-_1427) * _1448) - _1428;
                                        float _1459 = _1428 / _1448;
                                        float _1460 = ((_1392 * _1451) - (_1391 * (_1427 * _1428))) / ((_1393 * _1451) + (_1392 * _1448));
                                        float3 _1461 = float3(_1459, _1460, _1427);
                                        float3 _1476;
                                        if ((_1459 < _1460) && (_1459 < _1427))
                                        {
                                            _1476 = _1461.yxz;
                                        }
                                        else
                                        {
                                            float3 _1474;
                                            if ((_1427 < _1459) && (_1427 < _1460))
                                            {
                                                _1474 = _1461.xzy;
                                            }
                                            else
                                            {
                                                _1474 = _1461;
                                            }
                                            _1476 = _1474;
                                        }
                                        float _1491 = -_1476.y;
                                        float _1493 = sqrt(_1491 / _1476.z);
                                        float _1495 = sqrt(_1491 / _1476.x);
                                        float _1503 = (_1493 * _1495) * rsqrt((1.0 + (_1493 * _1493)) * (1.0 + (_1495 * _1495)));
                                        _1517 = float3(_1503 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1372 * _1368) / (_1372 - _1476.y), (_1373 * _1370) / (_1373 - _1476.y), 1.0) * transpose(float3x3(_1358, _1357, _1365))).z * 0.5) + 0.5, _1503) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1518 = _1280;
                                    _1519 = _1517;
                                }
                                else
                                {
                                    _1518 = float3(0.0);
                                    _1519 = float3(0.0);
                                }
                                _1830 = _1518;
                                _1831 = _1519;
                            }
                            _1840 = _1830;
                            _1841 = _1831 * (((_305 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_735].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _350), 0.0, 1.0)) * _1011.x) + ((float3(1.0) - _305) * _1011.y));
                            break;
                        } while(false);
                        _1842 = _1840;
                        _1843 = _1841;
                    }
                    else
                    {
                        float3 _904 = fast::normalize(_379 + _759);
                        float3 _907 = float3(_898);
                        float3 _908 = float3(fast::clamp(dot(_379, _904), 0.0, 1.0));
                        float3 _912 = _398 + (((_908 * 2.0) * _908) * _384);
                        float _913 = _912.x;
                        float3 _914 = float3(1.0) - _907;
                        float _915 = _914.x;
                        float3 _926;
                        _926.x = (_907 * ((mix(1.0, _913, (((_915 * _915) * _915) * _915) * _915) * mix(1.0, _913, _416)) * _397)).x;
                        float _928 = fast::clamp(dot(_350, _904), 0.0, 1.0);
                        float _932 = (((_928 * _425) - _928) * _928) + 1.0;
                        _1842 = _926;
                        _1843 = (mix(_305, _454, float3(powr(1.0 - fast::clamp(dot(_759, _904), 0.0, 1.0), 5.0))) * ((_425 / (_932 * _932)) * (0.5 / ((_898 * _439) + (_391 * sqrt(((((-_898) * _425) + _898) * _898) + _425)))))) * _898;
                    }
                    _1849 = _711 + (_1843 * _891);
                    _1850 = _713 + (_891 * _1842.x);
                }
                else
                {
                    _1849 = _711;
                    _1850 = _713;
                }
                _712 = _1849;
                _714 = _1850;
            }
            else
            {
                _712 = _711;
                _714 = _713;
            }
            _709 = _708;
            _716 = _715;
            int _1853;
            uint _1855;
            uint _1856;
            int _1852 = _717;
            for (;;)
            {
                if (_716 < 8u)
                {
                    _1853 = int(spvFindLSB(_709 & uint((_1852 < 31) ? (~((1 << ((_1852 + 1) & 31)) - 1)) : 0)));
                    if (_1853 >= 0)
                    {
                        _718 = _1853;
                        break;
                    }
                    _1856 = _716 + 1u;
                    _1855 = Fwd_TileLightMask._m0[_1856 + _481];
                    _1852 = _1853;
                    _709 = _1855;
                    _716 = _1856;
                    continue;
                }
                else
                {
                    _718 = _1852;
                    break;
                }
            }
            _708 = _709;
            _711 = _712;
            _713 = _714;
            _715 = _716;
            _717 = _718;
            continue;
        }
        float3 _729 = ((_713 * ((_295 + (_295 * _337.z)) * fast::clamp(1.0 - dot(_305, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _711) + _205;
        float4 _730 = float4(_729.x, _729.y, _729.z, float4(0.0).w);
        _730.w = 1.0;
        _1875 = float4(_730.x, _730.y, _730.z, _730.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1875;
    return out;
}

