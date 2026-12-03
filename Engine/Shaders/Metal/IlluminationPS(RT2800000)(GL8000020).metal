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

constant float3 _157 = {};
constant float3 _158 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1773;
    do
    {
        float3 _173 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _175 = dot(_173, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _199;
        if (_175)
        {
            float4 _184 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _185 = _184.xyz;
            _199 = _173 * precise::max((_185 * powr(precise::max(dot(_185, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.x - 1.0)).xyz * _184.w, float3(0.0)).xyz;
        }
        else
        {
            _199 = _173;
        }
        if (_175 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1773 = float4(_199.x, _199.y, _199.z, float4(0.0).w);
            break;
        }
        float4 _218 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _219 = float3(_218.y, _218.x, _157.z);
        float2 _220 = _218.yx;
        _219.z = sqrt(fast::clamp(1.0 + dot(_220, -_220), 0.0, 1.0));
        float4 _233 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _235 = PER_MATERIAL.MatSpecColor.w * _233.x;
        float4 _241 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _248 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _219);
        float2 _253 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _258 = _253 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _261 = int(_258.x);
        int _262 = int(_258.y);
        int3 _264 = int4(_261, _262, 0, 0).xyz;
        float3 _275 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_264.xy), uint(_264.z), 0).x);
        float3 _277 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _279 = fast::clamp(dot(_248, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _281 = 1.0 - precise::min(_235, 1.0);
        float _282 = _281 * _281;
        float3 _284 = fast::normalize(_277 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _288 = abs(dot(_248, _277));
        float _289 = _288 + 9.9999997473787516355514526367188e-06;
        float3 _290 = float3(_279);
        float3 _292 = float3(fast::clamp(dot(_277, _284), 0.0, 1.0));
        float _295 = mix(1.0, 0.662251651287078857421875, _282);
        float3 _296 = float3(0.5 * _282);
        float3 _300 = _296 + (((_292 * 2.0) * _292) * _282);
        float _301 = _300.x;
        float3 _302 = float3(1.0) - _290;
        float _303 = _302.x;
        float3 _309 = float3(1.0) - precise::max(float3(_289), float3(0.100000001490116119384765625));
        float _310 = _309.x;
        float _314 = (((_310 * _310) * _310) * _310) * _310;
        float _320 = 1.0 - _235;
        float _321 = _320 * _320;
        float _322 = precise::max(_321, 0.001000000047497451305389404296875);
        float _323 = _322 * _322;
        float _325 = fast::clamp(dot(_248, _284), 0.0, 1.0);
        float _329 = (((_325 * _323) - _325) * _325) + 1.0;
        float _337 = sqrt((((((-9.9999997473787516355514526367188e-06) - _288) * _323) + _289) * _289) + _323);
        float3 _352 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _366 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _368 = _366.x;
        uint _379 = ((uint(_253.y * float(_366.y)) * _368) + uint(_253.x * float(_368))) * 8u;
        float3 _380 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _381 = -_380;
        float _383 = 6.0 - (_235 * 6.0);
        float _385 = fast::clamp(dot(_381, _248), 0.0, 1.0);
        float4 _389 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_385, _235), level(0.0));
        float3 _392 = mix(_389.xxx, _389.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _395 = Fwd_RandomRotations.read(uint2(uint2(_258)), 0u);
        float _396 = _395.w;
        float _398 = fast::clamp(1.0 - _396, 0.0, 1.0);
        float _401 = fast::clamp(1.0 - (_396 * 1.5), 0.0, 1.0);
        float _402 = _398 * _398;
        float _404 = precise::max(_401 * _401, 0.300000011920928955078125);
        float _409 = fast::clamp((powr(_385 + _404, _235) - 1.0) + _404, 0.0, 1.0);
        float3 _413;
        float3 _416;
        _413 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _352, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _284), 0.0, 1.0), 5.0))) * ((_323 / (_329 * _329)) * (0.5 / ((_279 * _337) + (_289 * sqrt(((((-_279) * _323) + _279) * _279) + _323)))))) * _279) * _275;
        _416 = _275 * (_290 * ((mix(1.0, _301, (((_303 * _303) * _303) * _303) * _303) * mix(1.0, _301, _314)) * _295)).x;
        float3 _414;
        float3 _417;
        float _419;
        int _421;
        uint _423;
        uint _425;
        int _428;
        float _418 = 0.0;
        int _420 = -1;
        uint _422 = Fwd_TileLightMask._m0[_379];
        uint _424 = 0u;
        for (;;)
        {
            _428 = _420;
            _423 = _422;
            _425 = _424;
            int _429;
            uint _431;
            uint _432;
            for (;;)
            {
                if (_425 < 8u)
                {
                    _429 = int(spvFindLSB(_423 & uint((_428 < 31) ? (~((1 << ((_428 + 1) & 31)) - 1)) : 0)));
                    if (_429 >= 0)
                    {
                        _421 = _429;
                        break;
                    }
                    _432 = _425 + 1u;
                    _431 = Fwd_TileLightMask._m0[_432 + _379];
                    _428 = _429;
                    _423 = _431;
                    _425 = _432;
                    continue;
                }
                else
                {
                    _421 = _428;
                    break;
                }
            }
            uint _453 = uint(_421) + (_425 * 32u);
            int _456 = int(Fwd_TiledLightsShadeInfo._m0[_453].lightType);
            if ((_421 < 0) || (_456 > 4))
            {
                break;
            }
            if (((_456 == 1) && (_418 < 1.0)) && true)
            {
                float3 _479 = Fwd_TiledLightsShadeInfo._m0[_453].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _483 = dot(Fwd_TiledLightsShadeInfo._m0[_453].projectorMatrix[0u].xyz, _479);
                float _487 = dot(Fwd_TiledLightsShadeInfo._m0[_453].projectorMatrix[1u].xyz, _479);
                float _491 = dot(Fwd_TiledLightsShadeInfo._m0[_453].projectorMatrix[2u].xyz, _479);
                float3 _492 = float3(_483, _487, _491);
                float3 _603;
                float3 _604;
                float _605;
                if (((abs(_483) < 1.0) && (abs(_487) < 1.0)) && (abs(_491) < 1.0))
                {
                    float3 _503 = _492 * _492;
                    float3 _504 = _503.yzx;
                    float3 _505 = _503.zxy;
                    float3 _518 = (_492 * sqrt((float3(1.0) - ((_504 + _505) * 0.5)) + ((_504 * _505) * 0.3333333432674407958984375))) * 1.0;
                    float _524 = fast::clamp(fast::clamp(1.0 + dot(_518, -_518), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_453].attenuationParams)[1], 0.0, 1.0);
                    float _540 = (1.0 - _418) * (((_524 * _524) * (3.0 - (2.0 * _524))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_453].attenuationParams)[0]);
                    float _542 = float(Fwd_TiledLightsShadeInfo._m0[_453].resIndex & 65535u);
                    float4 _546 = float4(_248, _542);
                    float3 _556 = Fwd_TiledLightsShadeInfo._m0[_453].color.xyz * _540;
                    float3 _567 = fast::normalize(reflect(_380, _248));
                    float3 _573 = select((_479 + Fwd_TiledLightsShadeInfo._m0[_453].shadowMatrix[0u].xyz) / _567, (_479 + Fwd_TiledLightsShadeInfo._m0[_453].shadowMatrix[1u].xyz) / _567, _567 > float3(0.0));
                    float4 _586 = float4((-_479) + (_567 * precise::min(precise::min(_573.x, _573.y), _573.z)), _542);
                    float4 _590 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _586.xyz, uint(rint(_586.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_453].resIndex >> 24u) & 255u), _383)));
                    _603 = _413 + ((((float3(_590.xyz) * _392).xyz * _556) * _409) * Fwd_TiledLightsShadeInfo._m0[_453].color.w);
                    _604 = _416 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _546.xyz, uint(rint(_546.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_453].resIndex >> 16u) & 255u))).xyz).xyz * _556) * _402);
                    _605 = _418 + _540;
                }
                else
                {
                    _603 = _413;
                    _604 = _416;
                    _605 = _418;
                }
                _414 = _603;
                _417 = _604;
                _419 = _605;
            }
            else
            {
                _414 = _413;
                _417 = _416;
                _419 = _418;
            }
            _413 = _414;
            _416 = _417;
            _418 = _419;
            _420 = _421;
            _422 = _423;
            _424 = _425;
            continue;
        }
        float3 _609;
        float3 _611;
        _609 = _413;
        _611 = _416;
        uint _607;
        float3 _610;
        float3 _612;
        uint _614;
        int _616;
        uint _606 = _423;
        uint _613 = _425;
        int _615 = _421;
        for (;;)
        {
            if (_615 < 0)
            {
                break;
            }
            uint _633 = uint(_615) + (_613 * 32u);
            int _636 = int(Fwd_TiledLightsShadeInfo._m0[_633].lightType);
            float3 _647 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _648 = Fwd_TiledLightsShadeInfo._m0[_633].posRad.xyz - _647;
            float _651 = length(_648);
            if ((true && (_636 > 4)) && (_651 < Fwd_TiledLightsShadeInfo._m0[_633].posRad.w))
            {
                float3 _657 = fast::normalize(_648);
                float _666 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_633].posRad.w - _651) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_633].posRad.w), 0.0, 1.0);
                float _670 = 1.0 + (precise::max(_651 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_633].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_633].attenuationParams)[0]);
                float _673 = (_666 * _666) / (_670 * _670);
                float3 _674 = Fwd_TiledLightsShadeInfo._m0[_633].color.xyz * _673;
                float3 _771;
                bool _772;
                bool _773;
                if (_636 == 6)
                {
                    float3 _768;
                    bool _769;
                    bool _770;
                    if (_673 > 0.0)
                    {
                        float4 _732 = float4(_647, 1.0) * Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix;
                        float _733 = _732.w;
                        float2 _736 = _732.xy / float2(_733);
                        float _738 = _736.x;
                        float _739 = _736.y;
                        bool _745 = ((_733 < 0.0) || (precise::min(_738, _739) < 0.0)) || (precise::max(_738, _739) > 1.0);
                        float3 _762;
                        if (_745)
                        {
                            _762 = _674;
                        }
                        else
                        {
                            float3 _756 = float3(_738, _739, float(Fwd_TiledLightsShadeInfo._m0[_633].resIndex & 65535u));
                            _762 = _674 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _756.xy, uint(rint(_756.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_633].resIndex >> 16u) & 255u))).xxx;
                        }
                        _768 = _762;
                        _769 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_633].shadowParams)[0] > 0.0) ? true : false;
                        _770 = _745 ? true : false;
                    }
                    else
                    {
                        _768 = _674;
                        _769 = false;
                        _770 = false;
                    }
                    _771 = _768;
                    _772 = _769;
                    _773 = _770;
                }
                else
                {
                    bool _679 = _636 == 7;
                    bool _721;
                    if (_679)
                    {
                        float3 _682 = abs(_648);
                        float _683 = _682.x;
                        float _684 = _682.y;
                        float _686 = _682.z;
                        _721 = Fwd_TiledLightsShadeInfo._m0[_633].resIndex != uint((((int(_683 > _684) * int(_683 > _686)) * int(_648.x == _683)) + ((int(_683 <= _684) * int(_684 > _686)) * (2 + int(_648.y == _684)))) + ((int(_683 <= _686) * int(_684 <= _686)) * (4 + int(_648.z == _686))));
                    }
                    else
                    {
                        _721 = false;
                    }
                    _771 = _674;
                    _772 = _679 ? true : false;
                    _773 = _721;
                }
                float3 _1747;
                float3 _1748;
                if (!_773)
                {
                    float _788;
                    if (_772)
                    {
                        uint3 _783 = uint3(int3(_261, _262, int(Fwd_TiledLightsShadeInfo._m0[_633].shadowMaskIndex)));
                        _788 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_783.xy), uint(_783.z), 0u)).x;
                    }
                    else
                    {
                        _788 = 1.0;
                    }
                    float3 _789 = _771 * _788;
                    float _796 = fast::clamp(dot(_248, _657), 0.0, 1.0);
                    float3 _1740;
                    float3 _1741;
                    if (_636 == 8)
                    {
                        float _852 = float(Fwd_TiledLightsShadeInfo._m0[_633].resIndex & 65535u);
                        float3 _1738;
                        float3 _1739;
                        do
                        {
                            float3 _859 = float3(Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[0].z);
                            float3 _863 = float3(Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[1].z);
                            float3 _867 = float3(Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[2].z);
                            float3 _871 = float3(Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[3].z);
                            uint _873 = uint(Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[0].w);
                            bool _875 = Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[1].w != 0.0;
                            bool _877 = Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[2].w != 0.0;
                            float3 _887 = _859 - in.in_var_TEXCOORD3.xyz;
                            bool _889 = dot(_887, cross(_863 - _859, _871 - _859)) < 0.0;
                            bool _890 = !_875;
                            if (_889 && _890)
                            {
                                _1738 = float3(0.0);
                                _1739 = float3(0.0);
                                break;
                            }
                            float _896 = fast::clamp(dot(_248, _381), 0.0, 1.0);
                            float2 _901 = (float2(precise::max(_321, 0.0199999995529651641845703125), sqrt(1.0 - _896)) * 0.984375) + float2(0.0078125);
                            float4 _905 = LTCTex_1.sample(SampStateTrilinearClamp, _901, level(0.0));
                            float4 _909 = LTCTex_2.sample(SampStateTrilinearClamp, _901, level(0.0));
                            float3x3 _916 = float3x3(float3(_905.x, 0.0, _905.z), float3(0.0, 1.0, 0.0), float3(_905.y, 0.0, _905.w));
                            float3 _919 = fast::normalize(_381 - (_248 * _896));
                            float3 _920 = cross(_248, _919);
                            float3 _1728;
                            float3 _1729;
                            if (_873 == 1u)
                            {
                                float3x3 _1418 = float3x3(_919, _920, _248);
                                float3x3 _1419 = _1418 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1420 = _887 * _1419;
                                float3 _1421 = _863 - in.in_var_TEXCOORD3.xyz;
                                float3 _1422 = _1421 * _1419;
                                float3 _1423 = _867 - in.in_var_TEXCOORD3.xyz;
                                float3 _1425 = _871 - in.in_var_TEXCOORD3.xyz;
                                float3 _1426 = _1425 * _1419;
                                float3 _1469;
                                if (_877)
                                {
                                    float3 _1429 = _1422 - _1420;
                                    float3 _1430 = _1426 - _1420;
                                    float3 _1431 = cross(_1429, _1430);
                                    float _1432 = dot(_1431, _1431);
                                    float _1433 = dot(_1431, _1420);
                                    float3 _1437 = ((_1431 * _1433) / float3(_1432)) - _1420;
                                    float _1438 = dot(_1429, _1430);
                                    float _1440 = 1.0 / dot(_1429, _1429);
                                    float3 _1443 = _1430 - ((_1429 * _1438) * _1440);
                                    float _1446 = dot(_1443, _1437) / dot(_1443, _1443);
                                    float3 _1461 = float3(float2(0.125) + (float2((dot(_1429, _1437) * _1440) - ((_1438 * _1440) * _1446), _1446) * 0.75), _852);
                                    _1469 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1461.xy, uint(rint(_1461.z)), level(log(2048.0 * (abs(_1433) / powr(_1432, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1469 = float3(1.0);
                                }
                                float3 _1470 = fast::normalize(_1420);
                                float3 _1471 = fast::normalize(_1422);
                                float3 _1472 = fast::normalize(_1423 * _1419);
                                float3 _1473 = fast::normalize(_1426);
                                float _1474 = dot(_1470, _1471);
                                float _1475 = abs(_1474);
                                float _1483 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1475)) * _1475)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1475) * _1475));
                                float _1494 = dot(_1471, _1472);
                                float _1495 = abs(_1494);
                                float _1503 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1495)) * _1495)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1495) * _1495));
                                float _1515 = dot(_1472, _1473);
                                float _1516 = abs(_1515);
                                float _1524 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1516)) * _1516)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1516) * _1516));
                                float _1536 = dot(_1473, _1470);
                                float _1537 = abs(_1536);
                                float _1545 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1537)) * _1537)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1537) * _1537));
                                float3 _1556 = (((cross(_1470, _1471) * ((_1474 > 0.0) ? _1483 : ((0.5 * rsqrt(precise::max(1.0 - (_1474 * _1474), 1.0000000116860974230803549289703e-07))) - _1483))) + (cross(_1471, _1472) * ((_1494 > 0.0) ? _1503 : ((0.5 * rsqrt(precise::max(1.0 - (_1494 * _1494), 1.0000000116860974230803549289703e-07))) - _1503)))) + (cross(_1472, _1473) * ((_1515 > 0.0) ? _1524 : ((0.5 * rsqrt(precise::max(1.0 - (_1515 * _1515), 1.0000000116860974230803549289703e-07))) - _1524)))) + (cross(_1473, _1470) * ((_1536 > 0.0) ? _1545 : ((0.5 * rsqrt(precise::max(1.0 - (_1536 * _1536), 1.0000000116860974230803549289703e-07))) - _1545)));
                                float _1557 = length(_1556);
                                float3x3 _1575 = _1418 * _916;
                                float3 _1576 = _887 * _1575;
                                float3 _1577 = _1421 * _1575;
                                float3 _1579 = _1425 * _1575;
                                float3 _1622;
                                if (_877)
                                {
                                    float3 _1582 = _1577 - _1576;
                                    float3 _1583 = _1579 - _1576;
                                    float3 _1584 = cross(_1582, _1583);
                                    float _1585 = dot(_1584, _1584);
                                    float _1586 = dot(_1584, _1576);
                                    float3 _1590 = ((_1584 * _1586) / float3(_1585)) - _1576;
                                    float _1591 = dot(_1582, _1583);
                                    float _1593 = 1.0 / dot(_1582, _1582);
                                    float3 _1596 = _1583 - ((_1582 * _1591) * _1593);
                                    float _1599 = dot(_1596, _1590) / dot(_1596, _1596);
                                    float3 _1614 = float3(float2(0.125) + (float2((dot(_1582, _1590) * _1593) - ((_1591 * _1593) * _1599), _1599) * 0.75), _852);
                                    _1622 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1614.xy, uint(rint(_1614.z)), level(log(2048.0 * (abs(_1586) / powr(_1585, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1622 = float3(1.0);
                                }
                                float3 _1623 = fast::normalize(_1576);
                                float3 _1624 = fast::normalize(_1577);
                                float3 _1625 = fast::normalize(_1423 * _1575);
                                float3 _1626 = fast::normalize(_1579);
                                float _1627 = dot(_1623, _1624);
                                float _1628 = abs(_1627);
                                float _1636 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1628)) * _1628)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1628) * _1628));
                                float _1647 = dot(_1624, _1625);
                                float _1648 = abs(_1647);
                                float _1656 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1648)) * _1648)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1648) * _1648));
                                float _1668 = dot(_1625, _1626);
                                float _1669 = abs(_1668);
                                float _1677 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1669)) * _1669)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1669) * _1669));
                                float _1689 = dot(_1626, _1623);
                                float _1690 = abs(_1689);
                                float _1698 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1690)) * _1690)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1690) * _1690));
                                float3 _1709 = (((cross(_1623, _1624) * ((_1627 > 0.0) ? _1636 : ((0.5 * rsqrt(precise::max(1.0 - (_1627 * _1627), 1.0000000116860974230803549289703e-07))) - _1636))) + (cross(_1624, _1625) * ((_1647 > 0.0) ? _1656 : ((0.5 * rsqrt(precise::max(1.0 - (_1647 * _1647), 1.0000000116860974230803549289703e-07))) - _1656)))) + (cross(_1625, _1626) * ((_1668 > 0.0) ? _1677 : ((0.5 * rsqrt(precise::max(1.0 - (_1668 * _1668), 1.0000000116860974230803549289703e-07))) - _1677)))) + (cross(_1626, _1623) * ((_1689 > 0.0) ? _1698 : ((0.5 * rsqrt(precise::max(1.0 - (_1689 * _1689), 1.0000000116860974230803549289703e-07))) - _1698)));
                                float _1710 = length(_1709);
                                float _1711 = _1709.z;
                                _1728 = float3(_1557 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_889 ? (-_1556.z) : _1556.z) / _1557) * 0.5) + 0.5, _1557) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1469;
                                _1729 = float3(_1710 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_889 ? (-_1711) : _1711) / _1710) * 0.5) + 0.5, _1710) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1622;
                            }
                            else
                            {
                                float3 _1416;
                                float3 _1417;
                                if (_873 == 2u)
                                {
                                    float3 _939;
                                    float3 _941;
                                    float3 _943;
                                    float3 _1178;
                                    do
                                    {
                                        float3x3 _932 = float3x3(_919, _920, _248);
                                        float3 _933 = _887 * _932;
                                        float3 _935 = (_863 - in.in_var_TEXCOORD3.xyz) * _932;
                                        float3 _937 = (_867 - in.in_var_TEXCOORD3.xyz) * _932;
                                        _939 = (_933 + _937) * 0.5;
                                        _941 = (_935 - _937) * 0.5;
                                        _943 = (_935 - _933) * 0.5;
                                        float3 _944 = _939 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _945 = _941 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _946 = _943 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _948 = dot(cross(_945, _946), _944);
                                        bool _949 = _948 < 9.9999999747524270787835121154785e-07;
                                        if (_890 && _949)
                                        {
                                            _1178 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_875 && _949) && (_948 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1178 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _959 = dot(_945, _945);
                                        float _960 = dot(_946, _946);
                                        float _961 = dot(_945, _946);
                                        float _963 = _959 * _960;
                                        float _1016;
                                        float _1017;
                                        float3 _1018;
                                        float3 _1019;
                                        if ((abs(_961) / sqrt(_963)) > 0.001000000047497451305389404296875)
                                        {
                                            float _976 = _959 + _960;
                                            float _981 = 2.0 * sqrt(((-_961) * _961) + _963);
                                            float _984 = 0.5 * sqrt(_976 - _981);
                                            float _987 = 0.5 * sqrt(_976 + _981);
                                            float _988 = _984 + _987;
                                            float _989 = _984 - _987;
                                            float _990 = _988 * _988;
                                            float _991 = _989 * _989;
                                            float3 _1010;
                                            float3 _1011;
                                            if (_959 > _960)
                                            {
                                                float3 _1003 = _945 * _961;
                                                _1010 = _1003 + (_946 * (_991 - _959));
                                                _1011 = _1003 + (_946 * (_990 - _959));
                                            }
                                            else
                                            {
                                                float3 _996 = _946 * _961;
                                                _1010 = _996 + (_945 * (_991 - _960));
                                                _1011 = _996 + (_945 * (_990 - _960));
                                            }
                                            _1016 = 1.0 / _991;
                                            _1017 = 1.0 / _990;
                                            _1018 = fast::normalize(_1010);
                                            _1019 = fast::normalize(_1011);
                                        }
                                        else
                                        {
                                            float _970 = 1.0 / _959;
                                            float _971 = 1.0 / _960;
                                            _1016 = _971;
                                            _1017 = _970;
                                            _1018 = _946 * sqrt(_971);
                                            _1019 = _945 * sqrt(_970);
                                        }
                                        float3 _1020 = cross(_1019, _1018);
                                        float3 _1026;
                                        if (dot(_944, _1020) < 0.0)
                                        {
                                            _1026 = _1020 * (-1.0);
                                        }
                                        else
                                        {
                                            _1026 = _1020;
                                        }
                                        float _1027 = dot(_1026, _944);
                                        float _1029 = dot(_1019, _944) / _1027;
                                        float _1031 = dot(_1018, _944) / _1027;
                                        float _1032 = _1027 * _1027;
                                        float _1033 = _1017 * _1032;
                                        float _1034 = _1016 * _1032;
                                        float _1035 = _1033 * _1034;
                                        float _1037 = 1.0 + (_1029 * _1029);
                                        float _1038 = _1031 * _1031;
                                        float4 _1048 = float4(_1035, ((_1035 * (_1037 + _1038)) - _1033) - _1034, (1.0 - (_1033 * _1037)) - (_1034 * (1.0 + _1038)), 1.0);
                                        float2 _1050 = _1048.yz * float2(0.3333333432674407958984375);
                                        float _1052 = _1050.y;
                                        float _1053 = _1050.x;
                                        float _1054 = -_1052;
                                        float _1056 = (_1054 * _1052) + _1053;
                                        float _1057 = -_1053;
                                        float _1059 = (_1057 * _1052) + _1035;
                                        float _1062 = dot(float2(_1052, _1057), float4(_1048.x, _1050.x, _1050.y, _1048.w).xy);
                                        float _1072 = sqrt(dot(float2(4.0 * _1056, -_1059), float3(_1056, _1059, _1062).zy));
                                        float _1075 = precise::atan2(_1072, -((((-2.0) * _1052) * _1056) + _1059)) * 0.3333333432674407958984375;
                                        float _1078 = 2.0 * sqrt(-_1056);
                                        float _1080 = _1078 * cos(_1075);
                                        float _1083 = _1078 * cos(_1075 + 2.0943334102630615234375);
                                        float _1088 = (((_1080 + _1083) > (2.0 * _1052)) ? _1080 : _1083) - _1052;
                                        float _1089 = -_1035;
                                        float _1091 = 2.0 * _1053;
                                        float _1097 = precise::atan2(_1035 * _1072, -((_1089 * _1059) + (_1091 * _1062))) * 0.3333333432674407958984375;
                                        float _1100 = 2.0 * sqrt(-_1062);
                                        float _1102 = _1100 * cos(_1097);
                                        float _1105 = _1100 * cos(_1097 + 2.0943334102630615234375);
                                        float _1109 = (((_1102 + _1105) < _1091) ? _1102 : _1105) + _1053;
                                        float _1112 = ((-_1088) * _1109) - _1089;
                                        float _1120 = _1089 / _1109;
                                        float _1121 = ((_1053 * _1112) - (_1052 * (_1088 * _1089))) / ((_1054 * _1112) + (_1053 * _1109));
                                        float3 _1122 = float3(_1120, _1121, _1088);
                                        float3 _1137;
                                        if ((_1120 < _1121) && (_1120 < _1088))
                                        {
                                            _1137 = _1122.yxz;
                                        }
                                        else
                                        {
                                            float3 _1135;
                                            if ((_1088 < _1120) && (_1088 < _1121))
                                            {
                                                _1135 = _1122.xzy;
                                            }
                                            else
                                            {
                                                _1135 = _1122;
                                            }
                                            _1137 = _1135;
                                        }
                                        float _1152 = -_1137.y;
                                        float _1154 = sqrt(_1152 / _1137.z);
                                        float _1156 = sqrt(_1152 / _1137.x);
                                        float _1164 = (_1154 * _1156) * rsqrt((1.0 + (_1154 * _1154)) * (1.0 + (_1156 * _1156)));
                                        _1178 = float3(_1164 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1033 * _1029) / (_1033 - _1137.y), (_1034 * _1031) / (_1034 - _1137.y), 1.0) * transpose(float3x3(_1019, _1018, _1026))).z * 0.5) + 0.5, _1164) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1415;
                                    do
                                    {
                                        float3 _1181 = _939 * _916;
                                        float3 _1182 = _941 * _916;
                                        float3 _1183 = _943 * _916;
                                        float _1185 = dot(cross(_1182, _1183), _1181);
                                        bool _1186 = _1185 < 9.9999999747524270787835121154785e-07;
                                        if (_890 && _1186)
                                        {
                                            _1415 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_875 && _1186) && (_1185 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1415 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1196 = dot(_1182, _1182);
                                        float _1197 = dot(_1183, _1183);
                                        float _1198 = dot(_1182, _1183);
                                        float _1200 = _1196 * _1197;
                                        float _1253;
                                        float _1254;
                                        float3 _1255;
                                        float3 _1256;
                                        if ((abs(_1198) / sqrt(_1200)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1213 = _1196 + _1197;
                                            float _1218 = 2.0 * sqrt(((-_1198) * _1198) + _1200);
                                            float _1221 = 0.5 * sqrt(_1213 - _1218);
                                            float _1224 = 0.5 * sqrt(_1213 + _1218);
                                            float _1225 = _1221 + _1224;
                                            float _1226 = _1221 - _1224;
                                            float _1227 = _1225 * _1225;
                                            float _1228 = _1226 * _1226;
                                            float3 _1247;
                                            float3 _1248;
                                            if (_1196 > _1197)
                                            {
                                                float3 _1240 = _1182 * _1198;
                                                _1247 = _1240 + (_1183 * (_1228 - _1196));
                                                _1248 = _1240 + (_1183 * (_1227 - _1196));
                                            }
                                            else
                                            {
                                                float3 _1233 = _1183 * _1198;
                                                _1247 = _1233 + (_1182 * (_1228 - _1197));
                                                _1248 = _1233 + (_1182 * (_1227 - _1197));
                                            }
                                            _1253 = 1.0 / _1228;
                                            _1254 = 1.0 / _1227;
                                            _1255 = fast::normalize(_1247);
                                            _1256 = fast::normalize(_1248);
                                        }
                                        else
                                        {
                                            float _1207 = 1.0 / _1196;
                                            float _1208 = 1.0 / _1197;
                                            _1253 = _1208;
                                            _1254 = _1207;
                                            _1255 = _1183 * sqrt(_1208);
                                            _1256 = _1182 * sqrt(_1207);
                                        }
                                        float3 _1257 = cross(_1256, _1255);
                                        float3 _1263;
                                        if (dot(_1181, _1257) < 0.0)
                                        {
                                            _1263 = _1257 * (-1.0);
                                        }
                                        else
                                        {
                                            _1263 = _1257;
                                        }
                                        float _1264 = dot(_1263, _1181);
                                        float _1266 = dot(_1256, _1181) / _1264;
                                        float _1268 = dot(_1255, _1181) / _1264;
                                        float _1269 = _1264 * _1264;
                                        float _1270 = _1254 * _1269;
                                        float _1271 = _1253 * _1269;
                                        float _1272 = _1270 * _1271;
                                        float _1274 = 1.0 + (_1266 * _1266);
                                        float _1275 = _1268 * _1268;
                                        float4 _1285 = float4(_1272, ((_1272 * (_1274 + _1275)) - _1270) - _1271, (1.0 - (_1270 * _1274)) - (_1271 * (1.0 + _1275)), 1.0);
                                        float2 _1287 = _1285.yz * float2(0.3333333432674407958984375);
                                        float _1289 = _1287.y;
                                        float _1290 = _1287.x;
                                        float _1291 = -_1289;
                                        float _1293 = (_1291 * _1289) + _1290;
                                        float _1294 = -_1290;
                                        float _1296 = (_1294 * _1289) + _1272;
                                        float _1299 = dot(float2(_1289, _1294), float4(_1285.x, _1287.x, _1287.y, _1285.w).xy);
                                        float _1309 = sqrt(dot(float2(4.0 * _1293, -_1296), float3(_1293, _1296, _1299).zy));
                                        float _1312 = precise::atan2(_1309, -((((-2.0) * _1289) * _1293) + _1296)) * 0.3333333432674407958984375;
                                        float _1315 = 2.0 * sqrt(-_1293);
                                        float _1317 = _1315 * cos(_1312);
                                        float _1320 = _1315 * cos(_1312 + 2.0943334102630615234375);
                                        float _1325 = (((_1317 + _1320) > (2.0 * _1289)) ? _1317 : _1320) - _1289;
                                        float _1326 = -_1272;
                                        float _1328 = 2.0 * _1290;
                                        float _1334 = precise::atan2(_1272 * _1309, -((_1326 * _1296) + (_1328 * _1299))) * 0.3333333432674407958984375;
                                        float _1337 = 2.0 * sqrt(-_1299);
                                        float _1339 = _1337 * cos(_1334);
                                        float _1342 = _1337 * cos(_1334 + 2.0943334102630615234375);
                                        float _1346 = (((_1339 + _1342) < _1328) ? _1339 : _1342) + _1290;
                                        float _1349 = ((-_1325) * _1346) - _1326;
                                        float _1357 = _1326 / _1346;
                                        float _1358 = ((_1290 * _1349) - (_1289 * (_1325 * _1326))) / ((_1291 * _1349) + (_1290 * _1346));
                                        float3 _1359 = float3(_1357, _1358, _1325);
                                        float3 _1374;
                                        if ((_1357 < _1358) && (_1357 < _1325))
                                        {
                                            _1374 = _1359.yxz;
                                        }
                                        else
                                        {
                                            float3 _1372;
                                            if ((_1325 < _1357) && (_1325 < _1358))
                                            {
                                                _1372 = _1359.xzy;
                                            }
                                            else
                                            {
                                                _1372 = _1359;
                                            }
                                            _1374 = _1372;
                                        }
                                        float _1389 = -_1374.y;
                                        float _1391 = sqrt(_1389 / _1374.z);
                                        float _1393 = sqrt(_1389 / _1374.x);
                                        float _1401 = (_1391 * _1393) * rsqrt((1.0 + (_1391 * _1391)) * (1.0 + (_1393 * _1393)));
                                        _1415 = float3(_1401 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1270 * _1266) / (_1270 - _1374.y), (_1271 * _1268) / (_1271 - _1374.y), 1.0) * transpose(float3x3(_1256, _1255, _1263))).z * 0.5) + 0.5, _1401) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1416 = _1178;
                                    _1417 = _1415;
                                }
                                else
                                {
                                    _1416 = float3(0.0);
                                    _1417 = float3(0.0);
                                }
                                _1728 = _1416;
                                _1729 = _1417;
                            }
                            _1738 = _1728;
                            _1739 = _1729 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_633].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _248), 0.0, 1.0)) * _909.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _909.y));
                            break;
                        } while(false);
                        _1740 = _1738;
                        _1741 = _1739;
                    }
                    else
                    {
                        float3 _802 = fast::normalize(_277 + _657);
                        float3 _805 = float3(_796);
                        float3 _806 = float3(fast::clamp(dot(_277, _802), 0.0, 1.0));
                        float3 _810 = _296 + (((_806 * 2.0) * _806) * _282);
                        float _811 = _810.x;
                        float3 _812 = float3(1.0) - _805;
                        float _813 = _812.x;
                        float3 _824;
                        _824.x = (_805 * ((mix(1.0, _811, (((_813 * _813) * _813) * _813) * _813) * mix(1.0, _811, _314)) * _295)).x;
                        float _826 = fast::clamp(dot(_248, _802), 0.0, 1.0);
                        float _830 = (((_826 * _323) - _826) * _826) + 1.0;
                        _1740 = _824;
                        _1741 = (mix(PER_MATERIAL.MatSpecColor.xyz, _352, float3(powr(1.0 - fast::clamp(dot(_657, _802), 0.0, 1.0), 5.0))) * ((_323 / (_830 * _830)) * (0.5 / ((_796 * _337) + (_289 * sqrt(((((-_796) * _323) + _796) * _796) + _323)))))) * _796;
                    }
                    _1747 = _609 + (_1741 * _789);
                    _1748 = _611 + (_789 * _1740.x);
                }
                else
                {
                    _1747 = _609;
                    _1748 = _611;
                }
                _610 = _1747;
                _612 = _1748;
            }
            else
            {
                _610 = _609;
                _612 = _611;
            }
            _607 = _606;
            _614 = _613;
            int _1751;
            uint _1753;
            uint _1754;
            int _1750 = _615;
            for (;;)
            {
                if (_614 < 8u)
                {
                    _1751 = int(spvFindLSB(_607 & uint((_1750 < 31) ? (~((1 << ((_1750 + 1) & 31)) - 1)) : 0)));
                    if (_1751 >= 0)
                    {
                        _616 = _1751;
                        break;
                    }
                    _1754 = _614 + 1u;
                    _1753 = Fwd_TileLightMask._m0[_1754 + _379];
                    _1750 = _1751;
                    _607 = _1753;
                    _614 = _1754;
                    continue;
                }
                else
                {
                    _616 = _1750;
                    break;
                }
            }
            _606 = _607;
            _609 = _610;
            _611 = _612;
            _613 = _614;
            _615 = _616;
            continue;
        }
        float3 _627 = ((_611 * ((PER_MATERIAL.MatDifColor.xyz * _241.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _609) + _199;
        float4 _628 = float4(_627.x, _627.y, _627.z, float4(0.0).w);
        _628.w = 1.0;
        _1773 = float4(_628.x, _628.y, _628.z, _628.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1773;
    return out;
}

