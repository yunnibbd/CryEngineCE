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
    float4 in_var_COLOR0 [[user(locn5)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> detailTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(6)]], texture2d<float> LTCTex_1 [[texture(7)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(8)]], texture2d_array<float> Fwd_SpotTexArray [[texture(9)]], texture2d<float> Fwd_RandomRotations [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1808;
    do
    {
        float3 _176 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _178 = dot(_176, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _202;
        if (_178)
        {
            float4 _187 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _188 = _187.xyz;
            _202 = _176 * precise::max((_188 * powr(precise::max(dot(_188, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _187.w, float3(0.0)).xyz;
        }
        else
        {
            _202 = _176;
        }
        if (_178 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1808 = float4(_202.x, _202.y, _202.z, float4(0.0).w);
            break;
        }
        float4 _221 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _222 = float3(_221.y, _221.x, _159.z);
        float2 _223 = _221.yx;
        _222.z = sqrt(fast::clamp(1.0 + dot(_223, -_223), 0.0, 1.0));
        float4 _236 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _238 = PER_MATERIAL.MatSpecColor.w * _236.x;
        float4 _244 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _250 = (PER_MATERIAL.MatDifColor.xyz * _244.xyz) * in.in_var_COLOR0.xyz;
        float4 _265 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _270 = ((_265.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _273 = _222.xy + _270.xy;
        float _277 = _238 + (_238 * _270.w);
        float3 _283 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_273.x, _273.y, _222.z));
        float2 _288 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _293 = _288 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _296 = int(_293.x);
        int _297 = int(_293.y);
        int3 _299 = int4(_296, _297, 0, 0).xyz;
        float3 _310 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_299.xy), uint(_299.z), 0).x);
        float3 _312 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _314 = fast::clamp(dot(_283, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _316 = 1.0 - precise::min(_277, 1.0);
        float _317 = _316 * _316;
        float3 _319 = fast::normalize(_312 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _323 = abs(dot(_283, _312));
        float _324 = _323 + 9.9999997473787516355514526367188e-06;
        float3 _325 = float3(_314);
        float3 _327 = float3(fast::clamp(dot(_312, _319), 0.0, 1.0));
        float _330 = mix(1.0, 0.662251651287078857421875, _317);
        float3 _331 = float3(0.5 * _317);
        float3 _335 = _331 + (((_327 * 2.0) * _327) * _317);
        float _336 = _335.x;
        float3 _337 = float3(1.0) - _325;
        float _338 = _337.x;
        float3 _344 = float3(1.0) - precise::max(float3(_324), float3(0.100000001490116119384765625));
        float _345 = _344.x;
        float _349 = (((_345 * _345) * _345) * _345) * _345;
        float _355 = 1.0 - _277;
        float _356 = _355 * _355;
        float _357 = precise::max(_356, 0.001000000047497451305389404296875);
        float _358 = _357 * _357;
        float _360 = fast::clamp(dot(_283, _319), 0.0, 1.0);
        float _364 = (((_360 * _358) - _360) * _360) + 1.0;
        float _372 = sqrt((((((-9.9999997473787516355514526367188e-06) - _323) * _358) + _324) * _324) + _358);
        float3 _387 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _401 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _403 = _401.x;
        uint _414 = ((uint(_288.y * float(_401.y)) * _403) + uint(_288.x * float(_403))) * 8u;
        float3 _415 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _416 = -_415;
        float _418 = 6.0 - (_277 * 6.0);
        float _420 = fast::clamp(dot(_416, _283), 0.0, 1.0);
        float4 _424 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_420, _277), level(0.0));
        float3 _427 = mix(_424.xxx, _424.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _430 = Fwd_RandomRotations.read(uint2(uint2(_293)), 0u);
        float _431 = _430.w;
        float _433 = fast::clamp(1.0 - _431, 0.0, 1.0);
        float _436 = fast::clamp(1.0 - (_431 * 1.5), 0.0, 1.0);
        float _437 = _433 * _433;
        float _439 = precise::max(_436 * _436, 0.300000011920928955078125);
        float _444 = fast::clamp((powr(_420 + _439, _277) - 1.0) + _439, 0.0, 1.0);
        float3 _448;
        float3 _451;
        _448 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _387, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _319), 0.0, 1.0), 5.0))) * ((_358 / (_364 * _364)) * (0.5 / ((_314 * _372) + (_324 * sqrt(((((-_314) * _358) + _314) * _314) + _358)))))) * _314) * _310;
        _451 = _310 * (_325 * ((mix(1.0, _336, (((_338 * _338) * _338) * _338) * _338) * mix(1.0, _336, _349)) * _330)).x;
        float3 _449;
        float3 _452;
        float _454;
        int _456;
        uint _458;
        uint _460;
        int _463;
        float _453 = 0.0;
        int _455 = -1;
        uint _457 = Fwd_TileLightMask._m0[_414];
        uint _459 = 0u;
        for (;;)
        {
            _463 = _455;
            _458 = _457;
            _460 = _459;
            int _464;
            uint _466;
            uint _467;
            for (;;)
            {
                if (_460 < 8u)
                {
                    _464 = int(spvFindLSB(_458 & uint((_463 < 31) ? (~((1 << ((_463 + 1) & 31)) - 1)) : 0)));
                    if (_464 >= 0)
                    {
                        _456 = _464;
                        break;
                    }
                    _467 = _460 + 1u;
                    _466 = Fwd_TileLightMask._m0[_467 + _414];
                    _463 = _464;
                    _458 = _466;
                    _460 = _467;
                    continue;
                }
                else
                {
                    _456 = _463;
                    break;
                }
            }
            uint _488 = uint(_456) + (_460 * 32u);
            int _491 = int(Fwd_TiledLightsShadeInfo._m0[_488].lightType);
            if ((_456 < 0) || (_491 > 4))
            {
                break;
            }
            if (((_491 == 1) && (_453 < 1.0)) && true)
            {
                float3 _514 = Fwd_TiledLightsShadeInfo._m0[_488].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _518 = dot(Fwd_TiledLightsShadeInfo._m0[_488].projectorMatrix[0u].xyz, _514);
                float _522 = dot(Fwd_TiledLightsShadeInfo._m0[_488].projectorMatrix[1u].xyz, _514);
                float _526 = dot(Fwd_TiledLightsShadeInfo._m0[_488].projectorMatrix[2u].xyz, _514);
                float3 _527 = float3(_518, _522, _526);
                float3 _638;
                float3 _639;
                float _640;
                if (((abs(_518) < 1.0) && (abs(_522) < 1.0)) && (abs(_526) < 1.0))
                {
                    float3 _538 = _527 * _527;
                    float3 _539 = _538.yzx;
                    float3 _540 = _538.zxy;
                    float3 _553 = (_527 * sqrt((float3(1.0) - ((_539 + _540) * 0.5)) + ((_539 * _540) * 0.3333333432674407958984375))) * 1.0;
                    float _559 = fast::clamp(fast::clamp(1.0 + dot(_553, -_553), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_488].attenuationParams)[1], 0.0, 1.0);
                    float _575 = (1.0 - _453) * (((_559 * _559) * (3.0 - (2.0 * _559))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_488].attenuationParams)[0]);
                    float _577 = float(Fwd_TiledLightsShadeInfo._m0[_488].resIndex & 65535u);
                    float4 _581 = float4(_283, _577);
                    float3 _591 = Fwd_TiledLightsShadeInfo._m0[_488].color.xyz * _575;
                    float3 _602 = fast::normalize(reflect(_415, _283));
                    float3 _608 = select((_514 + Fwd_TiledLightsShadeInfo._m0[_488].shadowMatrix[0u].xyz) / _602, (_514 + Fwd_TiledLightsShadeInfo._m0[_488].shadowMatrix[1u].xyz) / _602, _602 > float3(0.0));
                    float4 _621 = float4((-_514) + (_602 * precise::min(precise::min(_608.x, _608.y), _608.z)), _577);
                    _638 = _448 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _621.xyz, uint(rint(_621.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_488].resIndex >> 24u) & 255u), _418))).xyz) * _427).xyz * _591) * _444) * Fwd_TiledLightsShadeInfo._m0[_488].color.w);
                    _639 = _451 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _581.xyz, uint(rint(_581.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_488].resIndex >> 16u) & 255u))).xyz).xyz * _591) * _437);
                    _640 = _453 + _575;
                }
                else
                {
                    _638 = _448;
                    _639 = _451;
                    _640 = _453;
                }
                _449 = _638;
                _452 = _639;
                _454 = _640;
            }
            else
            {
                _449 = _448;
                _452 = _451;
                _454 = _453;
            }
            _448 = _449;
            _451 = _452;
            _453 = _454;
            _455 = _456;
            _457 = _458;
            _459 = _460;
            continue;
        }
        float3 _644;
        float3 _646;
        _644 = _448;
        _646 = _451;
        uint _642;
        float3 _645;
        float3 _647;
        uint _649;
        int _651;
        uint _641 = _458;
        uint _648 = _460;
        int _650 = _456;
        for (;;)
        {
            if (_650 < 0)
            {
                break;
            }
            uint _668 = uint(_650) + (_648 * 32u);
            int _671 = int(Fwd_TiledLightsShadeInfo._m0[_668].lightType);
            float3 _682 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _683 = Fwd_TiledLightsShadeInfo._m0[_668].posRad.xyz - _682;
            float _686 = length(_683);
            if ((true && (_671 > 4)) && (_686 < Fwd_TiledLightsShadeInfo._m0[_668].posRad.w))
            {
                float3 _692 = fast::normalize(_683);
                float _701 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_668].posRad.w - _686) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_668].posRad.w), 0.0, 1.0);
                float _705 = 1.0 + (precise::max(_686 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_668].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_668].attenuationParams)[0]);
                float _708 = (_701 * _701) / (_705 * _705);
                float3 _709 = Fwd_TiledLightsShadeInfo._m0[_668].color.xyz * _708;
                float3 _806;
                bool _807;
                bool _808;
                if (_671 == 6)
                {
                    float3 _803;
                    bool _804;
                    bool _805;
                    if (_708 > 0.0)
                    {
                        float4 _767 = float4(_682, 1.0) * Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix;
                        float _768 = _767.w;
                        float2 _771 = _767.xy / float2(_768);
                        float _773 = _771.x;
                        float _774 = _771.y;
                        bool _780 = ((_768 < 0.0) || (precise::min(_773, _774) < 0.0)) || (precise::max(_773, _774) > 1.0);
                        float3 _797;
                        if (_780)
                        {
                            _797 = _709;
                        }
                        else
                        {
                            float3 _791 = float3(_773, _774, float(Fwd_TiledLightsShadeInfo._m0[_668].resIndex & 65535u));
                            _797 = _709 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _791.xy, uint(rint(_791.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_668].resIndex >> 16u) & 255u))).xxx;
                        }
                        _803 = _797;
                        _804 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_668].shadowParams)[0] > 0.0) ? true : false;
                        _805 = _780 ? true : false;
                    }
                    else
                    {
                        _803 = _709;
                        _804 = false;
                        _805 = false;
                    }
                    _806 = _803;
                    _807 = _804;
                    _808 = _805;
                }
                else
                {
                    bool _714 = _671 == 7;
                    bool _756;
                    if (_714)
                    {
                        float3 _717 = abs(_683);
                        float _718 = _717.x;
                        float _719 = _717.y;
                        float _721 = _717.z;
                        _756 = Fwd_TiledLightsShadeInfo._m0[_668].resIndex != uint((((int(_718 > _719) * int(_718 > _721)) * int(_683.x == _718)) + ((int(_718 <= _719) * int(_719 > _721)) * (2 + int(_683.y == _719)))) + ((int(_718 <= _721) * int(_719 <= _721)) * (4 + int(_683.z == _721))));
                    }
                    else
                    {
                        _756 = false;
                    }
                    _806 = _709;
                    _807 = _714 ? true : false;
                    _808 = _756;
                }
                float3 _1782;
                float3 _1783;
                if (!_808)
                {
                    float _823;
                    if (_807)
                    {
                        uint3 _818 = uint3(int3(_296, _297, int(Fwd_TiledLightsShadeInfo._m0[_668].shadowMaskIndex)));
                        _823 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_818.xy), uint(_818.z), 0u)).x;
                    }
                    else
                    {
                        _823 = 1.0;
                    }
                    float3 _824 = _806 * _823;
                    float _831 = fast::clamp(dot(_283, _692), 0.0, 1.0);
                    float3 _1775;
                    float3 _1776;
                    if (_671 == 8)
                    {
                        float _887 = float(Fwd_TiledLightsShadeInfo._m0[_668].resIndex & 65535u);
                        float3 _1773;
                        float3 _1774;
                        do
                        {
                            float3 _894 = float3(Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[0].z);
                            float3 _898 = float3(Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[1].z);
                            float3 _902 = float3(Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[2].z);
                            float3 _906 = float3(Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[3].z);
                            uint _908 = uint(Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[0].w);
                            bool _910 = Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[1].w != 0.0;
                            bool _912 = Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[2].w != 0.0;
                            float3 _922 = _894 - in.in_var_TEXCOORD3.xyz;
                            bool _924 = dot(_922, cross(_898 - _894, _906 - _894)) < 0.0;
                            bool _925 = !_910;
                            if (_924 && _925)
                            {
                                _1773 = float3(0.0);
                                _1774 = float3(0.0);
                                break;
                            }
                            float _931 = fast::clamp(dot(_283, _416), 0.0, 1.0);
                            float2 _936 = (float2(precise::max(_356, 0.0199999995529651641845703125), sqrt(1.0 - _931)) * 0.984375) + float2(0.0078125);
                            float4 _940 = LTCTex_1.sample(SampStateTrilinearClamp, _936, level(0.0));
                            float4 _944 = LTCTex_2.sample(SampStateTrilinearClamp, _936, level(0.0));
                            float3x3 _951 = float3x3(float3(_940.x, 0.0, _940.z), float3(0.0, 1.0, 0.0), float3(_940.y, 0.0, _940.w));
                            float3 _954 = fast::normalize(_416 - (_283 * _931));
                            float3 _955 = cross(_283, _954);
                            float3 _1763;
                            float3 _1764;
                            if (_908 == 1u)
                            {
                                float3x3 _1453 = float3x3(_954, _955, _283);
                                float3x3 _1454 = _1453 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1455 = _922 * _1454;
                                float3 _1456 = _898 - in.in_var_TEXCOORD3.xyz;
                                float3 _1457 = _1456 * _1454;
                                float3 _1458 = _902 - in.in_var_TEXCOORD3.xyz;
                                float3 _1460 = _906 - in.in_var_TEXCOORD3.xyz;
                                float3 _1461 = _1460 * _1454;
                                float3 _1504;
                                if (_912)
                                {
                                    float3 _1464 = _1457 - _1455;
                                    float3 _1465 = _1461 - _1455;
                                    float3 _1466 = cross(_1464, _1465);
                                    float _1467 = dot(_1466, _1466);
                                    float _1468 = dot(_1466, _1455);
                                    float3 _1472 = ((_1466 * _1468) / float3(_1467)) - _1455;
                                    float _1473 = dot(_1464, _1465);
                                    float _1475 = 1.0 / dot(_1464, _1464);
                                    float3 _1478 = _1465 - ((_1464 * _1473) * _1475);
                                    float _1481 = dot(_1478, _1472) / dot(_1478, _1478);
                                    float3 _1496 = float3(float2(0.125) + (float2((dot(_1464, _1472) * _1475) - ((_1473 * _1475) * _1481), _1481) * 0.75), _887);
                                    _1504 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1496.xy, uint(rint(_1496.z)), level(log(2048.0 * (abs(_1468) / powr(_1467, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1504 = float3(1.0);
                                }
                                float3 _1505 = fast::normalize(_1455);
                                float3 _1506 = fast::normalize(_1457);
                                float3 _1507 = fast::normalize(_1458 * _1454);
                                float3 _1508 = fast::normalize(_1461);
                                float _1509 = dot(_1505, _1506);
                                float _1510 = abs(_1509);
                                float _1518 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1510)) * _1510)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1510) * _1510));
                                float _1529 = dot(_1506, _1507);
                                float _1530 = abs(_1529);
                                float _1538 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1530)) * _1530)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1530) * _1530));
                                float _1550 = dot(_1507, _1508);
                                float _1551 = abs(_1550);
                                float _1559 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1551)) * _1551)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1551) * _1551));
                                float _1571 = dot(_1508, _1505);
                                float _1572 = abs(_1571);
                                float _1580 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1572)) * _1572)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1572) * _1572));
                                float3 _1591 = (((cross(_1505, _1506) * ((_1509 > 0.0) ? _1518 : ((0.5 * rsqrt(precise::max(1.0 - (_1509 * _1509), 1.0000000116860974230803549289703e-07))) - _1518))) + (cross(_1506, _1507) * ((_1529 > 0.0) ? _1538 : ((0.5 * rsqrt(precise::max(1.0 - (_1529 * _1529), 1.0000000116860974230803549289703e-07))) - _1538)))) + (cross(_1507, _1508) * ((_1550 > 0.0) ? _1559 : ((0.5 * rsqrt(precise::max(1.0 - (_1550 * _1550), 1.0000000116860974230803549289703e-07))) - _1559)))) + (cross(_1508, _1505) * ((_1571 > 0.0) ? _1580 : ((0.5 * rsqrt(precise::max(1.0 - (_1571 * _1571), 1.0000000116860974230803549289703e-07))) - _1580)));
                                float _1592 = length(_1591);
                                float _1593 = _1591.z;
                                float3x3 _1610 = _1453 * _951;
                                float3 _1611 = _922 * _1610;
                                float3 _1612 = _1456 * _1610;
                                float3 _1614 = _1460 * _1610;
                                float3 _1657;
                                if (_912)
                                {
                                    float3 _1617 = _1612 - _1611;
                                    float3 _1618 = _1614 - _1611;
                                    float3 _1619 = cross(_1617, _1618);
                                    float _1620 = dot(_1619, _1619);
                                    float _1621 = dot(_1619, _1611);
                                    float3 _1625 = ((_1619 * _1621) / float3(_1620)) - _1611;
                                    float _1626 = dot(_1617, _1618);
                                    float _1628 = 1.0 / dot(_1617, _1617);
                                    float3 _1631 = _1618 - ((_1617 * _1626) * _1628);
                                    float _1634 = dot(_1631, _1625) / dot(_1631, _1631);
                                    float3 _1649 = float3(float2(0.125) + (float2((dot(_1617, _1625) * _1628) - ((_1626 * _1628) * _1634), _1634) * 0.75), _887);
                                    _1657 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1649.xy, uint(rint(_1649.z)), level(log(2048.0 * (abs(_1621) / powr(_1620, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1657 = float3(1.0);
                                }
                                float3 _1658 = fast::normalize(_1611);
                                float3 _1659 = fast::normalize(_1612);
                                float3 _1660 = fast::normalize(_1458 * _1610);
                                float3 _1661 = fast::normalize(_1614);
                                float _1662 = dot(_1658, _1659);
                                float _1663 = abs(_1662);
                                float _1671 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1663)) * _1663)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1663) * _1663));
                                float _1682 = dot(_1659, _1660);
                                float _1683 = abs(_1682);
                                float _1691 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1683)) * _1683)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1683) * _1683));
                                float _1703 = dot(_1660, _1661);
                                float _1704 = abs(_1703);
                                float _1712 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1704)) * _1704)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1704) * _1704));
                                float _1724 = dot(_1661, _1658);
                                float _1725 = abs(_1724);
                                float _1733 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1725)) * _1725)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1725) * _1725));
                                float3 _1744 = (((cross(_1658, _1659) * ((_1662 > 0.0) ? _1671 : ((0.5 * rsqrt(precise::max(1.0 - (_1662 * _1662), 1.0000000116860974230803549289703e-07))) - _1671))) + (cross(_1659, _1660) * ((_1682 > 0.0) ? _1691 : ((0.5 * rsqrt(precise::max(1.0 - (_1682 * _1682), 1.0000000116860974230803549289703e-07))) - _1691)))) + (cross(_1660, _1661) * ((_1703 > 0.0) ? _1712 : ((0.5 * rsqrt(precise::max(1.0 - (_1703 * _1703), 1.0000000116860974230803549289703e-07))) - _1712)))) + (cross(_1661, _1658) * ((_1724 > 0.0) ? _1733 : ((0.5 * rsqrt(precise::max(1.0 - (_1724 * _1724), 1.0000000116860974230803549289703e-07))) - _1733)));
                                float _1745 = length(_1744);
                                float _1746 = _1744.z;
                                _1763 = float3(_1592 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_924 ? (-_1593) : _1593) / _1592) * 0.5) + 0.5, _1592) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1504;
                                _1764 = float3(_1745 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_924 ? (-_1746) : _1746) / _1745) * 0.5) + 0.5, _1745) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1657;
                            }
                            else
                            {
                                float3 _1451;
                                float3 _1452;
                                if (_908 == 2u)
                                {
                                    float3 _974;
                                    float3 _976;
                                    float3 _978;
                                    float3 _1213;
                                    do
                                    {
                                        float3x3 _967 = float3x3(_954, _955, _283);
                                        float3 _968 = _922 * _967;
                                        float3 _970 = (_898 - in.in_var_TEXCOORD3.xyz) * _967;
                                        float3 _972 = (_902 - in.in_var_TEXCOORD3.xyz) * _967;
                                        _974 = (_968 + _972) * 0.5;
                                        _976 = (_970 - _972) * 0.5;
                                        _978 = (_970 - _968) * 0.5;
                                        float3 _979 = _974 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _980 = _976 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _981 = _978 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _983 = dot(cross(_980, _981), _979);
                                        bool _984 = _983 < 9.9999999747524270787835121154785e-07;
                                        if (_925 && _984)
                                        {
                                            _1213 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_910 && _984) && (_983 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1213 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _994 = dot(_980, _980);
                                        float _995 = dot(_981, _981);
                                        float _996 = dot(_980, _981);
                                        float _998 = _994 * _995;
                                        float _1051;
                                        float _1052;
                                        float3 _1053;
                                        float3 _1054;
                                        if ((abs(_996) / sqrt(_998)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1011 = _994 + _995;
                                            float _1016 = 2.0 * sqrt(((-_996) * _996) + _998);
                                            float _1019 = 0.5 * sqrt(_1011 - _1016);
                                            float _1022 = 0.5 * sqrt(_1011 + _1016);
                                            float _1023 = _1019 + _1022;
                                            float _1024 = _1019 - _1022;
                                            float _1025 = _1023 * _1023;
                                            float _1026 = _1024 * _1024;
                                            float3 _1045;
                                            float3 _1046;
                                            if (_994 > _995)
                                            {
                                                float3 _1038 = _980 * _996;
                                                _1045 = _1038 + (_981 * (_1026 - _994));
                                                _1046 = _1038 + (_981 * (_1025 - _994));
                                            }
                                            else
                                            {
                                                float3 _1031 = _981 * _996;
                                                _1045 = _1031 + (_980 * (_1026 - _995));
                                                _1046 = _1031 + (_980 * (_1025 - _995));
                                            }
                                            _1051 = 1.0 / _1026;
                                            _1052 = 1.0 / _1025;
                                            _1053 = fast::normalize(_1045);
                                            _1054 = fast::normalize(_1046);
                                        }
                                        else
                                        {
                                            float _1005 = 1.0 / _994;
                                            float _1006 = 1.0 / _995;
                                            _1051 = _1006;
                                            _1052 = _1005;
                                            _1053 = _981 * sqrt(_1006);
                                            _1054 = _980 * sqrt(_1005);
                                        }
                                        float3 _1055 = cross(_1054, _1053);
                                        float3 _1061;
                                        if (dot(_979, _1055) < 0.0)
                                        {
                                            _1061 = _1055 * (-1.0);
                                        }
                                        else
                                        {
                                            _1061 = _1055;
                                        }
                                        float _1062 = dot(_1061, _979);
                                        float _1064 = dot(_1054, _979) / _1062;
                                        float _1066 = dot(_1053, _979) / _1062;
                                        float _1067 = _1062 * _1062;
                                        float _1068 = _1052 * _1067;
                                        float _1069 = _1051 * _1067;
                                        float _1070 = _1068 * _1069;
                                        float _1072 = 1.0 + (_1064 * _1064);
                                        float _1073 = _1066 * _1066;
                                        float4 _1083 = float4(_1070, ((_1070 * (_1072 + _1073)) - _1068) - _1069, (1.0 - (_1068 * _1072)) - (_1069 * (1.0 + _1073)), 1.0);
                                        float2 _1085 = _1083.yz * float2(0.3333333432674407958984375);
                                        float _1087 = _1085.y;
                                        float _1088 = _1085.x;
                                        float _1089 = -_1087;
                                        float _1091 = (_1089 * _1087) + _1088;
                                        float _1092 = -_1088;
                                        float _1094 = (_1092 * _1087) + _1070;
                                        float _1097 = dot(float2(_1087, _1092), float4(_1083.x, _1085.x, _1085.y, _1083.w).xy);
                                        float _1107 = sqrt(dot(float2(4.0 * _1091, -_1094), float3(_1091, _1094, _1097).zy));
                                        float _1110 = precise::atan2(_1107, -((((-2.0) * _1087) * _1091) + _1094)) * 0.3333333432674407958984375;
                                        float _1113 = 2.0 * sqrt(-_1091);
                                        float _1115 = _1113 * cos(_1110);
                                        float _1118 = _1113 * cos(_1110 + 2.0943334102630615234375);
                                        float _1123 = (((_1115 + _1118) > (2.0 * _1087)) ? _1115 : _1118) - _1087;
                                        float _1124 = -_1070;
                                        float _1126 = 2.0 * _1088;
                                        float _1132 = precise::atan2(_1070 * _1107, -((_1124 * _1094) + (_1126 * _1097))) * 0.3333333432674407958984375;
                                        float _1135 = 2.0 * sqrt(-_1097);
                                        float _1137 = _1135 * cos(_1132);
                                        float _1140 = _1135 * cos(_1132 + 2.0943334102630615234375);
                                        float _1144 = (((_1137 + _1140) < _1126) ? _1137 : _1140) + _1088;
                                        float _1147 = ((-_1123) * _1144) - _1124;
                                        float _1155 = _1124 / _1144;
                                        float _1156 = ((_1088 * _1147) - (_1087 * (_1123 * _1124))) / ((_1089 * _1147) + (_1088 * _1144));
                                        float3 _1157 = float3(_1155, _1156, _1123);
                                        float3 _1172;
                                        if ((_1155 < _1156) && (_1155 < _1123))
                                        {
                                            _1172 = _1157.yxz;
                                        }
                                        else
                                        {
                                            float3 _1170;
                                            if ((_1123 < _1155) && (_1123 < _1156))
                                            {
                                                _1170 = _1157.xzy;
                                            }
                                            else
                                            {
                                                _1170 = _1157;
                                            }
                                            _1172 = _1170;
                                        }
                                        float _1187 = -_1172.y;
                                        float _1189 = sqrt(_1187 / _1172.z);
                                        float _1191 = sqrt(_1187 / _1172.x);
                                        float _1199 = (_1189 * _1191) * rsqrt((1.0 + (_1189 * _1189)) * (1.0 + (_1191 * _1191)));
                                        _1213 = float3(_1199 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1068 * _1064) / (_1068 - _1172.y), (_1069 * _1066) / (_1069 - _1172.y), 1.0) * transpose(float3x3(_1054, _1053, _1061))).z * 0.5) + 0.5, _1199) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1450;
                                    do
                                    {
                                        float3 _1216 = _974 * _951;
                                        float3 _1217 = _976 * _951;
                                        float3 _1218 = _978 * _951;
                                        float _1220 = dot(cross(_1217, _1218), _1216);
                                        bool _1221 = _1220 < 9.9999999747524270787835121154785e-07;
                                        if (_925 && _1221)
                                        {
                                            _1450 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_910 && _1221) && (_1220 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1450 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1231 = dot(_1217, _1217);
                                        float _1232 = dot(_1218, _1218);
                                        float _1233 = dot(_1217, _1218);
                                        float _1235 = _1231 * _1232;
                                        float _1288;
                                        float _1289;
                                        float3 _1290;
                                        float3 _1291;
                                        if ((abs(_1233) / sqrt(_1235)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1248 = _1231 + _1232;
                                            float _1253 = 2.0 * sqrt(((-_1233) * _1233) + _1235);
                                            float _1256 = 0.5 * sqrt(_1248 - _1253);
                                            float _1259 = 0.5 * sqrt(_1248 + _1253);
                                            float _1260 = _1256 + _1259;
                                            float _1261 = _1256 - _1259;
                                            float _1262 = _1260 * _1260;
                                            float _1263 = _1261 * _1261;
                                            float3 _1282;
                                            float3 _1283;
                                            if (_1231 > _1232)
                                            {
                                                float3 _1275 = _1217 * _1233;
                                                _1282 = _1275 + (_1218 * (_1263 - _1231));
                                                _1283 = _1275 + (_1218 * (_1262 - _1231));
                                            }
                                            else
                                            {
                                                float3 _1268 = _1218 * _1233;
                                                _1282 = _1268 + (_1217 * (_1263 - _1232));
                                                _1283 = _1268 + (_1217 * (_1262 - _1232));
                                            }
                                            _1288 = 1.0 / _1263;
                                            _1289 = 1.0 / _1262;
                                            _1290 = fast::normalize(_1282);
                                            _1291 = fast::normalize(_1283);
                                        }
                                        else
                                        {
                                            float _1242 = 1.0 / _1231;
                                            float _1243 = 1.0 / _1232;
                                            _1288 = _1243;
                                            _1289 = _1242;
                                            _1290 = _1218 * sqrt(_1243);
                                            _1291 = _1217 * sqrt(_1242);
                                        }
                                        float3 _1292 = cross(_1291, _1290);
                                        float3 _1298;
                                        if (dot(_1216, _1292) < 0.0)
                                        {
                                            _1298 = _1292 * (-1.0);
                                        }
                                        else
                                        {
                                            _1298 = _1292;
                                        }
                                        float _1299 = dot(_1298, _1216);
                                        float _1301 = dot(_1291, _1216) / _1299;
                                        float _1303 = dot(_1290, _1216) / _1299;
                                        float _1304 = _1299 * _1299;
                                        float _1305 = _1289 * _1304;
                                        float _1306 = _1288 * _1304;
                                        float _1307 = _1305 * _1306;
                                        float _1309 = 1.0 + (_1301 * _1301);
                                        float _1310 = _1303 * _1303;
                                        float4 _1320 = float4(_1307, ((_1307 * (_1309 + _1310)) - _1305) - _1306, (1.0 - (_1305 * _1309)) - (_1306 * (1.0 + _1310)), 1.0);
                                        float2 _1322 = _1320.yz * float2(0.3333333432674407958984375);
                                        float _1324 = _1322.y;
                                        float _1325 = _1322.x;
                                        float _1326 = -_1324;
                                        float _1328 = (_1326 * _1324) + _1325;
                                        float _1329 = -_1325;
                                        float _1331 = (_1329 * _1324) + _1307;
                                        float _1334 = dot(float2(_1324, _1329), float4(_1320.x, _1322.x, _1322.y, _1320.w).xy);
                                        float _1344 = sqrt(dot(float2(4.0 * _1328, -_1331), float3(_1328, _1331, _1334).zy));
                                        float _1347 = precise::atan2(_1344, -((((-2.0) * _1324) * _1328) + _1331)) * 0.3333333432674407958984375;
                                        float _1350 = 2.0 * sqrt(-_1328);
                                        float _1352 = _1350 * cos(_1347);
                                        float _1355 = _1350 * cos(_1347 + 2.0943334102630615234375);
                                        float _1360 = (((_1352 + _1355) > (2.0 * _1324)) ? _1352 : _1355) - _1324;
                                        float _1361 = -_1307;
                                        float _1363 = 2.0 * _1325;
                                        float _1369 = precise::atan2(_1307 * _1344, -((_1361 * _1331) + (_1363 * _1334))) * 0.3333333432674407958984375;
                                        float _1372 = 2.0 * sqrt(-_1334);
                                        float _1374 = _1372 * cos(_1369);
                                        float _1377 = _1372 * cos(_1369 + 2.0943334102630615234375);
                                        float _1381 = (((_1374 + _1377) < _1363) ? _1374 : _1377) + _1325;
                                        float _1384 = ((-_1360) * _1381) - _1361;
                                        float _1392 = _1361 / _1381;
                                        float _1393 = ((_1325 * _1384) - (_1324 * (_1360 * _1361))) / ((_1326 * _1384) + (_1325 * _1381));
                                        float3 _1394 = float3(_1392, _1393, _1360);
                                        float3 _1409;
                                        if ((_1392 < _1393) && (_1392 < _1360))
                                        {
                                            _1409 = _1394.yxz;
                                        }
                                        else
                                        {
                                            float3 _1407;
                                            if ((_1360 < _1392) && (_1360 < _1393))
                                            {
                                                _1407 = _1394.xzy;
                                            }
                                            else
                                            {
                                                _1407 = _1394;
                                            }
                                            _1409 = _1407;
                                        }
                                        float _1424 = -_1409.y;
                                        float _1426 = sqrt(_1424 / _1409.z);
                                        float _1428 = sqrt(_1424 / _1409.x);
                                        float _1436 = (_1426 * _1428) * rsqrt((1.0 + (_1426 * _1426)) * (1.0 + (_1428 * _1428)));
                                        _1450 = float3(_1436 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1305 * _1301) / (_1305 - _1409.y), (_1306 * _1303) / (_1306 - _1409.y), 1.0) * transpose(float3x3(_1291, _1290, _1298))).z * 0.5) + 0.5, _1436) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1451 = _1213;
                                    _1452 = _1450;
                                }
                                else
                                {
                                    _1451 = float3(0.0);
                                    _1452 = float3(0.0);
                                }
                                _1763 = _1451;
                                _1764 = _1452;
                            }
                            _1773 = _1763;
                            _1774 = _1764 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_668].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _283), 0.0, 1.0)) * _944.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _944.y));
                            break;
                        } while(false);
                        _1775 = _1773;
                        _1776 = _1774;
                    }
                    else
                    {
                        float3 _837 = fast::normalize(_312 + _692);
                        float3 _840 = float3(_831);
                        float3 _841 = float3(fast::clamp(dot(_312, _837), 0.0, 1.0));
                        float3 _845 = _331 + (((_841 * 2.0) * _841) * _317);
                        float _846 = _845.x;
                        float3 _847 = float3(1.0) - _840;
                        float _848 = _847.x;
                        float3 _859;
                        _859.x = (_840 * ((mix(1.0, _846, (((_848 * _848) * _848) * _848) * _848) * mix(1.0, _846, _349)) * _330)).x;
                        float _861 = fast::clamp(dot(_283, _837), 0.0, 1.0);
                        float _865 = (((_861 * _358) - _861) * _861) + 1.0;
                        _1775 = _859;
                        _1776 = (mix(PER_MATERIAL.MatSpecColor.xyz, _387, float3(powr(1.0 - fast::clamp(dot(_692, _837), 0.0, 1.0), 5.0))) * ((_358 / (_865 * _865)) * (0.5 / ((_831 * _372) + (_324 * sqrt(((((-_831) * _358) + _831) * _831) + _358)))))) * _831;
                    }
                    _1782 = _644 + (_1776 * _824);
                    _1783 = _646 + (_824 * _1775.x);
                }
                else
                {
                    _1782 = _644;
                    _1783 = _646;
                }
                _645 = _1782;
                _647 = _1783;
            }
            else
            {
                _645 = _644;
                _647 = _646;
            }
            _642 = _641;
            _649 = _648;
            int _1786;
            uint _1788;
            uint _1789;
            int _1785 = _650;
            for (;;)
            {
                if (_649 < 8u)
                {
                    _1786 = int(spvFindLSB(_642 & uint((_1785 < 31) ? (~((1 << ((_1785 + 1) & 31)) - 1)) : 0)));
                    if (_1786 >= 0)
                    {
                        _651 = _1786;
                        break;
                    }
                    _1789 = _649 + 1u;
                    _1788 = Fwd_TileLightMask._m0[_1789 + _414];
                    _1785 = _1786;
                    _642 = _1788;
                    _649 = _1789;
                    continue;
                }
                else
                {
                    _651 = _1785;
                    break;
                }
            }
            _641 = _642;
            _644 = _645;
            _646 = _647;
            _648 = _649;
            _650 = _651;
            continue;
        }
        float3 _662 = ((_646 * ((_250 + (_250 * _270.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _644) + _202;
        float4 _663 = float4(_662.x, _662.y, _662.z, float4(0.0).w);
        _663.w = 1.0;
        _1808 = float4(_663.x, _663.y, _663.z, _663.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1808;
    return out;
}

