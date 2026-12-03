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

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> detailTex [[texture(1)]], texture2d<float> opacityTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(5)]], texture2d_array<float> Fwd_SpotTexArray [[texture(6)]], texture2d<float> Fwd_RandomRotations [[texture(7)]], texture2d<float> diffuseTex [[texture(8)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(9)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    float3 _145 = fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _148 = fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07));
    float4 _159 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _161 = PER_MATERIAL.MatSpecColor.w * _159.x;
    float4 _168 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _170 = PER_MATERIAL.MatDifColor.xyz * _168.xyz;
    float4 _187 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
    float4 _192 = ((_187.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float _196 = _161 + (_161 * _192.w);
    float3 _203 = fast::normalize(in.in_var_TEXCOORD1.xyz);
    float3 _208 = fast::normalize(fast::normalize(float3x3(_145, _148, cross(_145, _148) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) * float3(_192.x, _192.y, float3(0.0, 0.0, 1.0).z)) - (_203 * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x));
    float4 _214 = opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _221 = PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * _214.x, 0.0, 1.0);
    float2 _226 = in.in_var_TEXCOORD2.xy / float2(in.in_var_TEXCOORD2.w);
    float2 _230 = _226 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _233 = int(_230.x);
    int _234 = int(_230.y);
    int3 _236 = int4(_233, _234, 0, 0).xyz;
    float3 _247 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_236.xy), uint(_236.z), 0).x);
    float3 _249 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _250 = dot(_208, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _251 = fast::clamp(_250, 0.0, 1.0);
    float _252 = 1.0 - _196;
    float _254 = precise::max(_252 * _252, 0.001000000047497451305389404296875);
    float _255 = _254 * _254;
    float3 _257 = fast::normalize(_249 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _259 = fast::clamp(dot(_208, _257), 0.0, 1.0);
    float _263 = (((_259 * _255) - _259) * _259) + 1.0;
    float _267 = abs(dot(_208, _249));
    float _268 = _267 + 9.9999997473787516355514526367188e-06;
    float _274 = sqrt((((((-9.9999997473787516355514526367188e-06) - _267) * _255) + _268) * _268) + _255);
    float3 _289 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    float _299 = mix(0.0, 0.5, dot(_221, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float _300 = 1.0 + _299;
    float _302 = 1.0 / (_300 * _300);
    uint2 _319 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _321 = _319.x;
    uint _332 = ((uint(_226.y * float(_319.y)) * _321) + uint(_226.x * float(_321))) * 8u;
    float _335 = 6.0 - (_196 * 6.0);
    float _337 = fast::clamp(dot(-_203, _208), 0.0, 1.0);
    float4 _341 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_337, _196), level(0.0));
    float3 _344 = mix(_341.xxx, _341.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _347 = Fwd_RandomRotations.read(uint2(uint2(_230)), 0u);
    float _348 = _347.w;
    float _350 = fast::clamp(1.0 - _348, 0.0, 1.0);
    float _353 = fast::clamp(1.0 - (_348 * 1.5), 0.0, 1.0);
    float _354 = _350 * _350;
    float _356 = precise::max(_353 * _353, 0.300000011920928955078125);
    float _361 = fast::clamp((powr(_337 + _356, _196) - 1.0) + _356, 0.0, 1.0);
    float3 _365;
    float3 _368;
    _365 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _289, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _257), 0.0, 1.0), 5.0))) * ((_255 / (_263 * _263)) * (0.5 / ((_251 * _274) + (_268 * sqrt(((((-_251) * _255) + _251) * _251) + _255)))))) * _251) * _247;
    _368 = _247 * ((_221 * fast::clamp(((-_250) + _299) * _302, 0.0, 1.0)) + float3(fast::clamp((_250 + _299) * _302, 0.0, 1.0))).x;
    float3 _366;
    float3 _369;
    float _371;
    int _373;
    uint _375;
    uint _377;
    int _380;
    float _370 = 0.0;
    int _372 = -1;
    uint _374 = Fwd_TileLightMask._m0[_332];
    uint _376 = 0u;
    for (;;)
    {
        _380 = _372;
        _375 = _374;
        _377 = _376;
        int _381;
        uint _383;
        uint _384;
        for (;;)
        {
            if (_377 < 8u)
            {
                _381 = int(spvFindLSB(_375 & uint((_380 < 31) ? (~((1 << ((_380 + 1) & 31)) - 1)) : 0)));
                if (_381 >= 0)
                {
                    _373 = _381;
                    break;
                }
                _384 = _377 + 1u;
                _383 = Fwd_TileLightMask._m0[_384 + _332];
                _380 = _381;
                _375 = _383;
                _377 = _384;
                continue;
            }
            else
            {
                _373 = _380;
                break;
            }
        }
        uint _405 = uint(_373) + (_377 * 32u);
        int _408 = int(Fwd_TiledLightsShadeInfo._m0[_405].lightType);
        if ((_373 < 0) || (_408 > 4))
        {
            break;
        }
        if (((_408 == 1) && (_370 < 1.0)) && true)
        {
            float3 _431 = Fwd_TiledLightsShadeInfo._m0[_405].posRad.xyz - (in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _435 = dot(Fwd_TiledLightsShadeInfo._m0[_405].projectorMatrix[0u].xyz, _431);
            float _439 = dot(Fwd_TiledLightsShadeInfo._m0[_405].projectorMatrix[1u].xyz, _431);
            float _443 = dot(Fwd_TiledLightsShadeInfo._m0[_405].projectorMatrix[2u].xyz, _431);
            float3 _444 = float3(_435, _439, _443);
            float3 _555;
            float3 _556;
            float _557;
            if (((abs(_435) < 1.0) && (abs(_439) < 1.0)) && (abs(_443) < 1.0))
            {
                float3 _455 = _444 * _444;
                float3 _456 = _455.yzx;
                float3 _457 = _455.zxy;
                float3 _470 = (_444 * sqrt((float3(1.0) - ((_456 + _457) * 0.5)) + ((_456 * _457) * 0.3333333432674407958984375))) * 1.0;
                float _476 = fast::clamp(fast::clamp(1.0 + dot(_470, -_470), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_405].attenuationParams)[1], 0.0, 1.0);
                float _492 = (1.0 - _370) * (((_476 * _476) * (3.0 - (2.0 * _476))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_405].attenuationParams)[0]);
                float _494 = float(Fwd_TiledLightsShadeInfo._m0[_405].resIndex & 65535u);
                float4 _498 = float4(_208, _494);
                float3 _508 = Fwd_TiledLightsShadeInfo._m0[_405].color.xyz * _492;
                float3 _519 = fast::normalize(reflect(_203, _208));
                float3 _525 = select((_431 + Fwd_TiledLightsShadeInfo._m0[_405].shadowMatrix[0u].xyz) / _519, (_431 + Fwd_TiledLightsShadeInfo._m0[_405].shadowMatrix[1u].xyz) / _519, _519 > float3(0.0));
                float3 _533 = (-_431) + (_519 * precise::min(precise::min(_525.x, _525.y), _525.z));
                float4 _538 = float4(_533, _494);
                _555 = _365 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _538.xyz, uint(rint(_538.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_405].resIndex >> 24u) & 255u), _335))).xyz) * _344).xyz * _508) * _361) * Fwd_TiledLightsShadeInfo._m0[_405].color.w);
                _556 = _368 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _498.xyz, uint(rint(_498.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_405].resIndex >> 16u) & 255u))).xyz).xyz * _508) * _354);
                _557 = _370 + _492;
            }
            else
            {
                _555 = _365;
                _556 = _368;
                _557 = _370;
            }
            _366 = _555;
            _369 = _556;
            _371 = _557;
        }
        else
        {
            _366 = _365;
            _369 = _368;
            _371 = _370;
        }
        _365 = _366;
        _368 = _369;
        _370 = _371;
        _372 = _373;
        _374 = _375;
        _376 = _377;
        continue;
    }
    float3 _561;
    float3 _563;
    _561 = _365;
    _563 = _368;
    uint _559;
    float3 _562;
    float3 _564;
    uint _566;
    int _568;
    uint _558 = _375;
    uint _565 = _377;
    int _567 = _373;
    for (;;)
    {
        if (_567 < 0)
        {
            break;
        }
        uint _583 = uint(_567) + (_565 * 32u);
        int _586 = int(Fwd_TiledLightsShadeInfo._m0[_583].lightType);
        float3 _597 = in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _598 = Fwd_TiledLightsShadeInfo._m0[_583].posRad.xyz - _597;
        float _601 = length(_598);
        if ((true && (_586 > 4)) && (_601 < Fwd_TiledLightsShadeInfo._m0[_583].posRad.w))
        {
            float3 _607 = fast::normalize(_598);
            float _616 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_583].posRad.w - _601) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_583].posRad.w), 0.0, 1.0);
            float _620 = 1.0 + (precise::max(_601 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_583].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_583].attenuationParams)[0]);
            float _623 = (_616 * _616) / (_620 * _620);
            float3 _624 = Fwd_TiledLightsShadeInfo._m0[_583].color.xyz * _623;
            float3 _721;
            bool _722;
            bool _723;
            if (_586 == 6)
            {
                float3 _718;
                bool _719;
                bool _720;
                if (_623 > 0.0)
                {
                    float4 _682 = float4(_597, 1.0) * Fwd_TiledLightsShadeInfo._m0[_583].projectorMatrix;
                    float _683 = _682.w;
                    float2 _686 = _682.xy / float2(_683);
                    float _688 = _686.x;
                    float _689 = _686.y;
                    bool _695 = ((_683 < 0.0) || (precise::min(_688, _689) < 0.0)) || (precise::max(_688, _689) > 1.0);
                    float3 _712;
                    if (_695)
                    {
                        _712 = _624;
                    }
                    else
                    {
                        float3 _706 = float3(_688, _689, float(Fwd_TiledLightsShadeInfo._m0[_583].resIndex & 65535u));
                        _712 = _624 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _706.xy, uint(rint(_706.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_583].resIndex >> 16u) & 255u))).xxx;
                    }
                    _718 = _712;
                    _719 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_583].shadowParams)[0] > 0.0) ? true : false;
                    _720 = _695 ? true : false;
                }
                else
                {
                    _718 = _624;
                    _719 = false;
                    _720 = false;
                }
                _721 = _718;
                _722 = _719;
                _723 = _720;
            }
            else
            {
                bool _629 = _586 == 7;
                bool _671;
                if (_629)
                {
                    float3 _632 = abs(_598);
                    float _633 = _632.x;
                    float _634 = _632.y;
                    float _636 = _632.z;
                    _671 = Fwd_TiledLightsShadeInfo._m0[_583].resIndex != uint((((int(_633 > _634) * int(_633 > _636)) * int(_598.x == _633)) + ((int(_633 <= _634) * int(_634 > _636)) * (2 + int(_598.y == _634)))) + ((int(_633 <= _636) * int(_634 <= _636)) * (4 + int(_598.z == _636))));
                }
                else
                {
                    _671 = false;
                }
                _721 = _624;
                _722 = _629 ? true : false;
                _723 = _671;
            }
            float3 _786;
            float3 _787;
            if (!_723)
            {
                float _738;
                if (_722)
                {
                    uint3 _733 = uint3(int3(_233, _234, int(Fwd_TiledLightsShadeInfo._m0[_583].shadowMaskIndex)));
                    _738 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_733.xy), uint(_733.z), 0u)).x;
                }
                else
                {
                    _738 = 1.0;
                }
                float3 _739 = _721 * _738;
                float _740 = dot(_208, _607);
                float _741 = fast::clamp(_740, 0.0, 1.0);
                float3 _743 = fast::normalize(_249 + _607);
                float _745 = fast::clamp(dot(_208, _743), 0.0, 1.0);
                float _749 = (((_745 * _255) - _745) * _745) + 1.0;
                _786 = _561 + (((mix(PER_MATERIAL.MatSpecColor.xyz, _289, float3(powr(1.0 - fast::clamp(dot(_607, _743), 0.0, 1.0), 5.0))) * ((_255 / (_749 * _749)) * (0.5 / ((_741 * _274) + (_268 * sqrt(((((-_741) * _255) + _741) * _741) + _255)))))) * _741) * _739);
                _787 = _563 + (_739 * ((_221 * fast::clamp(((-_740) + _299) * _302, 0.0, 1.0)) + float3(fast::clamp((_740 + _299) * _302, 0.0, 1.0))).x);
            }
            else
            {
                _786 = _561;
                _787 = _563;
            }
            _562 = _786;
            _564 = _787;
        }
        else
        {
            _562 = _561;
            _564 = _563;
        }
        _559 = _558;
        _566 = _565;
        int _790;
        uint _792;
        uint _793;
        int _789 = _567;
        for (;;)
        {
            if (_566 < 8u)
            {
                _790 = int(spvFindLSB(_559 & uint((_789 < 31) ? (~((1 << ((_789 + 1) & 31)) - 1)) : 0)));
                if (_790 >= 0)
                {
                    _568 = _790;
                    break;
                }
                _793 = _566 + 1u;
                _792 = Fwd_TileLightMask._m0[_793 + _332];
                _789 = _790;
                _559 = _792;
                _566 = _793;
                continue;
            }
            else
            {
                _568 = _789;
                break;
            }
        }
        _558 = _559;
        _561 = _562;
        _563 = _564;
        _565 = _566;
        _567 = _568;
        continue;
    }
    float3 _578 = (_563 * ((_170 + (_170 * _192.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _561;
    float4 _579 = float4(_578.x, _578.y, _578.z, float4(0.0).w);
    _579.w = 1.0;
    out.out_var_SV_Target0 = _579;
    return out;
}

