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
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> DecalOpacityTex [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1794;
    do
    {
        float3 _174 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _176 = dot(_174, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _200;
        if (_176)
        {
            float4 _185 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _186 = _185.xyz;
            _200 = _174 * precise::max((_186 * powr(precise::max(dot(_186, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.x - 1.0)).xyz * _185.w, float3(0.0)).xyz;
        }
        else
        {
            _200 = _174;
        }
        if (_176 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1794 = float4(_200.x, _200.y, _200.z, float4(0.0).w);
            break;
        }
        float4 _219 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _220 = float3(_219.y, _219.x, _158.z);
        float2 _221 = _219.yx;
        _220.z = sqrt(fast::clamp(1.0 + dot(_221, -_221), 0.0, 1.0));
        float4 _234 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _236 = PER_MATERIAL.MatSpecColor.w * _234.x;
        float4 _242 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _249 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _220);
        float2 _254 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _259 = _254 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _262 = int(_259.x);
        int _263 = int(_259.y);
        int3 _265 = int4(_262, _263, 0, 0).xyz;
        float3 _276 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_265.xy), uint(_265.z), 0).x);
        float3 _278 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _280 = fast::clamp(dot(_249, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _282 = 1.0 - precise::min(_236, 1.0);
        float _283 = _282 * _282;
        float3 _285 = fast::normalize(_278 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _289 = abs(dot(_249, _278));
        float _290 = _289 + 9.9999997473787516355514526367188e-06;
        float3 _291 = float3(_280);
        float3 _293 = float3(fast::clamp(dot(_278, _285), 0.0, 1.0));
        float _296 = mix(1.0, 0.662251651287078857421875, _283);
        float3 _297 = float3(0.5 * _283);
        float3 _301 = _297 + (((_293 * 2.0) * _293) * _283);
        float _302 = _301.x;
        float3 _303 = float3(1.0) - _291;
        float _304 = _303.x;
        float3 _310 = float3(1.0) - precise::max(float3(_290), float3(0.100000001490116119384765625));
        float _311 = _310.x;
        float _315 = (((_311 * _311) * _311) * _311) * _311;
        float _321 = 1.0 - _236;
        float _322 = _321 * _321;
        float _323 = precise::max(_322, 0.001000000047497451305389404296875);
        float _324 = _323 * _323;
        float _326 = fast::clamp(dot(_249, _285), 0.0, 1.0);
        float _330 = (((_326 * _324) - _326) * _326) + 1.0;
        float _338 = sqrt((((((-9.9999997473787516355514526367188e-06) - _289) * _324) + _290) * _290) + _324);
        float3 _353 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _367 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _369 = _367.x;
        uint _380 = ((uint(_254.y * float(_367.y)) * _369) + uint(_254.x * float(_369))) * 8u;
        float3 _381 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _382 = -_381;
        float _384 = 6.0 - (_236 * 6.0);
        float _386 = fast::clamp(dot(_382, _249), 0.0, 1.0);
        float4 _390 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_386, _236), level(0.0));
        float3 _393 = mix(_390.xxx, _390.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _396 = Fwd_RandomRotations.read(uint2(uint2(_259)), 0u);
        float _397 = _396.w;
        float _399 = fast::clamp(1.0 - _397, 0.0, 1.0);
        float _402 = fast::clamp(1.0 - (_397 * 1.5), 0.0, 1.0);
        float _403 = _399 * _399;
        float _405 = precise::max(_402 * _402, 0.300000011920928955078125);
        float _410 = fast::clamp((powr(_386 + _405, _236) - 1.0) + _405, 0.0, 1.0);
        float3 _414;
        float3 _417;
        _414 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _353, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _285), 0.0, 1.0), 5.0))) * ((_324 / (_330 * _330)) * (0.5 / ((_280 * _338) + (_290 * sqrt(((((-_280) * _324) + _280) * _280) + _324)))))) * _280) * _276;
        _417 = _276 * (_291 * ((mix(1.0, _302, (((_304 * _304) * _304) * _304) * _304) * mix(1.0, _302, _315)) * _296)).x;
        float3 _415;
        float3 _418;
        float _420;
        int _422;
        uint _424;
        uint _426;
        int _429;
        float _419 = 0.0;
        int _421 = -1;
        uint _423 = Fwd_TileLightMask._m0[_380];
        uint _425 = 0u;
        for (;;)
        {
            _429 = _421;
            _424 = _423;
            _426 = _425;
            int _430;
            uint _432;
            uint _433;
            for (;;)
            {
                if (_426 < 8u)
                {
                    _430 = int(spvFindLSB(_424 & uint((_429 < 31) ? (~((1 << ((_429 + 1) & 31)) - 1)) : 0)));
                    if (_430 >= 0)
                    {
                        _422 = _430;
                        break;
                    }
                    _433 = _426 + 1u;
                    _432 = Fwd_TileLightMask._m0[_433 + _380];
                    _429 = _430;
                    _424 = _432;
                    _426 = _433;
                    continue;
                }
                else
                {
                    _422 = _429;
                    break;
                }
            }
            uint _454 = uint(_422) + (_426 * 32u);
            int _457 = int(Fwd_TiledLightsShadeInfo._m0[_454].lightType);
            if ((_422 < 0) || (_457 > 4))
            {
                break;
            }
            if (((_457 == 1) && (_419 < 1.0)) && true)
            {
                float3 _480 = Fwd_TiledLightsShadeInfo._m0[_454].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _484 = dot(Fwd_TiledLightsShadeInfo._m0[_454].projectorMatrix[0u].xyz, _480);
                float _488 = dot(Fwd_TiledLightsShadeInfo._m0[_454].projectorMatrix[1u].xyz, _480);
                float _492 = dot(Fwd_TiledLightsShadeInfo._m0[_454].projectorMatrix[2u].xyz, _480);
                float3 _493 = float3(_484, _488, _492);
                float3 _604;
                float3 _605;
                float _606;
                if (((abs(_484) < 1.0) && (abs(_488) < 1.0)) && (abs(_492) < 1.0))
                {
                    float3 _504 = _493 * _493;
                    float3 _505 = _504.yzx;
                    float3 _506 = _504.zxy;
                    float3 _519 = (_493 * sqrt((float3(1.0) - ((_505 + _506) * 0.5)) + ((_505 * _506) * 0.3333333432674407958984375))) * 1.0;
                    float _525 = fast::clamp(fast::clamp(1.0 + dot(_519, -_519), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_454].attenuationParams)[1], 0.0, 1.0);
                    float _541 = (1.0 - _419) * (((_525 * _525) * (3.0 - (2.0 * _525))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_454].attenuationParams)[0]);
                    float _543 = float(Fwd_TiledLightsShadeInfo._m0[_454].resIndex & 65535u);
                    float4 _547 = float4(_249, _543);
                    float3 _557 = Fwd_TiledLightsShadeInfo._m0[_454].color.xyz * _541;
                    float3 _568 = fast::normalize(reflect(_381, _249));
                    float3 _574 = select((_480 + Fwd_TiledLightsShadeInfo._m0[_454].shadowMatrix[0u].xyz) / _568, (_480 + Fwd_TiledLightsShadeInfo._m0[_454].shadowMatrix[1u].xyz) / _568, _568 > float3(0.0));
                    float4 _587 = float4((-_480) + (_568 * precise::min(precise::min(_574.x, _574.y), _574.z)), _543);
                    float4 _591 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _587.xyz, uint(rint(_587.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_454].resIndex >> 24u) & 255u), _384)));
                    _604 = _414 + ((((float3(_591.xyz) * _393).xyz * _557) * _410) * Fwd_TiledLightsShadeInfo._m0[_454].color.w);
                    _605 = _417 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _547.xyz, uint(rint(_547.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_454].resIndex >> 16u) & 255u))).xyz).xyz * _557) * _403);
                    _606 = _419 + _541;
                }
                else
                {
                    _604 = _414;
                    _605 = _417;
                    _606 = _419;
                }
                _415 = _604;
                _418 = _605;
                _420 = _606;
            }
            else
            {
                _415 = _414;
                _418 = _417;
                _420 = _419;
            }
            _414 = _415;
            _417 = _418;
            _419 = _420;
            _421 = _422;
            _423 = _424;
            _425 = _426;
            continue;
        }
        float3 _610;
        float3 _612;
        _610 = _414;
        _612 = _417;
        uint _608;
        float3 _611;
        float3 _613;
        uint _615;
        int _617;
        uint _607 = _424;
        uint _614 = _426;
        int _616 = _422;
        for (;;)
        {
            if (_616 < 0)
            {
                break;
            }
            uint _654 = uint(_616) + (_614 * 32u);
            int _657 = int(Fwd_TiledLightsShadeInfo._m0[_654].lightType);
            float3 _668 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _669 = Fwd_TiledLightsShadeInfo._m0[_654].posRad.xyz - _668;
            float _672 = length(_669);
            if ((true && (_657 > 4)) && (_672 < Fwd_TiledLightsShadeInfo._m0[_654].posRad.w))
            {
                float3 _678 = fast::normalize(_669);
                float _687 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_654].posRad.w - _672) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_654].posRad.w), 0.0, 1.0);
                float _691 = 1.0 + (precise::max(_672 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_654].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_654].attenuationParams)[0]);
                float _694 = (_687 * _687) / (_691 * _691);
                float3 _695 = Fwd_TiledLightsShadeInfo._m0[_654].color.xyz * _694;
                float3 _792;
                bool _793;
                bool _794;
                if (_657 == 6)
                {
                    float3 _789;
                    bool _790;
                    bool _791;
                    if (_694 > 0.0)
                    {
                        float4 _753 = float4(_668, 1.0) * Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix;
                        float _754 = _753.w;
                        float2 _757 = _753.xy / float2(_754);
                        float _759 = _757.x;
                        float _760 = _757.y;
                        bool _766 = ((_754 < 0.0) || (precise::min(_759, _760) < 0.0)) || (precise::max(_759, _760) > 1.0);
                        float3 _783;
                        if (_766)
                        {
                            _783 = _695;
                        }
                        else
                        {
                            float3 _777 = float3(_759, _760, float(Fwd_TiledLightsShadeInfo._m0[_654].resIndex & 65535u));
                            _783 = _695 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _777.xy, uint(rint(_777.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_654].resIndex >> 16u) & 255u))).xxx;
                        }
                        _789 = _783;
                        _790 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_654].shadowParams)[0] > 0.0) ? true : false;
                        _791 = _766 ? true : false;
                    }
                    else
                    {
                        _789 = _695;
                        _790 = false;
                        _791 = false;
                    }
                    _792 = _789;
                    _793 = _790;
                    _794 = _791;
                }
                else
                {
                    bool _700 = _657 == 7;
                    bool _742;
                    if (_700)
                    {
                        float3 _703 = abs(_669);
                        float _704 = _703.x;
                        float _705 = _703.y;
                        float _707 = _703.z;
                        _742 = Fwd_TiledLightsShadeInfo._m0[_654].resIndex != uint((((int(_704 > _705) * int(_704 > _707)) * int(_669.x == _704)) + ((int(_704 <= _705) * int(_705 > _707)) * (2 + int(_669.y == _705)))) + ((int(_704 <= _707) * int(_705 <= _707)) * (4 + int(_669.z == _707))));
                    }
                    else
                    {
                        _742 = false;
                    }
                    _792 = _695;
                    _793 = _700 ? true : false;
                    _794 = _742;
                }
                float3 _1768;
                float3 _1769;
                if (!_794)
                {
                    float _809;
                    if (_793)
                    {
                        uint3 _804 = uint3(int3(_262, _263, int(Fwd_TiledLightsShadeInfo._m0[_654].shadowMaskIndex)));
                        _809 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_804.xy), uint(_804.z), 0u)).x;
                    }
                    else
                    {
                        _809 = 1.0;
                    }
                    float3 _810 = _792 * _809;
                    float _817 = fast::clamp(dot(_249, _678), 0.0, 1.0);
                    float3 _1761;
                    float3 _1762;
                    if (_657 == 8)
                    {
                        float _873 = float(Fwd_TiledLightsShadeInfo._m0[_654].resIndex & 65535u);
                        float3 _1759;
                        float3 _1760;
                        do
                        {
                            float3 _880 = float3(Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[0].z);
                            float3 _884 = float3(Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[1].z);
                            float3 _888 = float3(Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[2].z);
                            float3 _892 = float3(Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[3].z);
                            uint _894 = uint(Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[0].w);
                            bool _896 = Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[1].w != 0.0;
                            bool _898 = Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[2].w != 0.0;
                            float3 _908 = _880 - in.in_var_TEXCOORD3.xyz;
                            bool _910 = dot(_908, cross(_884 - _880, _892 - _880)) < 0.0;
                            bool _911 = !_896;
                            if (_910 && _911)
                            {
                                _1759 = float3(0.0);
                                _1760 = float3(0.0);
                                break;
                            }
                            float _917 = fast::clamp(dot(_249, _382), 0.0, 1.0);
                            float2 _922 = (float2(precise::max(_322, 0.0199999995529651641845703125), sqrt(1.0 - _917)) * 0.984375) + float2(0.0078125);
                            float4 _926 = LTCTex_1.sample(SampStateTrilinearClamp, _922, level(0.0));
                            float4 _930 = LTCTex_2.sample(SampStateTrilinearClamp, _922, level(0.0));
                            float3x3 _937 = float3x3(float3(_926.x, 0.0, _926.z), float3(0.0, 1.0, 0.0), float3(_926.y, 0.0, _926.w));
                            float3 _940 = fast::normalize(_382 - (_249 * _917));
                            float3 _941 = cross(_249, _940);
                            float3 _1749;
                            float3 _1750;
                            if (_894 == 1u)
                            {
                                float3x3 _1439 = float3x3(_940, _941, _249);
                                float3x3 _1440 = _1439 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1441 = _908 * _1440;
                                float3 _1442 = _884 - in.in_var_TEXCOORD3.xyz;
                                float3 _1443 = _1442 * _1440;
                                float3 _1444 = _888 - in.in_var_TEXCOORD3.xyz;
                                float3 _1446 = _892 - in.in_var_TEXCOORD3.xyz;
                                float3 _1447 = _1446 * _1440;
                                float3 _1490;
                                if (_898)
                                {
                                    float3 _1450 = _1443 - _1441;
                                    float3 _1451 = _1447 - _1441;
                                    float3 _1452 = cross(_1450, _1451);
                                    float _1453 = dot(_1452, _1452);
                                    float _1454 = dot(_1452, _1441);
                                    float3 _1458 = ((_1452 * _1454) / float3(_1453)) - _1441;
                                    float _1459 = dot(_1450, _1451);
                                    float _1461 = 1.0 / dot(_1450, _1450);
                                    float3 _1464 = _1451 - ((_1450 * _1459) * _1461);
                                    float _1467 = dot(_1464, _1458) / dot(_1464, _1464);
                                    float3 _1482 = float3(float2(0.125) + (float2((dot(_1450, _1458) * _1461) - ((_1459 * _1461) * _1467), _1467) * 0.75), _873);
                                    _1490 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1482.xy, uint(rint(_1482.z)), level(log(2048.0 * (abs(_1454) / powr(_1453, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1490 = float3(1.0);
                                }
                                float3 _1491 = fast::normalize(_1441);
                                float3 _1492 = fast::normalize(_1443);
                                float3 _1493 = fast::normalize(_1444 * _1440);
                                float3 _1494 = fast::normalize(_1447);
                                float _1495 = dot(_1491, _1492);
                                float _1496 = abs(_1495);
                                float _1504 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1496)) * _1496)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1496) * _1496));
                                float _1515 = dot(_1492, _1493);
                                float _1516 = abs(_1515);
                                float _1524 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1516)) * _1516)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1516) * _1516));
                                float _1536 = dot(_1493, _1494);
                                float _1537 = abs(_1536);
                                float _1545 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1537)) * _1537)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1537) * _1537));
                                float _1557 = dot(_1494, _1491);
                                float _1558 = abs(_1557);
                                float _1566 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1558)) * _1558)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1558) * _1558));
                                float3 _1577 = (((cross(_1491, _1492) * ((_1495 > 0.0) ? _1504 : ((0.5 * rsqrt(precise::max(1.0 - (_1495 * _1495), 1.0000000116860974230803549289703e-07))) - _1504))) + (cross(_1492, _1493) * ((_1515 > 0.0) ? _1524 : ((0.5 * rsqrt(precise::max(1.0 - (_1515 * _1515), 1.0000000116860974230803549289703e-07))) - _1524)))) + (cross(_1493, _1494) * ((_1536 > 0.0) ? _1545 : ((0.5 * rsqrt(precise::max(1.0 - (_1536 * _1536), 1.0000000116860974230803549289703e-07))) - _1545)))) + (cross(_1494, _1491) * ((_1557 > 0.0) ? _1566 : ((0.5 * rsqrt(precise::max(1.0 - (_1557 * _1557), 1.0000000116860974230803549289703e-07))) - _1566)));
                                float _1578 = length(_1577);
                                float3x3 _1596 = _1439 * _937;
                                float3 _1597 = _908 * _1596;
                                float3 _1598 = _1442 * _1596;
                                float3 _1600 = _1446 * _1596;
                                float3 _1643;
                                if (_898)
                                {
                                    float3 _1603 = _1598 - _1597;
                                    float3 _1604 = _1600 - _1597;
                                    float3 _1605 = cross(_1603, _1604);
                                    float _1606 = dot(_1605, _1605);
                                    float _1607 = dot(_1605, _1597);
                                    float3 _1611 = ((_1605 * _1607) / float3(_1606)) - _1597;
                                    float _1612 = dot(_1603, _1604);
                                    float _1614 = 1.0 / dot(_1603, _1603);
                                    float3 _1617 = _1604 - ((_1603 * _1612) * _1614);
                                    float _1620 = dot(_1617, _1611) / dot(_1617, _1617);
                                    float3 _1635 = float3(float2(0.125) + (float2((dot(_1603, _1611) * _1614) - ((_1612 * _1614) * _1620), _1620) * 0.75), _873);
                                    _1643 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1635.xy, uint(rint(_1635.z)), level(log(2048.0 * (abs(_1607) / powr(_1606, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1643 = float3(1.0);
                                }
                                float3 _1644 = fast::normalize(_1597);
                                float3 _1645 = fast::normalize(_1598);
                                float3 _1646 = fast::normalize(_1444 * _1596);
                                float3 _1647 = fast::normalize(_1600);
                                float _1648 = dot(_1644, _1645);
                                float _1649 = abs(_1648);
                                float _1657 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1649)) * _1649)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1649) * _1649));
                                float _1668 = dot(_1645, _1646);
                                float _1669 = abs(_1668);
                                float _1677 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1669)) * _1669)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1669) * _1669));
                                float _1689 = dot(_1646, _1647);
                                float _1690 = abs(_1689);
                                float _1698 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1690)) * _1690)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1690) * _1690));
                                float _1710 = dot(_1647, _1644);
                                float _1711 = abs(_1710);
                                float _1719 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1711)) * _1711)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1711) * _1711));
                                float3 _1730 = (((cross(_1644, _1645) * ((_1648 > 0.0) ? _1657 : ((0.5 * rsqrt(precise::max(1.0 - (_1648 * _1648), 1.0000000116860974230803549289703e-07))) - _1657))) + (cross(_1645, _1646) * ((_1668 > 0.0) ? _1677 : ((0.5 * rsqrt(precise::max(1.0 - (_1668 * _1668), 1.0000000116860974230803549289703e-07))) - _1677)))) + (cross(_1646, _1647) * ((_1689 > 0.0) ? _1698 : ((0.5 * rsqrt(precise::max(1.0 - (_1689 * _1689), 1.0000000116860974230803549289703e-07))) - _1698)))) + (cross(_1647, _1644) * ((_1710 > 0.0) ? _1719 : ((0.5 * rsqrt(precise::max(1.0 - (_1710 * _1710), 1.0000000116860974230803549289703e-07))) - _1719)));
                                float _1731 = length(_1730);
                                float _1732 = _1730.z;
                                _1749 = float3(_1578 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_910 ? (-_1577.z) : _1577.z) / _1578) * 0.5) + 0.5, _1578) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1490;
                                _1750 = float3(_1731 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_910 ? (-_1732) : _1732) / _1731) * 0.5) + 0.5, _1731) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1643;
                            }
                            else
                            {
                                float3 _1437;
                                float3 _1438;
                                if (_894 == 2u)
                                {
                                    float3 _960;
                                    float3 _962;
                                    float3 _964;
                                    float3 _1199;
                                    do
                                    {
                                        float3x3 _953 = float3x3(_940, _941, _249);
                                        float3 _954 = _908 * _953;
                                        float3 _956 = (_884 - in.in_var_TEXCOORD3.xyz) * _953;
                                        float3 _958 = (_888 - in.in_var_TEXCOORD3.xyz) * _953;
                                        _960 = (_954 + _958) * 0.5;
                                        _962 = (_956 - _958) * 0.5;
                                        _964 = (_956 - _954) * 0.5;
                                        float3 _965 = _960 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _966 = _962 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _967 = _964 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _969 = dot(cross(_966, _967), _965);
                                        bool _970 = _969 < 9.9999999747524270787835121154785e-07;
                                        if (_911 && _970)
                                        {
                                            _1199 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_896 && _970) && (_969 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1199 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _980 = dot(_966, _966);
                                        float _981 = dot(_967, _967);
                                        float _982 = dot(_966, _967);
                                        float _984 = _980 * _981;
                                        float _1037;
                                        float _1038;
                                        float3 _1039;
                                        float3 _1040;
                                        if ((abs(_982) / sqrt(_984)) > 0.001000000047497451305389404296875)
                                        {
                                            float _997 = _980 + _981;
                                            float _1002 = 2.0 * sqrt(((-_982) * _982) + _984);
                                            float _1005 = 0.5 * sqrt(_997 - _1002);
                                            float _1008 = 0.5 * sqrt(_997 + _1002);
                                            float _1009 = _1005 + _1008;
                                            float _1010 = _1005 - _1008;
                                            float _1011 = _1009 * _1009;
                                            float _1012 = _1010 * _1010;
                                            float3 _1031;
                                            float3 _1032;
                                            if (_980 > _981)
                                            {
                                                float3 _1024 = _966 * _982;
                                                _1031 = _1024 + (_967 * (_1012 - _980));
                                                _1032 = _1024 + (_967 * (_1011 - _980));
                                            }
                                            else
                                            {
                                                float3 _1017 = _967 * _982;
                                                _1031 = _1017 + (_966 * (_1012 - _981));
                                                _1032 = _1017 + (_966 * (_1011 - _981));
                                            }
                                            _1037 = 1.0 / _1012;
                                            _1038 = 1.0 / _1011;
                                            _1039 = fast::normalize(_1031);
                                            _1040 = fast::normalize(_1032);
                                        }
                                        else
                                        {
                                            float _991 = 1.0 / _980;
                                            float _992 = 1.0 / _981;
                                            _1037 = _992;
                                            _1038 = _991;
                                            _1039 = _967 * sqrt(_992);
                                            _1040 = _966 * sqrt(_991);
                                        }
                                        float3 _1041 = cross(_1040, _1039);
                                        float3 _1047;
                                        if (dot(_965, _1041) < 0.0)
                                        {
                                            _1047 = _1041 * (-1.0);
                                        }
                                        else
                                        {
                                            _1047 = _1041;
                                        }
                                        float _1048 = dot(_1047, _965);
                                        float _1050 = dot(_1040, _965) / _1048;
                                        float _1052 = dot(_1039, _965) / _1048;
                                        float _1053 = _1048 * _1048;
                                        float _1054 = _1038 * _1053;
                                        float _1055 = _1037 * _1053;
                                        float _1056 = _1054 * _1055;
                                        float _1058 = 1.0 + (_1050 * _1050);
                                        float _1059 = _1052 * _1052;
                                        float4 _1069 = float4(_1056, ((_1056 * (_1058 + _1059)) - _1054) - _1055, (1.0 - (_1054 * _1058)) - (_1055 * (1.0 + _1059)), 1.0);
                                        float2 _1071 = _1069.yz * float2(0.3333333432674407958984375);
                                        float _1073 = _1071.y;
                                        float _1074 = _1071.x;
                                        float _1075 = -_1073;
                                        float _1077 = (_1075 * _1073) + _1074;
                                        float _1078 = -_1074;
                                        float _1080 = (_1078 * _1073) + _1056;
                                        float _1083 = dot(float2(_1073, _1078), float4(_1069.x, _1071.x, _1071.y, _1069.w).xy);
                                        float _1093 = sqrt(dot(float2(4.0 * _1077, -_1080), float3(_1077, _1080, _1083).zy));
                                        float _1096 = precise::atan2(_1093, -((((-2.0) * _1073) * _1077) + _1080)) * 0.3333333432674407958984375;
                                        float _1099 = 2.0 * sqrt(-_1077);
                                        float _1101 = _1099 * cos(_1096);
                                        float _1104 = _1099 * cos(_1096 + 2.0943334102630615234375);
                                        float _1109 = (((_1101 + _1104) > (2.0 * _1073)) ? _1101 : _1104) - _1073;
                                        float _1110 = -_1056;
                                        float _1112 = 2.0 * _1074;
                                        float _1118 = precise::atan2(_1056 * _1093, -((_1110 * _1080) + (_1112 * _1083))) * 0.3333333432674407958984375;
                                        float _1121 = 2.0 * sqrt(-_1083);
                                        float _1123 = _1121 * cos(_1118);
                                        float _1126 = _1121 * cos(_1118 + 2.0943334102630615234375);
                                        float _1130 = (((_1123 + _1126) < _1112) ? _1123 : _1126) + _1074;
                                        float _1133 = ((-_1109) * _1130) - _1110;
                                        float _1141 = _1110 / _1130;
                                        float _1142 = ((_1074 * _1133) - (_1073 * (_1109 * _1110))) / ((_1075 * _1133) + (_1074 * _1130));
                                        float3 _1143 = float3(_1141, _1142, _1109);
                                        float3 _1158;
                                        if ((_1141 < _1142) && (_1141 < _1109))
                                        {
                                            _1158 = _1143.yxz;
                                        }
                                        else
                                        {
                                            float3 _1156;
                                            if ((_1109 < _1141) && (_1109 < _1142))
                                            {
                                                _1156 = _1143.xzy;
                                            }
                                            else
                                            {
                                                _1156 = _1143;
                                            }
                                            _1158 = _1156;
                                        }
                                        float _1173 = -_1158.y;
                                        float _1175 = sqrt(_1173 / _1158.z);
                                        float _1177 = sqrt(_1173 / _1158.x);
                                        float _1185 = (_1175 * _1177) * rsqrt((1.0 + (_1175 * _1175)) * (1.0 + (_1177 * _1177)));
                                        _1199 = float3(_1185 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1054 * _1050) / (_1054 - _1158.y), (_1055 * _1052) / (_1055 - _1158.y), 1.0) * transpose(float3x3(_1040, _1039, _1047))).z * 0.5) + 0.5, _1185) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1436;
                                    do
                                    {
                                        float3 _1202 = _960 * _937;
                                        float3 _1203 = _962 * _937;
                                        float3 _1204 = _964 * _937;
                                        float _1206 = dot(cross(_1203, _1204), _1202);
                                        bool _1207 = _1206 < 9.9999999747524270787835121154785e-07;
                                        if (_911 && _1207)
                                        {
                                            _1436 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_896 && _1207) && (_1206 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1436 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1217 = dot(_1203, _1203);
                                        float _1218 = dot(_1204, _1204);
                                        float _1219 = dot(_1203, _1204);
                                        float _1221 = _1217 * _1218;
                                        float _1274;
                                        float _1275;
                                        float3 _1276;
                                        float3 _1277;
                                        if ((abs(_1219) / sqrt(_1221)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1234 = _1217 + _1218;
                                            float _1239 = 2.0 * sqrt(((-_1219) * _1219) + _1221);
                                            float _1242 = 0.5 * sqrt(_1234 - _1239);
                                            float _1245 = 0.5 * sqrt(_1234 + _1239);
                                            float _1246 = _1242 + _1245;
                                            float _1247 = _1242 - _1245;
                                            float _1248 = _1246 * _1246;
                                            float _1249 = _1247 * _1247;
                                            float3 _1268;
                                            float3 _1269;
                                            if (_1217 > _1218)
                                            {
                                                float3 _1261 = _1203 * _1219;
                                                _1268 = _1261 + (_1204 * (_1249 - _1217));
                                                _1269 = _1261 + (_1204 * (_1248 - _1217));
                                            }
                                            else
                                            {
                                                float3 _1254 = _1204 * _1219;
                                                _1268 = _1254 + (_1203 * (_1249 - _1218));
                                                _1269 = _1254 + (_1203 * (_1248 - _1218));
                                            }
                                            _1274 = 1.0 / _1249;
                                            _1275 = 1.0 / _1248;
                                            _1276 = fast::normalize(_1268);
                                            _1277 = fast::normalize(_1269);
                                        }
                                        else
                                        {
                                            float _1228 = 1.0 / _1217;
                                            float _1229 = 1.0 / _1218;
                                            _1274 = _1229;
                                            _1275 = _1228;
                                            _1276 = _1204 * sqrt(_1229);
                                            _1277 = _1203 * sqrt(_1228);
                                        }
                                        float3 _1278 = cross(_1277, _1276);
                                        float3 _1284;
                                        if (dot(_1202, _1278) < 0.0)
                                        {
                                            _1284 = _1278 * (-1.0);
                                        }
                                        else
                                        {
                                            _1284 = _1278;
                                        }
                                        float _1285 = dot(_1284, _1202);
                                        float _1287 = dot(_1277, _1202) / _1285;
                                        float _1289 = dot(_1276, _1202) / _1285;
                                        float _1290 = _1285 * _1285;
                                        float _1291 = _1275 * _1290;
                                        float _1292 = _1274 * _1290;
                                        float _1293 = _1291 * _1292;
                                        float _1295 = 1.0 + (_1287 * _1287);
                                        float _1296 = _1289 * _1289;
                                        float4 _1306 = float4(_1293, ((_1293 * (_1295 + _1296)) - _1291) - _1292, (1.0 - (_1291 * _1295)) - (_1292 * (1.0 + _1296)), 1.0);
                                        float2 _1308 = _1306.yz * float2(0.3333333432674407958984375);
                                        float _1310 = _1308.y;
                                        float _1311 = _1308.x;
                                        float _1312 = -_1310;
                                        float _1314 = (_1312 * _1310) + _1311;
                                        float _1315 = -_1311;
                                        float _1317 = (_1315 * _1310) + _1293;
                                        float _1320 = dot(float2(_1310, _1315), float4(_1306.x, _1308.x, _1308.y, _1306.w).xy);
                                        float _1330 = sqrt(dot(float2(4.0 * _1314, -_1317), float3(_1314, _1317, _1320).zy));
                                        float _1333 = precise::atan2(_1330, -((((-2.0) * _1310) * _1314) + _1317)) * 0.3333333432674407958984375;
                                        float _1336 = 2.0 * sqrt(-_1314);
                                        float _1338 = _1336 * cos(_1333);
                                        float _1341 = _1336 * cos(_1333 + 2.0943334102630615234375);
                                        float _1346 = (((_1338 + _1341) > (2.0 * _1310)) ? _1338 : _1341) - _1310;
                                        float _1347 = -_1293;
                                        float _1349 = 2.0 * _1311;
                                        float _1355 = precise::atan2(_1293 * _1330, -((_1347 * _1317) + (_1349 * _1320))) * 0.3333333432674407958984375;
                                        float _1358 = 2.0 * sqrt(-_1320);
                                        float _1360 = _1358 * cos(_1355);
                                        float _1363 = _1358 * cos(_1355 + 2.0943334102630615234375);
                                        float _1367 = (((_1360 + _1363) < _1349) ? _1360 : _1363) + _1311;
                                        float _1370 = ((-_1346) * _1367) - _1347;
                                        float _1378 = _1347 / _1367;
                                        float _1379 = ((_1311 * _1370) - (_1310 * (_1346 * _1347))) / ((_1312 * _1370) + (_1311 * _1367));
                                        float3 _1380 = float3(_1378, _1379, _1346);
                                        float3 _1395;
                                        if ((_1378 < _1379) && (_1378 < _1346))
                                        {
                                            _1395 = _1380.yxz;
                                        }
                                        else
                                        {
                                            float3 _1393;
                                            if ((_1346 < _1378) && (_1346 < _1379))
                                            {
                                                _1393 = _1380.xzy;
                                            }
                                            else
                                            {
                                                _1393 = _1380;
                                            }
                                            _1395 = _1393;
                                        }
                                        float _1410 = -_1395.y;
                                        float _1412 = sqrt(_1410 / _1395.z);
                                        float _1414 = sqrt(_1410 / _1395.x);
                                        float _1422 = (_1412 * _1414) * rsqrt((1.0 + (_1412 * _1412)) * (1.0 + (_1414 * _1414)));
                                        _1436 = float3(_1422 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1291 * _1287) / (_1291 - _1395.y), (_1292 * _1289) / (_1292 - _1395.y), 1.0) * transpose(float3x3(_1277, _1276, _1284))).z * 0.5) + 0.5, _1422) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1437 = _1199;
                                    _1438 = _1436;
                                }
                                else
                                {
                                    _1437 = float3(0.0);
                                    _1438 = float3(0.0);
                                }
                                _1749 = _1437;
                                _1750 = _1438;
                            }
                            _1759 = _1749;
                            _1760 = _1750 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_654].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _249), 0.0, 1.0)) * _930.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _930.y));
                            break;
                        } while(false);
                        _1761 = _1759;
                        _1762 = _1760;
                    }
                    else
                    {
                        float3 _823 = fast::normalize(_278 + _678);
                        float3 _826 = float3(_817);
                        float3 _827 = float3(fast::clamp(dot(_278, _823), 0.0, 1.0));
                        float3 _831 = _297 + (((_827 * 2.0) * _827) * _283);
                        float _832 = _831.x;
                        float3 _833 = float3(1.0) - _826;
                        float _834 = _833.x;
                        float3 _845;
                        _845.x = (_826 * ((mix(1.0, _832, (((_834 * _834) * _834) * _834) * _834) * mix(1.0, _832, _315)) * _296)).x;
                        float _847 = fast::clamp(dot(_249, _823), 0.0, 1.0);
                        float _851 = (((_847 * _324) - _847) * _847) + 1.0;
                        _1761 = _845;
                        _1762 = (mix(PER_MATERIAL.MatSpecColor.xyz, _353, float3(powr(1.0 - fast::clamp(dot(_678, _823), 0.0, 1.0), 5.0))) * ((_324 / (_851 * _851)) * (0.5 / ((_817 * _338) + (_290 * sqrt(((((-_817) * _324) + _817) * _817) + _324)))))) * _817;
                    }
                    _1768 = _610 + (_1762 * _810);
                    _1769 = _612 + (_810 * _1761.x);
                }
                else
                {
                    _1768 = _610;
                    _1769 = _612;
                }
                _611 = _1768;
                _613 = _1769;
            }
            else
            {
                _611 = _610;
                _613 = _612;
            }
            _608 = _607;
            _615 = _614;
            int _1772;
            uint _1774;
            uint _1775;
            int _1771 = _616;
            for (;;)
            {
                if (_615 < 8u)
                {
                    _1772 = int(spvFindLSB(_608 & uint((_1771 < 31) ? (~((1 << ((_1771 + 1) & 31)) - 1)) : 0)));
                    if (_1772 >= 0)
                    {
                        _617 = _1772;
                        break;
                    }
                    _1775 = _615 + 1u;
                    _1774 = Fwd_TileLightMask._m0[_1775 + _380];
                    _1771 = _1772;
                    _608 = _1774;
                    _615 = _1775;
                    continue;
                }
                else
                {
                    _617 = _1771;
                    break;
                }
            }
            _607 = _608;
            _610 = _611;
            _612 = _613;
            _614 = _615;
            _616 = _617;
            continue;
        }
        float3 _628 = ((_612 * ((PER_MATERIAL.MatDifColor.xyz * _242.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _610) + _200;
        float4 _629 = float4(_628.x, _628.y, _628.z, float4(0.0).w);
        _629.w = fast::clamp(powr(((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
        _1794 = float4(_629.x, _629.y, _629.z, _629.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1794;
    return out;
}

