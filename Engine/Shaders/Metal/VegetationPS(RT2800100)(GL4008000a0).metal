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
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m8_pad[16];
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

constant float3 _132 = {};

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

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> detailTex [[texture(2)]], texture2d<float> opacityTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(6)]], texture2d_array<float> Fwd_SpotTexArray [[texture(7)]], texture2d<float> Fwd_RandomRotations [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(10)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float3 _160 = fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _163 = fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07));
    float4 _170 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _171 = float3(_170.y, _170.x, _132.z);
    float2 _172 = _170.yx;
    _171.z = sqrt(fast::clamp(1.0 + dot(_172, -_172), 0.0, 1.0));
    float4 _185 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _187 = PER_MATERIAL.MatSpecColor.w * _185.x;
    float4 _194 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _196 = PER_MATERIAL.MatDifColor.xyz * _194.xyz;
    float4 _212 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
    float4 _217 = ((_212.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _220 = _171.xy + _217.xy;
    float _224 = _187 + (_187 * _217.w);
    float3 _231 = fast::normalize(in.in_var_TEXCOORD1.xyz);
    float3 _236 = fast::normalize(fast::normalize(float3x3(_160, _163, cross(_160, _163) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) * float3(_220.x, _220.y, _171.z)) - (_231 * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x));
    float4 _242 = opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _249 = PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * _242.x, 0.0, 1.0);
    float2 _254 = in.in_var_TEXCOORD2.xy / float2(in.in_var_TEXCOORD2.w);
    float2 _258 = _254 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _261 = int(_258.x);
    int _262 = int(_258.y);
    int3 _264 = int4(_261, _262, 0, 0).xyz;
    float3 _275 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_264.xy), uint(_264.z), 0).x);
    float3 _277 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _278 = dot(_236, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _279 = fast::clamp(_278, 0.0, 1.0);
    float _280 = 1.0 - _224;
    float _282 = precise::max(_280 * _280, 0.001000000047497451305389404296875);
    float _283 = _282 * _282;
    float3 _285 = fast::normalize(_277 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _287 = fast::clamp(dot(_236, _285), 0.0, 1.0);
    float _291 = (((_287 * _283) - _287) * _287) + 1.0;
    float _295 = abs(dot(_236, _277));
    float _296 = _295 + 9.9999997473787516355514526367188e-06;
    float _302 = sqrt((((((-9.9999997473787516355514526367188e-06) - _295) * _283) + _296) * _296) + _283);
    float3 _317 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    float _327 = mix(0.0, 0.5, dot(_249, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float _328 = 1.0 + _327;
    float _330 = 1.0 / (_328 * _328);
    uint2 _347 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _349 = _347.x;
    uint _360 = ((uint(_254.y * float(_347.y)) * _349) + uint(_254.x * float(_349))) * 8u;
    float _363 = 6.0 - (_224 * 6.0);
    float _365 = fast::clamp(dot(-_231, _236), 0.0, 1.0);
    float4 _369 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_365, _224), level(0.0));
    float3 _372 = mix(_369.xxx, _369.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _375 = Fwd_RandomRotations.read(uint2(uint2(_258)), 0u);
    float _376 = _375.w;
    float _378 = fast::clamp(1.0 - _376, 0.0, 1.0);
    float _381 = fast::clamp(1.0 - (_376 * 1.5), 0.0, 1.0);
    float _382 = _378 * _378;
    float _384 = precise::max(_381 * _381, 0.300000011920928955078125);
    float _389 = fast::clamp((powr(_365 + _384, _224) - 1.0) + _384, 0.0, 1.0);
    float3 _393;
    float3 _396;
    _393 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _317, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _285), 0.0, 1.0), 5.0))) * ((_283 / (_291 * _291)) * (0.5 / ((_279 * _302) + (_296 * sqrt(((((-_279) * _283) + _279) * _279) + _283)))))) * _279) * _275;
    _396 = _275 * ((_249 * fast::clamp(((-_278) + _327) * _330, 0.0, 1.0)) + float3(fast::clamp((_278 + _327) * _330, 0.0, 1.0))).x;
    float3 _394;
    float3 _397;
    float _399;
    int _401;
    uint _403;
    uint _405;
    int _408;
    float _398 = 0.0;
    int _400 = -1;
    uint _402 = Fwd_TileLightMask._m0[_360];
    uint _404 = 0u;
    for (;;)
    {
        _408 = _400;
        _403 = _402;
        _405 = _404;
        int _409;
        uint _411;
        uint _412;
        for (;;)
        {
            if (_405 < 8u)
            {
                _409 = int(spvFindLSB(_403 & uint((_408 < 31) ? (~((1 << ((_408 + 1) & 31)) - 1)) : 0)));
                if (_409 >= 0)
                {
                    _401 = _409;
                    break;
                }
                _412 = _405 + 1u;
                _411 = Fwd_TileLightMask._m0[_412 + _360];
                _408 = _409;
                _403 = _411;
                _405 = _412;
                continue;
            }
            else
            {
                _401 = _408;
                break;
            }
        }
        uint _433 = uint(_401) + (_405 * 32u);
        int _436 = int(Fwd_TiledLightsShadeInfo._m0[_433].lightType);
        if ((_401 < 0) || (_436 > 4))
        {
            break;
        }
        if (((_436 == 1) && (_398 < 1.0)) && true)
        {
            float3 _459 = Fwd_TiledLightsShadeInfo._m0[_433].posRad.xyz - (in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _463 = dot(Fwd_TiledLightsShadeInfo._m0[_433].projectorMatrix[0u].xyz, _459);
            float _467 = dot(Fwd_TiledLightsShadeInfo._m0[_433].projectorMatrix[1u].xyz, _459);
            float _471 = dot(Fwd_TiledLightsShadeInfo._m0[_433].projectorMatrix[2u].xyz, _459);
            float3 _472 = float3(_463, _467, _471);
            float3 _583;
            float3 _584;
            float _585;
            if (((abs(_463) < 1.0) && (abs(_467) < 1.0)) && (abs(_471) < 1.0))
            {
                float3 _483 = _472 * _472;
                float3 _484 = _483.yzx;
                float3 _485 = _483.zxy;
                float3 _498 = (_472 * sqrt((float3(1.0) - ((_484 + _485) * 0.5)) + ((_484 * _485) * 0.3333333432674407958984375))) * 1.0;
                float _504 = fast::clamp(fast::clamp(1.0 + dot(_498, -_498), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_433].attenuationParams)[1], 0.0, 1.0);
                float _520 = (1.0 - _398) * (((_504 * _504) * (3.0 - (2.0 * _504))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_433].attenuationParams)[0]);
                float _522 = float(Fwd_TiledLightsShadeInfo._m0[_433].resIndex & 65535u);
                float4 _526 = float4(_236, _522);
                float4 _529 = Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _526.xyz, uint(rint(_526.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_433].resIndex >> 16u) & 255u)));
                float3 _536 = Fwd_TiledLightsShadeInfo._m0[_433].color.xyz * _520;
                float3 _547 = fast::normalize(reflect(_231, _236));
                float3 _553 = select((_459 + Fwd_TiledLightsShadeInfo._m0[_433].shadowMatrix[0u].xyz) / _547, (_459 + Fwd_TiledLightsShadeInfo._m0[_433].shadowMatrix[1u].xyz) / _547, _547 > float3(0.0));
                float3 _561 = (-_459) + (_547 * precise::min(precise::min(_553.x, _553.y), _553.z));
                float4 _566 = float4(_561, _522);
                _583 = _393 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _566.xyz, uint(rint(_566.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_433].resIndex >> 24u) & 255u), _363))).xyz) * _372).xyz * _536) * _389) * Fwd_TiledLightsShadeInfo._m0[_433].color.w);
                _584 = _396 + ((float3(_529.xyz).xyz * _536) * _382);
                _585 = _398 + _520;
            }
            else
            {
                _583 = _393;
                _584 = _396;
                _585 = _398;
            }
            _394 = _583;
            _397 = _584;
            _399 = _585;
        }
        else
        {
            _394 = _393;
            _397 = _396;
            _399 = _398;
        }
        _393 = _394;
        _396 = _397;
        _398 = _399;
        _400 = _401;
        _402 = _403;
        _404 = _405;
        continue;
    }
    float3 _589;
    float3 _591;
    _589 = _393;
    _591 = _396;
    uint _587;
    float3 _590;
    float3 _592;
    uint _594;
    int _596;
    uint _586 = _403;
    uint _593 = _405;
    int _595 = _401;
    for (;;)
    {
        if (_595 < 0)
        {
            break;
        }
        uint _611 = uint(_595) + (_593 * 32u);
        int _614 = int(Fwd_TiledLightsShadeInfo._m0[_611].lightType);
        float3 _625 = in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _626 = Fwd_TiledLightsShadeInfo._m0[_611].posRad.xyz - _625;
        float _629 = length(_626);
        if ((true && (_614 > 4)) && (_629 < Fwd_TiledLightsShadeInfo._m0[_611].posRad.w))
        {
            float3 _635 = fast::normalize(_626);
            float _644 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_611].posRad.w - _629) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_611].posRad.w), 0.0, 1.0);
            float _648 = 1.0 + (precise::max(_629 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_611].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_611].attenuationParams)[0]);
            float _651 = (_644 * _644) / (_648 * _648);
            float3 _652 = Fwd_TiledLightsShadeInfo._m0[_611].color.xyz * _651;
            float3 _749;
            bool _750;
            bool _751;
            if (_614 == 6)
            {
                float3 _746;
                bool _747;
                bool _748;
                if (_651 > 0.0)
                {
                    float4 _710 = float4(_625, 1.0) * Fwd_TiledLightsShadeInfo._m0[_611].projectorMatrix;
                    float _711 = _710.w;
                    float2 _714 = _710.xy / float2(_711);
                    float _716 = _714.x;
                    float _717 = _714.y;
                    bool _723 = ((_711 < 0.0) || (precise::min(_716, _717) < 0.0)) || (precise::max(_716, _717) > 1.0);
                    float3 _740;
                    if (_723)
                    {
                        _740 = _652;
                    }
                    else
                    {
                        float3 _734 = float3(_716, _717, float(Fwd_TiledLightsShadeInfo._m0[_611].resIndex & 65535u));
                        _740 = _652 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _734.xy, uint(rint(_734.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_611].resIndex >> 16u) & 255u))).xxx;
                    }
                    _746 = _740;
                    _747 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_611].shadowParams)[0] > 0.0) ? true : false;
                    _748 = _723 ? true : false;
                }
                else
                {
                    _746 = _652;
                    _747 = false;
                    _748 = false;
                }
                _749 = _746;
                _750 = _747;
                _751 = _748;
            }
            else
            {
                bool _657 = _614 == 7;
                bool _699;
                if (_657)
                {
                    float3 _660 = abs(_626);
                    float _661 = _660.x;
                    float _662 = _660.y;
                    float _664 = _660.z;
                    _699 = Fwd_TiledLightsShadeInfo._m0[_611].resIndex != uint((((int(_661 > _662) * int(_661 > _664)) * int(_626.x == _661)) + ((int(_661 <= _662) * int(_662 > _664)) * (2 + int(_626.y == _662)))) + ((int(_661 <= _664) * int(_662 <= _664)) * (4 + int(_626.z == _664))));
                }
                else
                {
                    _699 = false;
                }
                _749 = _652;
                _750 = _657 ? true : false;
                _751 = _699;
            }
            float3 _814;
            float3 _815;
            if (!_751)
            {
                float _766;
                if (_750)
                {
                    uint3 _761 = uint3(int3(_261, _262, int(Fwd_TiledLightsShadeInfo._m0[_611].shadowMaskIndex)));
                    _766 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_761.xy), uint(_761.z), 0u)).x;
                }
                else
                {
                    _766 = 1.0;
                }
                float3 _767 = _749 * _766;
                float _768 = dot(_236, _635);
                float _769 = fast::clamp(_768, 0.0, 1.0);
                float3 _771 = fast::normalize(_277 + _635);
                float _773 = fast::clamp(dot(_236, _771), 0.0, 1.0);
                float _777 = (((_773 * _283) - _773) * _773) + 1.0;
                _814 = _589 + (((mix(PER_MATERIAL.MatSpecColor.xyz, _317, float3(powr(1.0 - fast::clamp(dot(_635, _771), 0.0, 1.0), 5.0))) * ((_283 / (_777 * _777)) * (0.5 / ((_769 * _302) + (_296 * sqrt(((((-_769) * _283) + _769) * _769) + _283)))))) * _769) * _767);
                _815 = _591 + (_767 * ((_249 * fast::clamp(((-_768) + _327) * _330, 0.0, 1.0)) + float3(fast::clamp((_768 + _327) * _330, 0.0, 1.0))).x);
            }
            else
            {
                _814 = _589;
                _815 = _591;
            }
            _590 = _814;
            _592 = _815;
        }
        else
        {
            _590 = _589;
            _592 = _591;
        }
        _587 = _586;
        _594 = _593;
        int _818;
        uint _820;
        uint _821;
        int _817 = _595;
        for (;;)
        {
            if (_594 < 8u)
            {
                _818 = int(spvFindLSB(_587 & uint((_817 < 31) ? (~((1 << ((_817 + 1) & 31)) - 1)) : 0)));
                if (_818 >= 0)
                {
                    _596 = _818;
                    break;
                }
                _821 = _594 + 1u;
                _820 = Fwd_TileLightMask._m0[_821 + _360];
                _817 = _818;
                _587 = _820;
                _594 = _821;
                continue;
            }
            else
            {
                _596 = _817;
                break;
            }
        }
        _586 = _587;
        _589 = _590;
        _591 = _592;
        _593 = _594;
        _595 = _596;
        continue;
    }
    float3 _606 = (_591 * ((_196 + (_196 * _217.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _589;
    float4 _607 = float4(_606.x, _606.y, _606.z, float4(0.0).w);
    _607.w = 1.0;
    out.out_var_SV_Target0 = _607;
    return out;
}

