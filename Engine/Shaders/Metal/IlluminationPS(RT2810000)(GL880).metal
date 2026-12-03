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

constant float3 _157 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> detailTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> DecalOpacityTex [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1807;
    do
    {
        float3 _172 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _174 = dot(_172, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _198;
        if (_174)
        {
            float4 _183 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _184 = _183.xyz;
            _198 = _172 * precise::max((_184 * powr(precise::max(dot(_184, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _183.w, float3(0.0)).xyz;
        }
        else
        {
            _198 = _172;
        }
        if (_174 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1807 = float4(_198.x, _198.y, _198.z, float4(0.0).w);
            break;
        }
        float4 _220 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _222 = PER_MATERIAL.MatSpecColor.w * _220.x;
        float4 _228 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _230 = PER_MATERIAL.MatDifColor.xyz * _228.xyz;
        float4 _247 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _252 = ((_247.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float _256 = _222 + (_222 * _252.w);
        float3 _262 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_252.x, _252.y, float3(0.0, 0.0, 1.0).z));
        float2 _267 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _272 = _267 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _275 = int(_272.x);
        int _276 = int(_272.y);
        int3 _278 = int4(_275, _276, 0, 0).xyz;
        float3 _289 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_278.xy), uint(_278.z), 0).x);
        float3 _291 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _293 = fast::clamp(dot(_262, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _295 = 1.0 - precise::min(_256, 1.0);
        float _296 = _295 * _295;
        float3 _298 = fast::normalize(_291 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _302 = abs(dot(_262, _291));
        float _303 = _302 + 9.9999997473787516355514526367188e-06;
        float3 _304 = float3(_293);
        float3 _306 = float3(fast::clamp(dot(_291, _298), 0.0, 1.0));
        float _309 = mix(1.0, 0.662251651287078857421875, _296);
        float3 _310 = float3(0.5 * _296);
        float3 _314 = _310 + (((_306 * 2.0) * _306) * _296);
        float _315 = _314.x;
        float3 _316 = float3(1.0) - _304;
        float _317 = _316.x;
        float3 _323 = float3(1.0) - precise::max(float3(_303), float3(0.100000001490116119384765625));
        float _324 = _323.x;
        float _328 = (((_324 * _324) * _324) * _324) * _324;
        float _334 = 1.0 - _256;
        float _335 = _334 * _334;
        float _336 = precise::max(_335, 0.001000000047497451305389404296875);
        float _337 = _336 * _336;
        float _339 = fast::clamp(dot(_262, _298), 0.0, 1.0);
        float _343 = (((_339 * _337) - _339) * _339) + 1.0;
        float _351 = sqrt((((((-9.9999997473787516355514526367188e-06) - _302) * _337) + _303) * _303) + _337);
        float3 _366 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _380 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _382 = _380.x;
        uint _393 = ((uint(_267.y * float(_380.y)) * _382) + uint(_267.x * float(_382))) * 8u;
        float3 _394 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _395 = -_394;
        float _397 = 6.0 - (_256 * 6.0);
        float _399 = fast::clamp(dot(_395, _262), 0.0, 1.0);
        float4 _403 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_399, _256), level(0.0));
        float3 _406 = mix(_403.xxx, _403.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _409 = Fwd_RandomRotations.read(uint2(uint2(_272)), 0u);
        float _410 = _409.w;
        float _412 = fast::clamp(1.0 - _410, 0.0, 1.0);
        float _415 = fast::clamp(1.0 - (_410 * 1.5), 0.0, 1.0);
        float _416 = _412 * _412;
        float _418 = precise::max(_415 * _415, 0.300000011920928955078125);
        float _423 = fast::clamp((powr(_399 + _418, _256) - 1.0) + _418, 0.0, 1.0);
        float3 _427;
        float3 _430;
        _427 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _366, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _298), 0.0, 1.0), 5.0))) * ((_337 / (_343 * _343)) * (0.5 / ((_293 * _351) + (_303 * sqrt(((((-_293) * _337) + _293) * _293) + _337)))))) * _293) * _289;
        _430 = _289 * (_304 * ((mix(1.0, _315, (((_317 * _317) * _317) * _317) * _317) * mix(1.0, _315, _328)) * _309)).x;
        float3 _428;
        float3 _431;
        float _433;
        int _435;
        uint _437;
        uint _439;
        int _442;
        float _432 = 0.0;
        int _434 = -1;
        uint _436 = Fwd_TileLightMask._m0[_393];
        uint _438 = 0u;
        for (;;)
        {
            _442 = _434;
            _437 = _436;
            _439 = _438;
            int _443;
            uint _445;
            uint _446;
            for (;;)
            {
                if (_439 < 8u)
                {
                    _443 = int(spvFindLSB(_437 & uint((_442 < 31) ? (~((1 << ((_442 + 1) & 31)) - 1)) : 0)));
                    if (_443 >= 0)
                    {
                        _435 = _443;
                        break;
                    }
                    _446 = _439 + 1u;
                    _445 = Fwd_TileLightMask._m0[_446 + _393];
                    _442 = _443;
                    _437 = _445;
                    _439 = _446;
                    continue;
                }
                else
                {
                    _435 = _442;
                    break;
                }
            }
            uint _467 = uint(_435) + (_439 * 32u);
            int _470 = int(Fwd_TiledLightsShadeInfo._m0[_467].lightType);
            if ((_435 < 0) || (_470 > 4))
            {
                break;
            }
            if (((_470 == 1) && (_432 < 1.0)) && true)
            {
                float3 _493 = Fwd_TiledLightsShadeInfo._m0[_467].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _497 = dot(Fwd_TiledLightsShadeInfo._m0[_467].projectorMatrix[0u].xyz, _493);
                float _501 = dot(Fwd_TiledLightsShadeInfo._m0[_467].projectorMatrix[1u].xyz, _493);
                float _505 = dot(Fwd_TiledLightsShadeInfo._m0[_467].projectorMatrix[2u].xyz, _493);
                float3 _506 = float3(_497, _501, _505);
                float3 _617;
                float3 _618;
                float _619;
                if (((abs(_497) < 1.0) && (abs(_501) < 1.0)) && (abs(_505) < 1.0))
                {
                    float3 _517 = _506 * _506;
                    float3 _518 = _517.yzx;
                    float3 _519 = _517.zxy;
                    float3 _532 = (_506 * sqrt((float3(1.0) - ((_518 + _519) * 0.5)) + ((_518 * _519) * 0.3333333432674407958984375))) * 1.0;
                    float _538 = fast::clamp(fast::clamp(1.0 + dot(_532, -_532), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_467].attenuationParams)[1], 0.0, 1.0);
                    float _554 = (1.0 - _432) * (((_538 * _538) * (3.0 - (2.0 * _538))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_467].attenuationParams)[0]);
                    float _556 = float(Fwd_TiledLightsShadeInfo._m0[_467].resIndex & 65535u);
                    float4 _560 = float4(_262, _556);
                    float3 _570 = Fwd_TiledLightsShadeInfo._m0[_467].color.xyz * _554;
                    float3 _581 = fast::normalize(reflect(_394, _262));
                    float3 _587 = select((_493 + Fwd_TiledLightsShadeInfo._m0[_467].shadowMatrix[0u].xyz) / _581, (_493 + Fwd_TiledLightsShadeInfo._m0[_467].shadowMatrix[1u].xyz) / _581, _581 > float3(0.0));
                    float4 _600 = float4((-_493) + (_581 * precise::min(precise::min(_587.x, _587.y), _587.z)), _556);
                    float4 _604 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _600.xyz, uint(rint(_600.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_467].resIndex >> 24u) & 255u), _397)));
                    _617 = _427 + ((((float3(_604.xyz) * _406).xyz * _570) * _423) * Fwd_TiledLightsShadeInfo._m0[_467].color.w);
                    _618 = _430 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _560.xyz, uint(rint(_560.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_467].resIndex >> 16u) & 255u))).xyz).xyz * _570) * _416);
                    _619 = _432 + _554;
                }
                else
                {
                    _617 = _427;
                    _618 = _430;
                    _619 = _432;
                }
                _428 = _617;
                _431 = _618;
                _433 = _619;
            }
            else
            {
                _428 = _427;
                _431 = _430;
                _433 = _432;
            }
            _427 = _428;
            _430 = _431;
            _432 = _433;
            _434 = _435;
            _436 = _437;
            _438 = _439;
            continue;
        }
        float3 _623;
        float3 _625;
        _623 = _427;
        _625 = _430;
        uint _621;
        float3 _624;
        float3 _626;
        uint _628;
        int _630;
        uint _620 = _437;
        uint _627 = _439;
        int _629 = _435;
        for (;;)
        {
            if (_629 < 0)
            {
                break;
            }
            uint _667 = uint(_629) + (_627 * 32u);
            int _670 = int(Fwd_TiledLightsShadeInfo._m0[_667].lightType);
            float3 _681 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _682 = Fwd_TiledLightsShadeInfo._m0[_667].posRad.xyz - _681;
            float _685 = length(_682);
            if ((true && (_670 > 4)) && (_685 < Fwd_TiledLightsShadeInfo._m0[_667].posRad.w))
            {
                float3 _691 = fast::normalize(_682);
                float _700 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_667].posRad.w - _685) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_667].posRad.w), 0.0, 1.0);
                float _704 = 1.0 + (precise::max(_685 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_667].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_667].attenuationParams)[0]);
                float _707 = (_700 * _700) / (_704 * _704);
                float3 _708 = Fwd_TiledLightsShadeInfo._m0[_667].color.xyz * _707;
                float3 _805;
                bool _806;
                bool _807;
                if (_670 == 6)
                {
                    float3 _802;
                    bool _803;
                    bool _804;
                    if (_707 > 0.0)
                    {
                        float4 _766 = float4(_681, 1.0) * Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix;
                        float _767 = _766.w;
                        float2 _770 = _766.xy / float2(_767);
                        float _772 = _770.x;
                        float _773 = _770.y;
                        bool _779 = ((_767 < 0.0) || (precise::min(_772, _773) < 0.0)) || (precise::max(_772, _773) > 1.0);
                        float3 _796;
                        if (_779)
                        {
                            _796 = _708;
                        }
                        else
                        {
                            float3 _790 = float3(_772, _773, float(Fwd_TiledLightsShadeInfo._m0[_667].resIndex & 65535u));
                            _796 = _708 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _790.xy, uint(rint(_790.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_667].resIndex >> 16u) & 255u))).xxx;
                        }
                        _802 = _796;
                        _803 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_667].shadowParams)[0] > 0.0) ? true : false;
                        _804 = _779 ? true : false;
                    }
                    else
                    {
                        _802 = _708;
                        _803 = false;
                        _804 = false;
                    }
                    _805 = _802;
                    _806 = _803;
                    _807 = _804;
                }
                else
                {
                    bool _713 = _670 == 7;
                    bool _755;
                    if (_713)
                    {
                        float3 _716 = abs(_682);
                        float _717 = _716.x;
                        float _718 = _716.y;
                        float _720 = _716.z;
                        _755 = Fwd_TiledLightsShadeInfo._m0[_667].resIndex != uint((((int(_717 > _718) * int(_717 > _720)) * int(_682.x == _717)) + ((int(_717 <= _718) * int(_718 > _720)) * (2 + int(_682.y == _718)))) + ((int(_717 <= _720) * int(_718 <= _720)) * (4 + int(_682.z == _720))));
                    }
                    else
                    {
                        _755 = false;
                    }
                    _805 = _708;
                    _806 = _713 ? true : false;
                    _807 = _755;
                }
                float3 _1781;
                float3 _1782;
                if (!_807)
                {
                    float _822;
                    if (_806)
                    {
                        uint3 _817 = uint3(int3(_275, _276, int(Fwd_TiledLightsShadeInfo._m0[_667].shadowMaskIndex)));
                        _822 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_817.xy), uint(_817.z), 0u)).x;
                    }
                    else
                    {
                        _822 = 1.0;
                    }
                    float3 _823 = _805 * _822;
                    float _830 = fast::clamp(dot(_262, _691), 0.0, 1.0);
                    float3 _1774;
                    float3 _1775;
                    if (_670 == 8)
                    {
                        float _886 = float(Fwd_TiledLightsShadeInfo._m0[_667].resIndex & 65535u);
                        float3 _1772;
                        float3 _1773;
                        do
                        {
                            float3 _893 = float3(Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].z);
                            float3 _897 = float3(Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[1].z);
                            float3 _901 = float3(Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[2].z);
                            float3 _905 = float3(Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[3].z);
                            uint _907 = uint(Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].w);
                            bool _909 = Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[1].w != 0.0;
                            bool _911 = Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[2].w != 0.0;
                            float3 _921 = _893 - in.in_var_TEXCOORD3.xyz;
                            bool _923 = dot(_921, cross(_897 - _893, _905 - _893)) < 0.0;
                            bool _924 = !_909;
                            if (_923 && _924)
                            {
                                _1772 = float3(0.0);
                                _1773 = float3(0.0);
                                break;
                            }
                            float _930 = fast::clamp(dot(_262, _395), 0.0, 1.0);
                            float2 _935 = (float2(precise::max(_335, 0.0199999995529651641845703125), sqrt(1.0 - _930)) * 0.984375) + float2(0.0078125);
                            float4 _939 = LTCTex_1.sample(SampStateTrilinearClamp, _935, level(0.0));
                            float4 _943 = LTCTex_2.sample(SampStateTrilinearClamp, _935, level(0.0));
                            float3x3 _950 = float3x3(float3(_939.x, 0.0, _939.z), float3(0.0, 1.0, 0.0), float3(_939.y, 0.0, _939.w));
                            float3 _953 = fast::normalize(_395 - (_262 * _930));
                            float3 _954 = cross(_262, _953);
                            float3 _1762;
                            float3 _1763;
                            if (_907 == 1u)
                            {
                                float3x3 _1452 = float3x3(_953, _954, _262);
                                float3x3 _1453 = _1452 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1454 = _921 * _1453;
                                float3 _1455 = _897 - in.in_var_TEXCOORD3.xyz;
                                float3 _1456 = _1455 * _1453;
                                float3 _1457 = _901 - in.in_var_TEXCOORD3.xyz;
                                float3 _1459 = _905 - in.in_var_TEXCOORD3.xyz;
                                float3 _1460 = _1459 * _1453;
                                float3 _1503;
                                if (_911)
                                {
                                    float3 _1463 = _1456 - _1454;
                                    float3 _1464 = _1460 - _1454;
                                    float3 _1465 = cross(_1463, _1464);
                                    float _1466 = dot(_1465, _1465);
                                    float _1467 = dot(_1465, _1454);
                                    float3 _1471 = ((_1465 * _1467) / float3(_1466)) - _1454;
                                    float _1472 = dot(_1463, _1464);
                                    float _1474 = 1.0 / dot(_1463, _1463);
                                    float3 _1477 = _1464 - ((_1463 * _1472) * _1474);
                                    float _1480 = dot(_1477, _1471) / dot(_1477, _1477);
                                    float3 _1495 = float3(float2(0.125) + (float2((dot(_1463, _1471) * _1474) - ((_1472 * _1474) * _1480), _1480) * 0.75), _886);
                                    _1503 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1495.xy, uint(rint(_1495.z)), level(log(2048.0 * (abs(_1467) / powr(_1466, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1503 = float3(1.0);
                                }
                                float3 _1504 = fast::normalize(_1454);
                                float3 _1505 = fast::normalize(_1456);
                                float3 _1506 = fast::normalize(_1457 * _1453);
                                float3 _1507 = fast::normalize(_1460);
                                float _1508 = dot(_1504, _1505);
                                float _1509 = abs(_1508);
                                float _1517 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1509)) * _1509)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1509) * _1509));
                                float _1528 = dot(_1505, _1506);
                                float _1529 = abs(_1528);
                                float _1537 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1529)) * _1529)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1529) * _1529));
                                float _1549 = dot(_1506, _1507);
                                float _1550 = abs(_1549);
                                float _1558 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1550)) * _1550)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1550) * _1550));
                                float _1570 = dot(_1507, _1504);
                                float _1571 = abs(_1570);
                                float _1579 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1571)) * _1571)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1571) * _1571));
                                float3 _1590 = (((cross(_1504, _1505) * ((_1508 > 0.0) ? _1517 : ((0.5 * rsqrt(precise::max(1.0 - (_1508 * _1508), 1.0000000116860974230803549289703e-07))) - _1517))) + (cross(_1505, _1506) * ((_1528 > 0.0) ? _1537 : ((0.5 * rsqrt(precise::max(1.0 - (_1528 * _1528), 1.0000000116860974230803549289703e-07))) - _1537)))) + (cross(_1506, _1507) * ((_1549 > 0.0) ? _1558 : ((0.5 * rsqrt(precise::max(1.0 - (_1549 * _1549), 1.0000000116860974230803549289703e-07))) - _1558)))) + (cross(_1507, _1504) * ((_1570 > 0.0) ? _1579 : ((0.5 * rsqrt(precise::max(1.0 - (_1570 * _1570), 1.0000000116860974230803549289703e-07))) - _1579)));
                                float _1591 = length(_1590);
                                float _1592 = _1590.z;
                                float3x3 _1609 = _1452 * _950;
                                float3 _1610 = _921 * _1609;
                                float3 _1611 = _1455 * _1609;
                                float3 _1613 = _1459 * _1609;
                                float3 _1656;
                                if (_911)
                                {
                                    float3 _1616 = _1611 - _1610;
                                    float3 _1617 = _1613 - _1610;
                                    float3 _1618 = cross(_1616, _1617);
                                    float _1619 = dot(_1618, _1618);
                                    float _1620 = dot(_1618, _1610);
                                    float3 _1624 = ((_1618 * _1620) / float3(_1619)) - _1610;
                                    float _1625 = dot(_1616, _1617);
                                    float _1627 = 1.0 / dot(_1616, _1616);
                                    float3 _1630 = _1617 - ((_1616 * _1625) * _1627);
                                    float _1633 = dot(_1630, _1624) / dot(_1630, _1630);
                                    float3 _1648 = float3(float2(0.125) + (float2((dot(_1616, _1624) * _1627) - ((_1625 * _1627) * _1633), _1633) * 0.75), _886);
                                    _1656 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1648.xy, uint(rint(_1648.z)), level(log(2048.0 * (abs(_1620) / powr(_1619, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1656 = float3(1.0);
                                }
                                float3 _1657 = fast::normalize(_1610);
                                float3 _1658 = fast::normalize(_1611);
                                float3 _1659 = fast::normalize(_1457 * _1609);
                                float3 _1660 = fast::normalize(_1613);
                                float _1661 = dot(_1657, _1658);
                                float _1662 = abs(_1661);
                                float _1670 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1662)) * _1662)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1662) * _1662));
                                float _1681 = dot(_1658, _1659);
                                float _1682 = abs(_1681);
                                float _1690 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1682)) * _1682)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1682) * _1682));
                                float _1702 = dot(_1659, _1660);
                                float _1703 = abs(_1702);
                                float _1711 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1703)) * _1703)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1703) * _1703));
                                float _1723 = dot(_1660, _1657);
                                float _1724 = abs(_1723);
                                float _1732 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1724)) * _1724)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1724) * _1724));
                                float3 _1743 = (((cross(_1657, _1658) * ((_1661 > 0.0) ? _1670 : ((0.5 * rsqrt(precise::max(1.0 - (_1661 * _1661), 1.0000000116860974230803549289703e-07))) - _1670))) + (cross(_1658, _1659) * ((_1681 > 0.0) ? _1690 : ((0.5 * rsqrt(precise::max(1.0 - (_1681 * _1681), 1.0000000116860974230803549289703e-07))) - _1690)))) + (cross(_1659, _1660) * ((_1702 > 0.0) ? _1711 : ((0.5 * rsqrt(precise::max(1.0 - (_1702 * _1702), 1.0000000116860974230803549289703e-07))) - _1711)))) + (cross(_1660, _1657) * ((_1723 > 0.0) ? _1732 : ((0.5 * rsqrt(precise::max(1.0 - (_1723 * _1723), 1.0000000116860974230803549289703e-07))) - _1732)));
                                float _1744 = length(_1743);
                                float _1745 = _1743.z;
                                _1762 = float3(_1591 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_923 ? (-_1592) : _1592) / _1591) * 0.5) + 0.5, _1591) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1503;
                                _1763 = float3(_1744 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_923 ? (-_1745) : _1745) / _1744) * 0.5) + 0.5, _1744) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1656;
                            }
                            else
                            {
                                float3 _1450;
                                float3 _1451;
                                if (_907 == 2u)
                                {
                                    float3 _973;
                                    float3 _975;
                                    float3 _977;
                                    float3 _1212;
                                    do
                                    {
                                        float3x3 _966 = float3x3(_953, _954, _262);
                                        float3 _967 = _921 * _966;
                                        float3 _969 = (_897 - in.in_var_TEXCOORD3.xyz) * _966;
                                        float3 _971 = (_901 - in.in_var_TEXCOORD3.xyz) * _966;
                                        _973 = (_967 + _971) * 0.5;
                                        _975 = (_969 - _971) * 0.5;
                                        _977 = (_969 - _967) * 0.5;
                                        float3 _978 = _973 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _979 = _975 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _980 = _977 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _982 = dot(cross(_979, _980), _978);
                                        bool _983 = _982 < 9.9999999747524270787835121154785e-07;
                                        if (_924 && _983)
                                        {
                                            _1212 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_909 && _983) && (_982 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1212 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _993 = dot(_979, _979);
                                        float _994 = dot(_980, _980);
                                        float _995 = dot(_979, _980);
                                        float _997 = _993 * _994;
                                        float _1050;
                                        float _1051;
                                        float3 _1052;
                                        float3 _1053;
                                        if ((abs(_995) / sqrt(_997)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1010 = _993 + _994;
                                            float _1015 = 2.0 * sqrt(((-_995) * _995) + _997);
                                            float _1018 = 0.5 * sqrt(_1010 - _1015);
                                            float _1021 = 0.5 * sqrt(_1010 + _1015);
                                            float _1022 = _1018 + _1021;
                                            float _1023 = _1018 - _1021;
                                            float _1024 = _1022 * _1022;
                                            float _1025 = _1023 * _1023;
                                            float3 _1044;
                                            float3 _1045;
                                            if (_993 > _994)
                                            {
                                                float3 _1037 = _979 * _995;
                                                _1044 = _1037 + (_980 * (_1025 - _993));
                                                _1045 = _1037 + (_980 * (_1024 - _993));
                                            }
                                            else
                                            {
                                                float3 _1030 = _980 * _995;
                                                _1044 = _1030 + (_979 * (_1025 - _994));
                                                _1045 = _1030 + (_979 * (_1024 - _994));
                                            }
                                            _1050 = 1.0 / _1025;
                                            _1051 = 1.0 / _1024;
                                            _1052 = fast::normalize(_1044);
                                            _1053 = fast::normalize(_1045);
                                        }
                                        else
                                        {
                                            float _1004 = 1.0 / _993;
                                            float _1005 = 1.0 / _994;
                                            _1050 = _1005;
                                            _1051 = _1004;
                                            _1052 = _980 * sqrt(_1005);
                                            _1053 = _979 * sqrt(_1004);
                                        }
                                        float3 _1054 = cross(_1053, _1052);
                                        float3 _1060;
                                        if (dot(_978, _1054) < 0.0)
                                        {
                                            _1060 = _1054 * (-1.0);
                                        }
                                        else
                                        {
                                            _1060 = _1054;
                                        }
                                        float _1061 = dot(_1060, _978);
                                        float _1063 = dot(_1053, _978) / _1061;
                                        float _1065 = dot(_1052, _978) / _1061;
                                        float _1066 = _1061 * _1061;
                                        float _1067 = _1051 * _1066;
                                        float _1068 = _1050 * _1066;
                                        float _1069 = _1067 * _1068;
                                        float _1071 = 1.0 + (_1063 * _1063);
                                        float _1072 = _1065 * _1065;
                                        float4 _1082 = float4(_1069, ((_1069 * (_1071 + _1072)) - _1067) - _1068, (1.0 - (_1067 * _1071)) - (_1068 * (1.0 + _1072)), 1.0);
                                        float2 _1084 = _1082.yz * float2(0.3333333432674407958984375);
                                        float _1086 = _1084.y;
                                        float _1087 = _1084.x;
                                        float _1088 = -_1086;
                                        float _1090 = (_1088 * _1086) + _1087;
                                        float _1091 = -_1087;
                                        float _1093 = (_1091 * _1086) + _1069;
                                        float _1096 = dot(float2(_1086, _1091), float4(_1082.x, _1084.x, _1084.y, _1082.w).xy);
                                        float _1106 = sqrt(dot(float2(4.0 * _1090, -_1093), float3(_1090, _1093, _1096).zy));
                                        float _1109 = precise::atan2(_1106, -((((-2.0) * _1086) * _1090) + _1093)) * 0.3333333432674407958984375;
                                        float _1112 = 2.0 * sqrt(-_1090);
                                        float _1114 = _1112 * cos(_1109);
                                        float _1117 = _1112 * cos(_1109 + 2.0943334102630615234375);
                                        float _1122 = (((_1114 + _1117) > (2.0 * _1086)) ? _1114 : _1117) - _1086;
                                        float _1123 = -_1069;
                                        float _1125 = 2.0 * _1087;
                                        float _1131 = precise::atan2(_1069 * _1106, -((_1123 * _1093) + (_1125 * _1096))) * 0.3333333432674407958984375;
                                        float _1134 = 2.0 * sqrt(-_1096);
                                        float _1136 = _1134 * cos(_1131);
                                        float _1139 = _1134 * cos(_1131 + 2.0943334102630615234375);
                                        float _1143 = (((_1136 + _1139) < _1125) ? _1136 : _1139) + _1087;
                                        float _1146 = ((-_1122) * _1143) - _1123;
                                        float _1154 = _1123 / _1143;
                                        float _1155 = ((_1087 * _1146) - (_1086 * (_1122 * _1123))) / ((_1088 * _1146) + (_1087 * _1143));
                                        float3 _1156 = float3(_1154, _1155, _1122);
                                        float3 _1171;
                                        if ((_1154 < _1155) && (_1154 < _1122))
                                        {
                                            _1171 = _1156.yxz;
                                        }
                                        else
                                        {
                                            float3 _1169;
                                            if ((_1122 < _1154) && (_1122 < _1155))
                                            {
                                                _1169 = _1156.xzy;
                                            }
                                            else
                                            {
                                                _1169 = _1156;
                                            }
                                            _1171 = _1169;
                                        }
                                        float _1186 = -_1171.y;
                                        float _1188 = sqrt(_1186 / _1171.z);
                                        float _1190 = sqrt(_1186 / _1171.x);
                                        float _1198 = (_1188 * _1190) * rsqrt((1.0 + (_1188 * _1188)) * (1.0 + (_1190 * _1190)));
                                        _1212 = float3(_1198 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1067 * _1063) / (_1067 - _1171.y), (_1068 * _1065) / (_1068 - _1171.y), 1.0) * transpose(float3x3(_1053, _1052, _1060))).z * 0.5) + 0.5, _1198) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1449;
                                    do
                                    {
                                        float3 _1215 = _973 * _950;
                                        float3 _1216 = _975 * _950;
                                        float3 _1217 = _977 * _950;
                                        float _1219 = dot(cross(_1216, _1217), _1215);
                                        bool _1220 = _1219 < 9.9999999747524270787835121154785e-07;
                                        if (_924 && _1220)
                                        {
                                            _1449 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_909 && _1220) && (_1219 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1449 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1230 = dot(_1216, _1216);
                                        float _1231 = dot(_1217, _1217);
                                        float _1232 = dot(_1216, _1217);
                                        float _1234 = _1230 * _1231;
                                        float _1287;
                                        float _1288;
                                        float3 _1289;
                                        float3 _1290;
                                        if ((abs(_1232) / sqrt(_1234)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1247 = _1230 + _1231;
                                            float _1252 = 2.0 * sqrt(((-_1232) * _1232) + _1234);
                                            float _1255 = 0.5 * sqrt(_1247 - _1252);
                                            float _1258 = 0.5 * sqrt(_1247 + _1252);
                                            float _1259 = _1255 + _1258;
                                            float _1260 = _1255 - _1258;
                                            float _1261 = _1259 * _1259;
                                            float _1262 = _1260 * _1260;
                                            float3 _1281;
                                            float3 _1282;
                                            if (_1230 > _1231)
                                            {
                                                float3 _1274 = _1216 * _1232;
                                                _1281 = _1274 + (_1217 * (_1262 - _1230));
                                                _1282 = _1274 + (_1217 * (_1261 - _1230));
                                            }
                                            else
                                            {
                                                float3 _1267 = _1217 * _1232;
                                                _1281 = _1267 + (_1216 * (_1262 - _1231));
                                                _1282 = _1267 + (_1216 * (_1261 - _1231));
                                            }
                                            _1287 = 1.0 / _1262;
                                            _1288 = 1.0 / _1261;
                                            _1289 = fast::normalize(_1281);
                                            _1290 = fast::normalize(_1282);
                                        }
                                        else
                                        {
                                            float _1241 = 1.0 / _1230;
                                            float _1242 = 1.0 / _1231;
                                            _1287 = _1242;
                                            _1288 = _1241;
                                            _1289 = _1217 * sqrt(_1242);
                                            _1290 = _1216 * sqrt(_1241);
                                        }
                                        float3 _1291 = cross(_1290, _1289);
                                        float3 _1297;
                                        if (dot(_1215, _1291) < 0.0)
                                        {
                                            _1297 = _1291 * (-1.0);
                                        }
                                        else
                                        {
                                            _1297 = _1291;
                                        }
                                        float _1298 = dot(_1297, _1215);
                                        float _1300 = dot(_1290, _1215) / _1298;
                                        float _1302 = dot(_1289, _1215) / _1298;
                                        float _1303 = _1298 * _1298;
                                        float _1304 = _1288 * _1303;
                                        float _1305 = _1287 * _1303;
                                        float _1306 = _1304 * _1305;
                                        float _1308 = 1.0 + (_1300 * _1300);
                                        float _1309 = _1302 * _1302;
                                        float4 _1319 = float4(_1306, ((_1306 * (_1308 + _1309)) - _1304) - _1305, (1.0 - (_1304 * _1308)) - (_1305 * (1.0 + _1309)), 1.0);
                                        float2 _1321 = _1319.yz * float2(0.3333333432674407958984375);
                                        float _1323 = _1321.y;
                                        float _1324 = _1321.x;
                                        float _1325 = -_1323;
                                        float _1327 = (_1325 * _1323) + _1324;
                                        float _1328 = -_1324;
                                        float _1330 = (_1328 * _1323) + _1306;
                                        float _1333 = dot(float2(_1323, _1328), float4(_1319.x, _1321.x, _1321.y, _1319.w).xy);
                                        float _1343 = sqrt(dot(float2(4.0 * _1327, -_1330), float3(_1327, _1330, _1333).zy));
                                        float _1346 = precise::atan2(_1343, -((((-2.0) * _1323) * _1327) + _1330)) * 0.3333333432674407958984375;
                                        float _1349 = 2.0 * sqrt(-_1327);
                                        float _1351 = _1349 * cos(_1346);
                                        float _1354 = _1349 * cos(_1346 + 2.0943334102630615234375);
                                        float _1359 = (((_1351 + _1354) > (2.0 * _1323)) ? _1351 : _1354) - _1323;
                                        float _1360 = -_1306;
                                        float _1362 = 2.0 * _1324;
                                        float _1368 = precise::atan2(_1306 * _1343, -((_1360 * _1330) + (_1362 * _1333))) * 0.3333333432674407958984375;
                                        float _1371 = 2.0 * sqrt(-_1333);
                                        float _1373 = _1371 * cos(_1368);
                                        float _1376 = _1371 * cos(_1368 + 2.0943334102630615234375);
                                        float _1380 = (((_1373 + _1376) < _1362) ? _1373 : _1376) + _1324;
                                        float _1383 = ((-_1359) * _1380) - _1360;
                                        float _1391 = _1360 / _1380;
                                        float _1392 = ((_1324 * _1383) - (_1323 * (_1359 * _1360))) / ((_1325 * _1383) + (_1324 * _1380));
                                        float3 _1393 = float3(_1391, _1392, _1359);
                                        float3 _1408;
                                        if ((_1391 < _1392) && (_1391 < _1359))
                                        {
                                            _1408 = _1393.yxz;
                                        }
                                        else
                                        {
                                            float3 _1406;
                                            if ((_1359 < _1391) && (_1359 < _1392))
                                            {
                                                _1406 = _1393.xzy;
                                            }
                                            else
                                            {
                                                _1406 = _1393;
                                            }
                                            _1408 = _1406;
                                        }
                                        float _1423 = -_1408.y;
                                        float _1425 = sqrt(_1423 / _1408.z);
                                        float _1427 = sqrt(_1423 / _1408.x);
                                        float _1435 = (_1425 * _1427) * rsqrt((1.0 + (_1425 * _1425)) * (1.0 + (_1427 * _1427)));
                                        _1449 = float3(_1435 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1304 * _1300) / (_1304 - _1408.y), (_1305 * _1302) / (_1305 - _1408.y), 1.0) * transpose(float3x3(_1290, _1289, _1297))).z * 0.5) + 0.5, _1435) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1450 = _1212;
                                    _1451 = _1449;
                                }
                                else
                                {
                                    _1450 = float3(0.0);
                                    _1451 = float3(0.0);
                                }
                                _1762 = _1450;
                                _1763 = _1451;
                            }
                            _1772 = _1762;
                            _1773 = _1763 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_667].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _262), 0.0, 1.0)) * _943.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _943.y));
                            break;
                        } while(false);
                        _1774 = _1772;
                        _1775 = _1773;
                    }
                    else
                    {
                        float3 _836 = fast::normalize(_291 + _691);
                        float3 _839 = float3(_830);
                        float3 _840 = float3(fast::clamp(dot(_291, _836), 0.0, 1.0));
                        float3 _844 = _310 + (((_840 * 2.0) * _840) * _296);
                        float _845 = _844.x;
                        float3 _846 = float3(1.0) - _839;
                        float _847 = _846.x;
                        float3 _858;
                        _858.x = (_839 * ((mix(1.0, _845, (((_847 * _847) * _847) * _847) * _847) * mix(1.0, _845, _328)) * _309)).x;
                        float _860 = fast::clamp(dot(_262, _836), 0.0, 1.0);
                        float _864 = (((_860 * _337) - _860) * _860) + 1.0;
                        _1774 = _858;
                        _1775 = (mix(PER_MATERIAL.MatSpecColor.xyz, _366, float3(powr(1.0 - fast::clamp(dot(_691, _836), 0.0, 1.0), 5.0))) * ((_337 / (_864 * _864)) * (0.5 / ((_830 * _351) + (_303 * sqrt(((((-_830) * _337) + _830) * _830) + _337)))))) * _830;
                    }
                    _1781 = _623 + (_1775 * _823);
                    _1782 = _625 + (_823 * _1774.x);
                }
                else
                {
                    _1781 = _623;
                    _1782 = _625;
                }
                _624 = _1781;
                _626 = _1782;
            }
            else
            {
                _624 = _623;
                _626 = _625;
            }
            _621 = _620;
            _628 = _627;
            int _1785;
            uint _1787;
            uint _1788;
            int _1784 = _629;
            for (;;)
            {
                if (_628 < 8u)
                {
                    _1785 = int(spvFindLSB(_621 & uint((_1784 < 31) ? (~((1 << ((_1784 + 1) & 31)) - 1)) : 0)));
                    if (_1785 >= 0)
                    {
                        _630 = _1785;
                        break;
                    }
                    _1788 = _628 + 1u;
                    _1787 = Fwd_TileLightMask._m0[_1788 + _393];
                    _1784 = _1785;
                    _621 = _1787;
                    _628 = _1788;
                    continue;
                }
                else
                {
                    _630 = _1784;
                    break;
                }
            }
            _620 = _621;
            _623 = _624;
            _625 = _626;
            _627 = _628;
            _629 = _630;
            continue;
        }
        float3 _641 = ((_625 * ((_230 + (_230 * _252.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _623) + _198;
        float4 _642 = float4(_641.x, _641.y, _641.z, float4(0.0).w);
        _642.w = fast::clamp(powr(((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
        _1807 = float4(_642.x, _642.y, _642.z, _642.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1807;
    return out;
}

