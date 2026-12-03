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
    char _m6_pad[88];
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

constant float3 _155 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texture2d<float> LTCTex_1 [[texture(5)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(6)]], texture2d_array<float> Fwd_SpotTexArray [[texture(7)]], texture2d<float> Fwd_RandomRotations [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(10)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1757;
    do
    {
        float3 _170 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _172 = dot(_170, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _196;
        if (_172)
        {
            float4 _181 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _182 = _181.xyz;
            _196 = _170 * precise::max((_182 * powr(precise::max(dot(_182, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _181.w, float3(0.0)).xyz;
        }
        else
        {
            _196 = _170;
        }
        if (_172 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1757 = float4(_196.x, _196.y, _196.z, float4(0.0).w);
            break;
        }
        float4 _218 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _220 = PER_MATERIAL.MatSpecColor.w * _218.x;
        float4 _226 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _232 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
        float2 _237 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float3 _245 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
        float3 _247 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _249 = fast::clamp(dot(_232, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _251 = 1.0 - precise::min(_220, 1.0);
        float _252 = _251 * _251;
        float3 _254 = fast::normalize(_247 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _258 = abs(dot(_232, _247));
        float _259 = _258 + 9.9999997473787516355514526367188e-06;
        float3 _260 = float3(_249);
        float3 _262 = float3(fast::clamp(dot(_247, _254), 0.0, 1.0));
        float _265 = mix(1.0, 0.662251651287078857421875, _252);
        float3 _266 = float3(0.5 * _252);
        float3 _270 = _266 + (((_262 * 2.0) * _262) * _252);
        float _271 = _270.x;
        float3 _272 = float3(1.0) - _260;
        float _273 = _272.x;
        float3 _279 = float3(1.0) - precise::max(float3(_259), float3(0.100000001490116119384765625));
        float _280 = _279.x;
        float _284 = (((_280 * _280) * _280) * _280) * _280;
        float _290 = 1.0 - _220;
        float _291 = _290 * _290;
        float _292 = precise::max(_291, 0.001000000047497451305389404296875);
        float _293 = _292 * _292;
        float _295 = fast::clamp(dot(_232, _254), 0.0, 1.0);
        float _299 = (((_295 * _293) - _295) * _295) + 1.0;
        float _307 = sqrt((((((-9.9999997473787516355514526367188e-06) - _258) * _293) + _259) * _259) + _293);
        float3 _322 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _339 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _341 = _339.x;
        uint _352 = ((uint(_237.y * float(_339.y)) * _341) + uint(_237.x * float(_341))) * 8u;
        float3 _353 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _354 = -_353;
        float _356 = 6.0 - (_220 * 6.0);
        float _358 = fast::clamp(dot(_354, _232), 0.0, 1.0);
        float4 _362 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_358, _220), level(0.0));
        float3 _365 = mix(_362.xxx, _362.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float2 _366 = _237 * CBPerViewGlobal.CV_ScreenSize.xy;
        float4 _369 = Fwd_RandomRotations.read(uint2(uint2(_366)), 0u);
        float _370 = _369.w;
        float _372 = fast::clamp(1.0 - _370, 0.0, 1.0);
        float _375 = fast::clamp(1.0 - (_370 * 1.5), 0.0, 1.0);
        float _376 = _372 * _372;
        float _378 = precise::max(_375 * _375, 0.300000011920928955078125);
        float _383 = fast::clamp((powr(_358 + _378, _220) - 1.0) + _378, 0.0, 1.0);
        float3 _387;
        float3 _390;
        _387 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _322, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _254), 0.0, 1.0), 5.0))) * ((_293 / (_299 * _299)) * (0.5 / ((_249 * _307) + (_259 * sqrt(((((-_249) * _293) + _249) * _249) + _293)))))) * _249) * _245;
        _390 = _245 * (_260 * ((mix(1.0, _271, (((_273 * _273) * _273) * _273) * _273) * mix(1.0, _271, _284)) * _265)).x;
        float3 _388;
        float3 _391;
        float _393;
        int _395;
        uint _397;
        uint _399;
        int _402;
        float _392 = 0.0;
        int _394 = -1;
        uint _396 = Fwd_TileLightMask._m0[_352];
        uint _398 = 0u;
        for (;;)
        {
            _402 = _394;
            _397 = _396;
            _399 = _398;
            int _403;
            uint _405;
            uint _406;
            for (;;)
            {
                if (_399 < 8u)
                {
                    _403 = int(spvFindLSB(_397 & uint((_402 < 31) ? (~((1 << ((_402 + 1) & 31)) - 1)) : 0)));
                    if (_403 >= 0)
                    {
                        _395 = _403;
                        break;
                    }
                    _406 = _399 + 1u;
                    _405 = Fwd_TileLightMask._m0[_406 + _352];
                    _402 = _403;
                    _397 = _405;
                    _399 = _406;
                    continue;
                }
                else
                {
                    _395 = _402;
                    break;
                }
            }
            uint _427 = uint(_395) + (_399 * 32u);
            int _430 = int(Fwd_TiledLightsShadeInfo._m0[_427].lightType);
            if ((_395 < 0) || (_430 > 4))
            {
                break;
            }
            if (((_430 == 1) && (_392 < 1.0)) && true)
            {
                float3 _453 = Fwd_TiledLightsShadeInfo._m0[_427].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _457 = dot(Fwd_TiledLightsShadeInfo._m0[_427].projectorMatrix[0u].xyz, _453);
                float _461 = dot(Fwd_TiledLightsShadeInfo._m0[_427].projectorMatrix[1u].xyz, _453);
                float _465 = dot(Fwd_TiledLightsShadeInfo._m0[_427].projectorMatrix[2u].xyz, _453);
                float3 _466 = float3(_457, _461, _465);
                float3 _577;
                float3 _578;
                float _579;
                if (((abs(_457) < 1.0) && (abs(_461) < 1.0)) && (abs(_465) < 1.0))
                {
                    float3 _477 = _466 * _466;
                    float3 _478 = _477.yzx;
                    float3 _479 = _477.zxy;
                    float3 _492 = (_466 * sqrt((float3(1.0) - ((_478 + _479) * 0.5)) + ((_478 * _479) * 0.3333333432674407958984375))) * 1.0;
                    float _498 = fast::clamp(fast::clamp(1.0 + dot(_492, -_492), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_427].attenuationParams)[1], 0.0, 1.0);
                    float _514 = (1.0 - _392) * (((_498 * _498) * (3.0 - (2.0 * _498))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_427].attenuationParams)[0]);
                    float _516 = float(Fwd_TiledLightsShadeInfo._m0[_427].resIndex & 65535u);
                    float4 _520 = float4(_232, _516);
                    float3 _530 = Fwd_TiledLightsShadeInfo._m0[_427].color.xyz * _514;
                    float3 _541 = fast::normalize(reflect(_353, _232));
                    float3 _547 = select((_453 + Fwd_TiledLightsShadeInfo._m0[_427].shadowMatrix[0u].xyz) / _541, (_453 + Fwd_TiledLightsShadeInfo._m0[_427].shadowMatrix[1u].xyz) / _541, _541 > float3(0.0));
                    float4 _560 = float4((-_453) + (_541 * precise::min(precise::min(_547.x, _547.y), _547.z)), _516);
                    float4 _564 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _560.xyz, uint(rint(_560.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_427].resIndex >> 24u) & 255u), _356)));
                    _577 = _387 + ((((float3(_564.xyz) * _365).xyz * _530) * _383) * Fwd_TiledLightsShadeInfo._m0[_427].color.w);
                    _578 = _390 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _520.xyz, uint(rint(_520.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_427].resIndex >> 16u) & 255u))).xyz).xyz * _530) * _376);
                    _579 = _392 + _514;
                }
                else
                {
                    _577 = _387;
                    _578 = _390;
                    _579 = _392;
                }
                _388 = _577;
                _391 = _578;
                _393 = _579;
            }
            else
            {
                _388 = _387;
                _391 = _390;
                _393 = _392;
            }
            _387 = _388;
            _390 = _391;
            _392 = _393;
            _394 = _395;
            _396 = _397;
            _398 = _399;
            continue;
        }
        float3 _583;
        float3 _585;
        _583 = _387;
        _585 = _390;
        uint _581;
        float3 _584;
        float3 _586;
        uint _588;
        int _590;
        uint _580 = _397;
        uint _587 = _399;
        int _589 = _395;
        for (;;)
        {
            if (_589 < 0)
            {
                break;
            }
            uint _613 = uint(_589) + (_587 * 32u);
            int _616 = int(Fwd_TiledLightsShadeInfo._m0[_613].lightType);
            float3 _627 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _628 = Fwd_TiledLightsShadeInfo._m0[_613].posRad.xyz - _627;
            float _631 = length(_628);
            if ((true && (_616 > 4)) && (_631 < Fwd_TiledLightsShadeInfo._m0[_613].posRad.w))
            {
                float3 _637 = fast::normalize(_628);
                float _646 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_613].posRad.w - _631) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_613].posRad.w), 0.0, 1.0);
                float _650 = 1.0 + (precise::max(_631 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_613].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_613].attenuationParams)[0]);
                float _653 = (_646 * _646) / (_650 * _650);
                float3 _654 = Fwd_TiledLightsShadeInfo._m0[_613].color.xyz * _653;
                float3 _751;
                bool _752;
                bool _753;
                if (_616 == 6)
                {
                    float3 _748;
                    bool _749;
                    bool _750;
                    if (_653 > 0.0)
                    {
                        float4 _712 = float4(_627, 1.0) * Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix;
                        float _713 = _712.w;
                        float2 _716 = _712.xy / float2(_713);
                        float _718 = _716.x;
                        float _719 = _716.y;
                        bool _725 = ((_713 < 0.0) || (precise::min(_718, _719) < 0.0)) || (precise::max(_718, _719) > 1.0);
                        float3 _742;
                        if (_725)
                        {
                            _742 = _654;
                        }
                        else
                        {
                            float3 _736 = float3(_718, _719, float(Fwd_TiledLightsShadeInfo._m0[_613].resIndex & 65535u));
                            _742 = _654 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _736.xy, uint(rint(_736.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_613].resIndex >> 16u) & 255u))).xxx;
                        }
                        _748 = _742;
                        _749 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_613].shadowParams)[0] > 0.0) ? true : false;
                        _750 = _725 ? true : false;
                    }
                    else
                    {
                        _748 = _654;
                        _749 = false;
                        _750 = false;
                    }
                    _751 = _748;
                    _752 = _749;
                    _753 = _750;
                }
                else
                {
                    bool _659 = _616 == 7;
                    bool _701;
                    if (_659)
                    {
                        float3 _662 = abs(_628);
                        float _663 = _662.x;
                        float _664 = _662.y;
                        float _666 = _662.z;
                        _701 = Fwd_TiledLightsShadeInfo._m0[_613].resIndex != uint((((int(_663 > _664) * int(_663 > _666)) * int(_628.x == _663)) + ((int(_663 <= _664) * int(_664 > _666)) * (2 + int(_628.y == _664)))) + ((int(_663 <= _666) * int(_664 <= _666)) * (4 + int(_628.z == _666))));
                    }
                    else
                    {
                        _701 = false;
                    }
                    _751 = _654;
                    _752 = _659 ? true : false;
                    _753 = _701;
                }
                float3 _1731;
                float3 _1732;
                if (!_753)
                {
                    float _772;
                    if (_752)
                    {
                        uint3 _767 = uint3(int3(int(_366.x), int(_366.y), int(Fwd_TiledLightsShadeInfo._m0[_613].shadowMaskIndex)));
                        _772 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_767.xy), uint(_767.z), 0u)).x;
                    }
                    else
                    {
                        _772 = 1.0;
                    }
                    float3 _773 = _751 * _772;
                    float _780 = fast::clamp(dot(_232, _637), 0.0, 1.0);
                    float3 _1724;
                    float3 _1725;
                    if (_616 == 8)
                    {
                        float _836 = float(Fwd_TiledLightsShadeInfo._m0[_613].resIndex & 65535u);
                        float3 _1722;
                        float3 _1723;
                        do
                        {
                            float3 _843 = float3(Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[0].z);
                            float3 _847 = float3(Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[1].z);
                            float3 _851 = float3(Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[2].z);
                            float3 _855 = float3(Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[3].z);
                            uint _857 = uint(Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[0].w);
                            bool _859 = Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[1].w != 0.0;
                            bool _861 = Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[2].w != 0.0;
                            float3 _871 = _843 - in.in_var_TEXCOORD3.xyz;
                            bool _873 = dot(_871, cross(_847 - _843, _855 - _843)) < 0.0;
                            bool _874 = !_859;
                            if (_873 && _874)
                            {
                                _1722 = float3(0.0);
                                _1723 = float3(0.0);
                                break;
                            }
                            float _880 = fast::clamp(dot(_232, _354), 0.0, 1.0);
                            float2 _885 = (float2(precise::max(_291, 0.0199999995529651641845703125), sqrt(1.0 - _880)) * 0.984375) + float2(0.0078125);
                            float4 _889 = LTCTex_1.sample(SampStateTrilinearClamp, _885, level(0.0));
                            float4 _893 = LTCTex_2.sample(SampStateTrilinearClamp, _885, level(0.0));
                            float3x3 _900 = float3x3(float3(_889.x, 0.0, _889.z), float3(0.0, 1.0, 0.0), float3(_889.y, 0.0, _889.w));
                            float3 _903 = fast::normalize(_354 - (_232 * _880));
                            float3 _904 = cross(_232, _903);
                            float3 _1712;
                            float3 _1713;
                            if (_857 == 1u)
                            {
                                float3x3 _1402 = float3x3(_903, _904, _232);
                                float3x3 _1403 = _1402 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1404 = _871 * _1403;
                                float3 _1405 = _847 - in.in_var_TEXCOORD3.xyz;
                                float3 _1406 = _1405 * _1403;
                                float3 _1407 = _851 - in.in_var_TEXCOORD3.xyz;
                                float3 _1409 = _855 - in.in_var_TEXCOORD3.xyz;
                                float3 _1410 = _1409 * _1403;
                                float3 _1453;
                                if (_861)
                                {
                                    float3 _1413 = _1406 - _1404;
                                    float3 _1414 = _1410 - _1404;
                                    float3 _1415 = cross(_1413, _1414);
                                    float _1416 = dot(_1415, _1415);
                                    float _1417 = dot(_1415, _1404);
                                    float3 _1421 = ((_1415 * _1417) / float3(_1416)) - _1404;
                                    float _1422 = dot(_1413, _1414);
                                    float _1424 = 1.0 / dot(_1413, _1413);
                                    float3 _1427 = _1414 - ((_1413 * _1422) * _1424);
                                    float _1430 = dot(_1427, _1421) / dot(_1427, _1427);
                                    float3 _1445 = float3(float2(0.125) + (float2((dot(_1413, _1421) * _1424) - ((_1422 * _1424) * _1430), _1430) * 0.75), _836);
                                    _1453 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1445.xy, uint(rint(_1445.z)), level(log(2048.0 * (abs(_1417) / powr(_1416, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1453 = float3(1.0);
                                }
                                float3 _1454 = fast::normalize(_1404);
                                float3 _1455 = fast::normalize(_1406);
                                float3 _1456 = fast::normalize(_1407 * _1403);
                                float3 _1457 = fast::normalize(_1410);
                                float _1458 = dot(_1454, _1455);
                                float _1459 = abs(_1458);
                                float _1467 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1459)) * _1459)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1459) * _1459));
                                float _1478 = dot(_1455, _1456);
                                float _1479 = abs(_1478);
                                float _1487 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1479)) * _1479)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1479) * _1479));
                                float _1499 = dot(_1456, _1457);
                                float _1500 = abs(_1499);
                                float _1508 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1500)) * _1500)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1500) * _1500));
                                float _1520 = dot(_1457, _1454);
                                float _1521 = abs(_1520);
                                float _1529 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1521)) * _1521)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1521) * _1521));
                                float3 _1540 = (((cross(_1454, _1455) * ((_1458 > 0.0) ? _1467 : ((0.5 * rsqrt(precise::max(1.0 - (_1458 * _1458), 1.0000000116860974230803549289703e-07))) - _1467))) + (cross(_1455, _1456) * ((_1478 > 0.0) ? _1487 : ((0.5 * rsqrt(precise::max(1.0 - (_1478 * _1478), 1.0000000116860974230803549289703e-07))) - _1487)))) + (cross(_1456, _1457) * ((_1499 > 0.0) ? _1508 : ((0.5 * rsqrt(precise::max(1.0 - (_1499 * _1499), 1.0000000116860974230803549289703e-07))) - _1508)))) + (cross(_1457, _1454) * ((_1520 > 0.0) ? _1529 : ((0.5 * rsqrt(precise::max(1.0 - (_1520 * _1520), 1.0000000116860974230803549289703e-07))) - _1529)));
                                float _1541 = length(_1540);
                                float _1542 = _1540.z;
                                float3x3 _1559 = _1402 * _900;
                                float3 _1560 = _871 * _1559;
                                float3 _1561 = _1405 * _1559;
                                float3 _1563 = _1409 * _1559;
                                float3 _1606;
                                if (_861)
                                {
                                    float3 _1566 = _1561 - _1560;
                                    float3 _1567 = _1563 - _1560;
                                    float3 _1568 = cross(_1566, _1567);
                                    float _1569 = dot(_1568, _1568);
                                    float _1570 = dot(_1568, _1560);
                                    float3 _1574 = ((_1568 * _1570) / float3(_1569)) - _1560;
                                    float _1575 = dot(_1566, _1567);
                                    float _1577 = 1.0 / dot(_1566, _1566);
                                    float3 _1580 = _1567 - ((_1566 * _1575) * _1577);
                                    float _1583 = dot(_1580, _1574) / dot(_1580, _1580);
                                    float3 _1598 = float3(float2(0.125) + (float2((dot(_1566, _1574) * _1577) - ((_1575 * _1577) * _1583), _1583) * 0.75), _836);
                                    _1606 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1598.xy, uint(rint(_1598.z)), level(log(2048.0 * (abs(_1570) / powr(_1569, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1606 = float3(1.0);
                                }
                                float3 _1607 = fast::normalize(_1560);
                                float3 _1608 = fast::normalize(_1561);
                                float3 _1609 = fast::normalize(_1407 * _1559);
                                float3 _1610 = fast::normalize(_1563);
                                float _1611 = dot(_1607, _1608);
                                float _1612 = abs(_1611);
                                float _1620 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1612)) * _1612)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1612) * _1612));
                                float _1631 = dot(_1608, _1609);
                                float _1632 = abs(_1631);
                                float _1640 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1632)) * _1632)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1632) * _1632));
                                float _1652 = dot(_1609, _1610);
                                float _1653 = abs(_1652);
                                float _1661 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1653)) * _1653)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1653) * _1653));
                                float _1673 = dot(_1610, _1607);
                                float _1674 = abs(_1673);
                                float _1682 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1674)) * _1674)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1674) * _1674));
                                float3 _1693 = (((cross(_1607, _1608) * ((_1611 > 0.0) ? _1620 : ((0.5 * rsqrt(precise::max(1.0 - (_1611 * _1611), 1.0000000116860974230803549289703e-07))) - _1620))) + (cross(_1608, _1609) * ((_1631 > 0.0) ? _1640 : ((0.5 * rsqrt(precise::max(1.0 - (_1631 * _1631), 1.0000000116860974230803549289703e-07))) - _1640)))) + (cross(_1609, _1610) * ((_1652 > 0.0) ? _1661 : ((0.5 * rsqrt(precise::max(1.0 - (_1652 * _1652), 1.0000000116860974230803549289703e-07))) - _1661)))) + (cross(_1610, _1607) * ((_1673 > 0.0) ? _1682 : ((0.5 * rsqrt(precise::max(1.0 - (_1673 * _1673), 1.0000000116860974230803549289703e-07))) - _1682)));
                                float _1694 = length(_1693);
                                float _1695 = _1693.z;
                                _1712 = float3(_1541 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_873 ? (-_1542) : _1542) / _1541) * 0.5) + 0.5, _1541) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1453;
                                _1713 = float3(_1694 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_873 ? (-_1695) : _1695) / _1694) * 0.5) + 0.5, _1694) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1606;
                            }
                            else
                            {
                                float3 _1400;
                                float3 _1401;
                                if (_857 == 2u)
                                {
                                    float3 _923;
                                    float3 _925;
                                    float3 _927;
                                    float3 _1162;
                                    do
                                    {
                                        float3x3 _916 = float3x3(_903, _904, _232);
                                        float3 _917 = _871 * _916;
                                        float3 _919 = (_847 - in.in_var_TEXCOORD3.xyz) * _916;
                                        float3 _921 = (_851 - in.in_var_TEXCOORD3.xyz) * _916;
                                        _923 = (_917 + _921) * 0.5;
                                        _925 = (_919 - _921) * 0.5;
                                        _927 = (_919 - _917) * 0.5;
                                        float3 _928 = _923 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _929 = _925 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _930 = _927 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _932 = dot(cross(_929, _930), _928);
                                        bool _933 = _932 < 9.9999999747524270787835121154785e-07;
                                        if (_874 && _933)
                                        {
                                            _1162 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_859 && _933) && (_932 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1162 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _943 = dot(_929, _929);
                                        float _944 = dot(_930, _930);
                                        float _945 = dot(_929, _930);
                                        float _947 = _943 * _944;
                                        float _1000;
                                        float _1001;
                                        float3 _1002;
                                        float3 _1003;
                                        if ((abs(_945) / sqrt(_947)) > 0.001000000047497451305389404296875)
                                        {
                                            float _960 = _943 + _944;
                                            float _965 = 2.0 * sqrt(((-_945) * _945) + _947);
                                            float _968 = 0.5 * sqrt(_960 - _965);
                                            float _971 = 0.5 * sqrt(_960 + _965);
                                            float _972 = _968 + _971;
                                            float _973 = _968 - _971;
                                            float _974 = _972 * _972;
                                            float _975 = _973 * _973;
                                            float3 _994;
                                            float3 _995;
                                            if (_943 > _944)
                                            {
                                                float3 _987 = _929 * _945;
                                                _994 = _987 + (_930 * (_975 - _943));
                                                _995 = _987 + (_930 * (_974 - _943));
                                            }
                                            else
                                            {
                                                float3 _980 = _930 * _945;
                                                _994 = _980 + (_929 * (_975 - _944));
                                                _995 = _980 + (_929 * (_974 - _944));
                                            }
                                            _1000 = 1.0 / _975;
                                            _1001 = 1.0 / _974;
                                            _1002 = fast::normalize(_994);
                                            _1003 = fast::normalize(_995);
                                        }
                                        else
                                        {
                                            float _954 = 1.0 / _943;
                                            float _955 = 1.0 / _944;
                                            _1000 = _955;
                                            _1001 = _954;
                                            _1002 = _930 * sqrt(_955);
                                            _1003 = _929 * sqrt(_954);
                                        }
                                        float3 _1004 = cross(_1003, _1002);
                                        float3 _1010;
                                        if (dot(_928, _1004) < 0.0)
                                        {
                                            _1010 = _1004 * (-1.0);
                                        }
                                        else
                                        {
                                            _1010 = _1004;
                                        }
                                        float _1011 = dot(_1010, _928);
                                        float _1013 = dot(_1003, _928) / _1011;
                                        float _1015 = dot(_1002, _928) / _1011;
                                        float _1016 = _1011 * _1011;
                                        float _1017 = _1001 * _1016;
                                        float _1018 = _1000 * _1016;
                                        float _1019 = _1017 * _1018;
                                        float _1021 = 1.0 + (_1013 * _1013);
                                        float _1022 = _1015 * _1015;
                                        float4 _1032 = float4(_1019, ((_1019 * (_1021 + _1022)) - _1017) - _1018, (1.0 - (_1017 * _1021)) - (_1018 * (1.0 + _1022)), 1.0);
                                        float2 _1034 = _1032.yz * float2(0.3333333432674407958984375);
                                        float _1036 = _1034.y;
                                        float _1037 = _1034.x;
                                        float _1038 = -_1036;
                                        float _1040 = (_1038 * _1036) + _1037;
                                        float _1041 = -_1037;
                                        float _1043 = (_1041 * _1036) + _1019;
                                        float _1046 = dot(float2(_1036, _1041), float4(_1032.x, _1034.x, _1034.y, _1032.w).xy);
                                        float _1056 = sqrt(dot(float2(4.0 * _1040, -_1043), float3(_1040, _1043, _1046).zy));
                                        float _1059 = precise::atan2(_1056, -((((-2.0) * _1036) * _1040) + _1043)) * 0.3333333432674407958984375;
                                        float _1062 = 2.0 * sqrt(-_1040);
                                        float _1064 = _1062 * cos(_1059);
                                        float _1067 = _1062 * cos(_1059 + 2.0943334102630615234375);
                                        float _1072 = (((_1064 + _1067) > (2.0 * _1036)) ? _1064 : _1067) - _1036;
                                        float _1073 = -_1019;
                                        float _1075 = 2.0 * _1037;
                                        float _1081 = precise::atan2(_1019 * _1056, -((_1073 * _1043) + (_1075 * _1046))) * 0.3333333432674407958984375;
                                        float _1084 = 2.0 * sqrt(-_1046);
                                        float _1086 = _1084 * cos(_1081);
                                        float _1089 = _1084 * cos(_1081 + 2.0943334102630615234375);
                                        float _1093 = (((_1086 + _1089) < _1075) ? _1086 : _1089) + _1037;
                                        float _1096 = ((-_1072) * _1093) - _1073;
                                        float _1104 = _1073 / _1093;
                                        float _1105 = ((_1037 * _1096) - (_1036 * (_1072 * _1073))) / ((_1038 * _1096) + (_1037 * _1093));
                                        float3 _1106 = float3(_1104, _1105, _1072);
                                        float3 _1121;
                                        if ((_1104 < _1105) && (_1104 < _1072))
                                        {
                                            _1121 = _1106.yxz;
                                        }
                                        else
                                        {
                                            float3 _1119;
                                            if ((_1072 < _1104) && (_1072 < _1105))
                                            {
                                                _1119 = _1106.xzy;
                                            }
                                            else
                                            {
                                                _1119 = _1106;
                                            }
                                            _1121 = _1119;
                                        }
                                        float _1136 = -_1121.y;
                                        float _1138 = sqrt(_1136 / _1121.z);
                                        float _1140 = sqrt(_1136 / _1121.x);
                                        float _1148 = (_1138 * _1140) * rsqrt((1.0 + (_1138 * _1138)) * (1.0 + (_1140 * _1140)));
                                        _1162 = float3(_1148 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1017 * _1013) / (_1017 - _1121.y), (_1018 * _1015) / (_1018 - _1121.y), 1.0) * transpose(float3x3(_1003, _1002, _1010))).z * 0.5) + 0.5, _1148) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1399;
                                    do
                                    {
                                        float3 _1165 = _923 * _900;
                                        float3 _1166 = _925 * _900;
                                        float3 _1167 = _927 * _900;
                                        float _1169 = dot(cross(_1166, _1167), _1165);
                                        bool _1170 = _1169 < 9.9999999747524270787835121154785e-07;
                                        if (_874 && _1170)
                                        {
                                            _1399 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_859 && _1170) && (_1169 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1399 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1180 = dot(_1166, _1166);
                                        float _1181 = dot(_1167, _1167);
                                        float _1182 = dot(_1166, _1167);
                                        float _1184 = _1180 * _1181;
                                        float _1237;
                                        float _1238;
                                        float3 _1239;
                                        float3 _1240;
                                        if ((abs(_1182) / sqrt(_1184)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1197 = _1180 + _1181;
                                            float _1202 = 2.0 * sqrt(((-_1182) * _1182) + _1184);
                                            float _1205 = 0.5 * sqrt(_1197 - _1202);
                                            float _1208 = 0.5 * sqrt(_1197 + _1202);
                                            float _1209 = _1205 + _1208;
                                            float _1210 = _1205 - _1208;
                                            float _1211 = _1209 * _1209;
                                            float _1212 = _1210 * _1210;
                                            float3 _1231;
                                            float3 _1232;
                                            if (_1180 > _1181)
                                            {
                                                float3 _1224 = _1166 * _1182;
                                                _1231 = _1224 + (_1167 * (_1212 - _1180));
                                                _1232 = _1224 + (_1167 * (_1211 - _1180));
                                            }
                                            else
                                            {
                                                float3 _1217 = _1167 * _1182;
                                                _1231 = _1217 + (_1166 * (_1212 - _1181));
                                                _1232 = _1217 + (_1166 * (_1211 - _1181));
                                            }
                                            _1237 = 1.0 / _1212;
                                            _1238 = 1.0 / _1211;
                                            _1239 = fast::normalize(_1231);
                                            _1240 = fast::normalize(_1232);
                                        }
                                        else
                                        {
                                            float _1191 = 1.0 / _1180;
                                            float _1192 = 1.0 / _1181;
                                            _1237 = _1192;
                                            _1238 = _1191;
                                            _1239 = _1167 * sqrt(_1192);
                                            _1240 = _1166 * sqrt(_1191);
                                        }
                                        float3 _1241 = cross(_1240, _1239);
                                        float3 _1247;
                                        if (dot(_1165, _1241) < 0.0)
                                        {
                                            _1247 = _1241 * (-1.0);
                                        }
                                        else
                                        {
                                            _1247 = _1241;
                                        }
                                        float _1248 = dot(_1247, _1165);
                                        float _1250 = dot(_1240, _1165) / _1248;
                                        float _1252 = dot(_1239, _1165) / _1248;
                                        float _1253 = _1248 * _1248;
                                        float _1254 = _1238 * _1253;
                                        float _1255 = _1237 * _1253;
                                        float _1256 = _1254 * _1255;
                                        float _1258 = 1.0 + (_1250 * _1250);
                                        float _1259 = _1252 * _1252;
                                        float4 _1269 = float4(_1256, ((_1256 * (_1258 + _1259)) - _1254) - _1255, (1.0 - (_1254 * _1258)) - (_1255 * (1.0 + _1259)), 1.0);
                                        float2 _1271 = _1269.yz * float2(0.3333333432674407958984375);
                                        float _1275 = -_1271.y;
                                        float _1277 = (_1275 * _1271.y) + _1271.x;
                                        float _1278 = -_1271.x;
                                        float _1280 = (_1278 * _1271.y) + _1256;
                                        float _1283 = dot(float2(_1271.y, _1278), float4(_1269.x, _1271.x, _1271.y, _1269.w).xy);
                                        float _1293 = sqrt(dot(float2(4.0 * _1277, -_1280), float3(_1277, _1280, _1283).zy));
                                        float _1296 = precise::atan2(_1293, -((((-2.0) * _1271.y) * _1277) + _1280)) * 0.3333333432674407958984375;
                                        float _1299 = 2.0 * sqrt(-_1277);
                                        float _1301 = _1299 * cos(_1296);
                                        float _1304 = _1299 * cos(_1296 + 2.0943334102630615234375);
                                        float _1309 = (((_1301 + _1304) > (2.0 * _1271.y)) ? _1301 : _1304) - _1271.y;
                                        float _1310 = -_1256;
                                        float _1312 = 2.0 * _1271.x;
                                        float _1318 = precise::atan2(_1256 * _1293, -((_1310 * _1280) + (_1312 * _1283))) * 0.3333333432674407958984375;
                                        float _1321 = 2.0 * sqrt(-_1283);
                                        float _1323 = _1321 * cos(_1318);
                                        float _1326 = _1321 * cos(_1318 + 2.0943334102630615234375);
                                        float _1330 = (((_1323 + _1326) < _1312) ? _1323 : _1326) + _1271.x;
                                        float _1333 = ((-_1309) * _1330) - _1310;
                                        float _1341 = _1310 / _1330;
                                        float _1342 = ((_1271.x * _1333) - (_1271.y * (_1309 * _1310))) / ((_1275 * _1333) + (_1271.x * _1330));
                                        float3 _1343 = float3(_1341, _1342, _1309);
                                        float3 _1358;
                                        if ((_1341 < _1342) && (_1341 < _1309))
                                        {
                                            _1358 = _1343.yxz;
                                        }
                                        else
                                        {
                                            float3 _1356;
                                            if ((_1309 < _1341) && (_1309 < _1342))
                                            {
                                                _1356 = _1343.xzy;
                                            }
                                            else
                                            {
                                                _1356 = _1343;
                                            }
                                            _1358 = _1356;
                                        }
                                        float _1373 = -_1358.y;
                                        float _1375 = sqrt(_1373 / _1358.z);
                                        float _1377 = sqrt(_1373 / _1358.x);
                                        float _1385 = (_1375 * _1377) * rsqrt((1.0 + (_1375 * _1375)) * (1.0 + (_1377 * _1377)));
                                        _1399 = float3(_1385 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1254 * _1250) / (_1254 - _1358.y), (_1255 * _1252) / (_1255 - _1358.y), 1.0) * transpose(float3x3(_1240, _1239, _1247))).z * 0.5) + 0.5, _1385) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1400 = _1162;
                                    _1401 = _1399;
                                }
                                else
                                {
                                    _1400 = float3(0.0);
                                    _1401 = float3(0.0);
                                }
                                _1712 = _1400;
                                _1713 = _1401;
                            }
                            _1722 = _1712;
                            _1723 = _1713 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_613].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _232), 0.0, 1.0)) * _893.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _893.y));
                            break;
                        } while(false);
                        _1724 = _1722;
                        _1725 = _1723;
                    }
                    else
                    {
                        float3 _786 = fast::normalize(_247 + _637);
                        float3 _789 = float3(_780);
                        float3 _790 = float3(fast::clamp(dot(_247, _786), 0.0, 1.0));
                        float3 _794 = _266 + (((_790 * 2.0) * _790) * _252);
                        float _795 = _794.x;
                        float3 _796 = float3(1.0) - _789;
                        float _797 = _796.x;
                        float3 _808;
                        _808.x = (_789 * ((mix(1.0, _795, (((_797 * _797) * _797) * _797) * _797) * mix(1.0, _795, _284)) * _265)).x;
                        float _810 = fast::clamp(dot(_232, _786), 0.0, 1.0);
                        float _814 = (((_810 * _293) - _810) * _810) + 1.0;
                        _1724 = _808;
                        _1725 = (mix(PER_MATERIAL.MatSpecColor.xyz, _322, float3(powr(1.0 - fast::clamp(dot(_637, _786), 0.0, 1.0), 5.0))) * ((_293 / (_814 * _814)) * (0.5 / ((_780 * _307) + (_259 * sqrt(((((-_780) * _293) + _780) * _780) + _293)))))) * _780;
                    }
                    _1731 = _583 + (_1725 * _773);
                    _1732 = _585 + (_773 * _1724.x);
                }
                else
                {
                    _1731 = _583;
                    _1732 = _585;
                }
                _584 = _1731;
                _586 = _1732;
            }
            else
            {
                _584 = _583;
                _586 = _585;
            }
            _581 = _580;
            _588 = _587;
            int _1735;
            uint _1737;
            uint _1738;
            int _1734 = _589;
            for (;;)
            {
                if (_588 < 8u)
                {
                    _1735 = int(spvFindLSB(_581 & uint((_1734 < 31) ? (~((1 << ((_1734 + 1) & 31)) - 1)) : 0)));
                    if (_1735 >= 0)
                    {
                        _590 = _1735;
                        break;
                    }
                    _1738 = _588 + 1u;
                    _1737 = Fwd_TileLightMask._m0[_1738 + _352];
                    _1734 = _1735;
                    _581 = _1737;
                    _588 = _1738;
                    continue;
                }
                else
                {
                    _590 = _1734;
                    break;
                }
            }
            _580 = _581;
            _583 = _584;
            _585 = _586;
            _587 = _588;
            _589 = _590;
            continue;
        }
        float3 _601 = ((_585 * ((PER_MATERIAL.MatDifColor.xyz * _226.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _583) + _196;
        float4 _602 = float4(_601.x, _601.y, _601.z, float4(0.0).w);
        _602.w = PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w;
        _1757 = float4(_602.x, _602.y, _602.z, _602.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1757;
    return out;
}

