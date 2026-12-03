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
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float4 _0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias;
    float _0SelfShadowStrength_1_2_3;
    float4 _0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade;
    float3 _0_1_2NormalMapBumpiness_3;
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

struct TerrainLayerPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TerrainLayerPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
    float4 in_var_TEXCOORD6_centroid [[user(locn6)]];
};

fragment TerrainLayerPS_out TerrainLayerPS(TerrainLayerPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> LTCTex_2 [[texture(0)]], texture2d_array<float> Fwd_SunShadowMask [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texture2d<float> LTCTex_1 [[texture(5)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(6)]], texture2d_array<float> Fwd_SpotTexArray [[texture(7)]], texture2d<float> terrainBaseTex [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texture2d<float> heightTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialBilinearClamp [[sampler(3)]], sampler ssMaterialAnisoHigh [[sampler(4)]])
{
    TerrainLayerPS_out out = {};
    float4 _181 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy);
    float4 _186 = terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float4 _201 = diffuseTex.sample(ssMaterialAnisoHigh, float4(in.in_var_TEXCOORD3.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z));
    float3 _206 = sqrt((_186 * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _218 = fast::clamp(_206 + ((_181.xyz - float3(_201.xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), float3(PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), _206)), float3(0.0), float3(1.0));
    float4 _227 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy);
    float3 _228 = float3(_227.y, _227.x, _163.z);
    float2 _229 = _227.yx;
    _228.z = sqrt(fast::clamp(1.0 + dot(_229, -_229), 0.0, 1.0));
    float4 _242 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy);
    float _244 = PER_MATERIAL.MatSpecColor.w * _242.x;
    float3 _253 = fast::normalize(float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz) * mix(float3(0.0, 0.0, 1.0), _228, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z)));
    float2 _258 = in.in_var_TEXCOORD6_centroid.xy / float2(in.in_var_TEXCOORD6_centroid.w);
    float2 _263 = _258 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _266 = int(_263.x);
    int _267 = int(_263.y);
    int3 _269 = int4(_266, _267, 0, 0).xyz;
    float3 _280 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_269.xy), uint(_269.z), 0).x);
    float3 _282 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _284 = fast::clamp(dot(_253, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _286 = 1.0 - precise::min(_244, 1.0);
    float _287 = _286 * _286;
    float3 _289 = fast::normalize(_282 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _293 = abs(dot(_253, _282));
    float _294 = _293 + 9.9999997473787516355514526367188e-06;
    float3 _295 = float3(_284);
    float3 _297 = float3(fast::clamp(dot(_282, _289), 0.0, 1.0));
    float _300 = mix(1.0, 0.662251651287078857421875, _287);
    float3 _301 = float3(0.5 * _287);
    float3 _305 = _301 + (((_297 * 2.0) * _297) * _287);
    float _306 = _305.x;
    float3 _307 = float3(1.0) - _295;
    float _308 = _307.x;
    float3 _314 = float3(1.0) - precise::max(float3(_294), float3(0.100000001490116119384765625));
    float _315 = _314.x;
    float _319 = (((_315 * _315) * _315) * _315) * _315;
    float _325 = 1.0 - _244;
    float _326 = _325 * _325;
    float _327 = precise::max(_326, 0.001000000047497451305389404296875);
    float _328 = _327 * _327;
    float _330 = fast::clamp(dot(_253, _289), 0.0, 1.0);
    float _334 = (((_330 * _328) - _330) * _330) + 1.0;
    float _342 = sqrt((((((-9.9999997473787516355514526367188e-06) - _293) * _328) + _294) * _294) + _328);
    float3 _357 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    uint2 _371 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _373 = _371.x;
    uint _384 = ((uint(_258.y * float(_371.y)) * _373) + uint(_258.x * float(_373))) * 8u;
    float3 _385 = fast::normalize(in.in_var_TEXCOORD2.xyz);
    float3 _386 = -_385;
    float _388 = 6.0 - (_244 * 6.0);
    float _390 = fast::clamp(dot(_386, _253), 0.0, 1.0);
    float4 _394 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_390, _244), level(0.0));
    float3 _397 = mix(_394.xxx, _394.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _400 = Fwd_RandomRotations.read(uint2(uint2(_263)), 0u);
    float _401 = _400.w;
    float _403 = fast::clamp(1.0 - _401, 0.0, 1.0);
    float _406 = fast::clamp(1.0 - (_401 * 1.5), 0.0, 1.0);
    float _407 = _403 * _403;
    float _409 = precise::max(_406 * _406, 0.300000011920928955078125);
    float _414 = fast::clamp((powr(_390 + _409, _244) - 1.0) + _409, 0.0, 1.0);
    float3 _418;
    float3 _421;
    _418 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _357, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _289), 0.0, 1.0), 5.0))) * ((_328 / (_334 * _334)) * (0.5 / ((_284 * _342) + (_294 * sqrt(((((-_284) * _328) + _284) * _284) + _328)))))) * _284) * _280;
    _421 = _280 * (_295 * ((mix(1.0, _306, (((_308 * _308) * _308) * _308) * _308) * mix(1.0, _306, _319)) * _300)).x;
    float3 _419;
    float3 _422;
    float _424;
    int _426;
    uint _428;
    uint _430;
    int _433;
    float _423 = 0.0;
    int _425 = -1;
    uint _427 = Fwd_TileLightMask._m0[_384];
    uint _429 = 0u;
    for (;;)
    {
        _433 = _425;
        _428 = _427;
        _430 = _429;
        int _434;
        uint _436;
        uint _437;
        for (;;)
        {
            if (_430 < 8u)
            {
                _434 = int(spvFindLSB(_428 & uint((_433 < 31) ? (~((1 << ((_433 + 1) & 31)) - 1)) : 0)));
                if (_434 >= 0)
                {
                    _426 = _434;
                    break;
                }
                _437 = _430 + 1u;
                _436 = Fwd_TileLightMask._m0[_437 + _384];
                _433 = _434;
                _428 = _436;
                _430 = _437;
                continue;
            }
            else
            {
                _426 = _433;
                break;
            }
        }
        uint _458 = uint(_426) + (_430 * 32u);
        int _461 = int(Fwd_TiledLightsShadeInfo._m0[_458].lightType);
        if ((_426 < 0) || (_461 > 4))
        {
            break;
        }
        if (((_461 == 1) && (_423 < 1.0)) && true)
        {
            float3 _484 = Fwd_TiledLightsShadeInfo._m0[_458].posRad.xyz - (in.in_var_TEXCOORD2.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _488 = dot(Fwd_TiledLightsShadeInfo._m0[_458].projectorMatrix[0u].xyz, _484);
            float _492 = dot(Fwd_TiledLightsShadeInfo._m0[_458].projectorMatrix[1u].xyz, _484);
            float _496 = dot(Fwd_TiledLightsShadeInfo._m0[_458].projectorMatrix[2u].xyz, _484);
            float3 _497 = float3(_488, _492, _496);
            float3 _608;
            float3 _609;
            float _610;
            if (((abs(_488) < 1.0) && (abs(_492) < 1.0)) && (abs(_496) < 1.0))
            {
                float3 _508 = _497 * _497;
                float3 _509 = _508.yzx;
                float3 _510 = _508.zxy;
                float3 _523 = (_497 * sqrt((float3(1.0) - ((_509 + _510) * 0.5)) + ((_509 * _510) * 0.3333333432674407958984375))) * 1.0;
                float _529 = fast::clamp(fast::clamp(1.0 + dot(_523, -_523), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_458].attenuationParams)[1], 0.0, 1.0);
                float _545 = (1.0 - _423) * (((_529 * _529) * (3.0 - (2.0 * _529))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_458].attenuationParams)[0]);
                float _547 = float(Fwd_TiledLightsShadeInfo._m0[_458].resIndex & 65535u);
                float4 _551 = float4(_253, _547);
                float3 _561 = Fwd_TiledLightsShadeInfo._m0[_458].color.xyz * _545;
                float3 _572 = fast::normalize(reflect(_385, _253));
                float3 _578 = select((_484 + Fwd_TiledLightsShadeInfo._m0[_458].shadowMatrix[0u].xyz) / _572, (_484 + Fwd_TiledLightsShadeInfo._m0[_458].shadowMatrix[1u].xyz) / _572, _572 > float3(0.0));
                float4 _591 = float4((-_484) + (_572 * precise::min(precise::min(_578.x, _578.y), _578.z)), _547);
                float4 _595 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _591.xyz, uint(rint(_591.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_458].resIndex >> 24u) & 255u), _388)));
                _608 = _418 + ((((float3(_595.xyz) * _397).xyz * _561) * _414) * Fwd_TiledLightsShadeInfo._m0[_458].color.w);
                _609 = _421 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _551.xyz, uint(rint(_551.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_458].resIndex >> 16u) & 255u))).xyz).xyz * _561) * _407);
                _610 = _423 + _545;
            }
            else
            {
                _608 = _418;
                _609 = _421;
                _610 = _423;
            }
            _419 = _608;
            _422 = _609;
            _424 = _610;
        }
        else
        {
            _419 = _418;
            _422 = _421;
            _424 = _423;
        }
        _418 = _419;
        _421 = _422;
        _423 = _424;
        _425 = _426;
        _427 = _428;
        _429 = _430;
        continue;
    }
    float3 _614;
    float3 _616;
    _614 = _418;
    _616 = _421;
    uint _612;
    float3 _615;
    float3 _617;
    uint _619;
    int _621;
    uint _611 = _428;
    uint _618 = _430;
    int _620 = _426;
    for (;;)
    {
        if (_620 < 0)
        {
            break;
        }
        uint _661 = uint(_620) + (_618 * 32u);
        int _664 = int(Fwd_TiledLightsShadeInfo._m0[_661].lightType);
        float3 _675 = in.in_var_TEXCOORD2.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _676 = Fwd_TiledLightsShadeInfo._m0[_661].posRad.xyz - _675;
        float _679 = length(_676);
        if ((true && (_664 > 4)) && (_679 < Fwd_TiledLightsShadeInfo._m0[_661].posRad.w))
        {
            float3 _685 = fast::normalize(_676);
            float _694 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_661].posRad.w - _679) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_661].posRad.w), 0.0, 1.0);
            float _698 = 1.0 + (precise::max(_679 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_661].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_661].attenuationParams)[0]);
            float _701 = (_694 * _694) / (_698 * _698);
            float3 _702 = Fwd_TiledLightsShadeInfo._m0[_661].color.xyz * _701;
            float3 _799;
            bool _800;
            bool _801;
            if (_664 == 6)
            {
                float3 _796;
                bool _797;
                bool _798;
                if (_701 > 0.0)
                {
                    float4 _760 = float4(_675, 1.0) * Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix;
                    float _761 = _760.w;
                    float2 _764 = _760.xy / float2(_761);
                    float _766 = _764.x;
                    float _767 = _764.y;
                    bool _773 = ((_761 < 0.0) || (precise::min(_766, _767) < 0.0)) || (precise::max(_766, _767) > 1.0);
                    float3 _790;
                    if (_773)
                    {
                        _790 = _702;
                    }
                    else
                    {
                        float3 _784 = float3(_766, _767, float(Fwd_TiledLightsShadeInfo._m0[_661].resIndex & 65535u));
                        _790 = _702 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _784.xy, uint(rint(_784.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_661].resIndex >> 16u) & 255u))).xxx;
                    }
                    _796 = _790;
                    _797 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_661].shadowParams)[0] > 0.0) ? true : false;
                    _798 = _773 ? true : false;
                }
                else
                {
                    _796 = _702;
                    _797 = false;
                    _798 = false;
                }
                _799 = _796;
                _800 = _797;
                _801 = _798;
            }
            else
            {
                bool _707 = _664 == 7;
                bool _749;
                if (_707)
                {
                    float3 _710 = abs(_676);
                    float _711 = _710.x;
                    float _712 = _710.y;
                    float _714 = _710.z;
                    _749 = Fwd_TiledLightsShadeInfo._m0[_661].resIndex != uint((((int(_711 > _712) * int(_711 > _714)) * int(_676.x == _711)) + ((int(_711 <= _712) * int(_712 > _714)) * (2 + int(_676.y == _712)))) + ((int(_711 <= _714) * int(_712 <= _714)) * (4 + int(_676.z == _714))));
                }
                else
                {
                    _749 = false;
                }
                _799 = _702;
                _800 = _707 ? true : false;
                _801 = _749;
            }
            float3 _1775;
            float3 _1776;
            if (!_801)
            {
                float _816;
                if (_800)
                {
                    uint3 _811 = uint3(int3(_266, _267, int(Fwd_TiledLightsShadeInfo._m0[_661].shadowMaskIndex)));
                    _816 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_811.xy), uint(_811.z), 0u)).x;
                }
                else
                {
                    _816 = 1.0;
                }
                float3 _817 = _799 * _816;
                float _824 = fast::clamp(dot(_253, _685), 0.0, 1.0);
                float3 _1768;
                float3 _1769;
                if (_664 == 8)
                {
                    float _880 = float(Fwd_TiledLightsShadeInfo._m0[_661].resIndex & 65535u);
                    float3 _1766;
                    float3 _1767;
                    do
                    {
                        float3 _887 = float3(Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[0].z);
                        float3 _891 = float3(Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[1].z);
                        float3 _895 = float3(Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[2].z);
                        float3 _899 = float3(Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[3].z);
                        uint _901 = uint(Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[0].w);
                        bool _903 = Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[1].w != 0.0;
                        bool _905 = Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[2].w != 0.0;
                        float3 _915 = _887 - in.in_var_TEXCOORD2.xyz;
                        bool _917 = dot(_915, cross(_891 - _887, _899 - _887)) < 0.0;
                        bool _918 = !_903;
                        if (_917 && _918)
                        {
                            _1766 = float3(0.0);
                            _1767 = float3(0.0);
                            break;
                        }
                        float _924 = fast::clamp(dot(_253, _386), 0.0, 1.0);
                        float2 _929 = (float2(precise::max(_326, 0.0199999995529651641845703125), sqrt(1.0 - _924)) * 0.984375) + float2(0.0078125);
                        float4 _933 = LTCTex_1.sample(SampStateTrilinearClamp, _929, level(0.0));
                        float4 _937 = LTCTex_2.sample(SampStateTrilinearClamp, _929, level(0.0));
                        float3x3 _944 = float3x3(float3(_933.x, 0.0, _933.z), float3(0.0, 1.0, 0.0), float3(_933.y, 0.0, _933.w));
                        float3 _947 = fast::normalize(_386 - (_253 * _924));
                        float3 _948 = cross(_253, _947);
                        float3 _1756;
                        float3 _1757;
                        if (_901 == 1u)
                        {
                            float3x3 _1446 = float3x3(_947, _948, _253);
                            float3x3 _1447 = _1446 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1448 = _915 * _1447;
                            float3 _1449 = _891 - in.in_var_TEXCOORD2.xyz;
                            float3 _1450 = _1449 * _1447;
                            float3 _1451 = _895 - in.in_var_TEXCOORD2.xyz;
                            float3 _1453 = _899 - in.in_var_TEXCOORD2.xyz;
                            float3 _1454 = _1453 * _1447;
                            float3 _1497;
                            if (_905)
                            {
                                float3 _1457 = _1450 - _1448;
                                float3 _1458 = _1454 - _1448;
                                float3 _1459 = cross(_1457, _1458);
                                float _1460 = dot(_1459, _1459);
                                float _1461 = dot(_1459, _1448);
                                float3 _1465 = ((_1459 * _1461) / float3(_1460)) - _1448;
                                float _1466 = dot(_1457, _1458);
                                float _1468 = 1.0 / dot(_1457, _1457);
                                float3 _1471 = _1458 - ((_1457 * _1466) * _1468);
                                float _1474 = dot(_1471, _1465) / dot(_1471, _1471);
                                float3 _1489 = float3(float2(0.125) + (float2((dot(_1457, _1465) * _1468) - ((_1466 * _1468) * _1474), _1474) * 0.75), _880);
                                _1497 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1489.xy, uint(rint(_1489.z)), level(log(2048.0 * (abs(_1461) / powr(_1460, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1497 = float3(1.0);
                            }
                            float3 _1498 = fast::normalize(_1448);
                            float3 _1499 = fast::normalize(_1450);
                            float3 _1500 = fast::normalize(_1451 * _1447);
                            float3 _1501 = fast::normalize(_1454);
                            float _1502 = dot(_1498, _1499);
                            float _1503 = abs(_1502);
                            float _1511 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1503)) * _1503)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1503) * _1503));
                            float _1522 = dot(_1499, _1500);
                            float _1523 = abs(_1522);
                            float _1531 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1523)) * _1523)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1523) * _1523));
                            float _1543 = dot(_1500, _1501);
                            float _1544 = abs(_1543);
                            float _1552 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1544)) * _1544)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1544) * _1544));
                            float _1564 = dot(_1501, _1498);
                            float _1565 = abs(_1564);
                            float _1573 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1565)) * _1565)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1565) * _1565));
                            float3 _1584 = (((cross(_1498, _1499) * ((_1502 > 0.0) ? _1511 : ((0.5 * rsqrt(precise::max(1.0 - (_1502 * _1502), 1.0000000116860974230803549289703e-07))) - _1511))) + (cross(_1499, _1500) * ((_1522 > 0.0) ? _1531 : ((0.5 * rsqrt(precise::max(1.0 - (_1522 * _1522), 1.0000000116860974230803549289703e-07))) - _1531)))) + (cross(_1500, _1501) * ((_1543 > 0.0) ? _1552 : ((0.5 * rsqrt(precise::max(1.0 - (_1543 * _1543), 1.0000000116860974230803549289703e-07))) - _1552)))) + (cross(_1501, _1498) * ((_1564 > 0.0) ? _1573 : ((0.5 * rsqrt(precise::max(1.0 - (_1564 * _1564), 1.0000000116860974230803549289703e-07))) - _1573)));
                            float _1585 = length(_1584);
                            float _1586 = _1584.z;
                            float3x3 _1603 = _1446 * _944;
                            float3 _1604 = _915 * _1603;
                            float3 _1605 = _1449 * _1603;
                            float3 _1607 = _1453 * _1603;
                            float3 _1650;
                            if (_905)
                            {
                                float3 _1610 = _1605 - _1604;
                                float3 _1611 = _1607 - _1604;
                                float3 _1612 = cross(_1610, _1611);
                                float _1613 = dot(_1612, _1612);
                                float _1614 = dot(_1612, _1604);
                                float3 _1618 = ((_1612 * _1614) / float3(_1613)) - _1604;
                                float _1619 = dot(_1610, _1611);
                                float _1621 = 1.0 / dot(_1610, _1610);
                                float3 _1624 = _1611 - ((_1610 * _1619) * _1621);
                                float _1627 = dot(_1624, _1618) / dot(_1624, _1624);
                                float3 _1642 = float3(float2(0.125) + (float2((dot(_1610, _1618) * _1621) - ((_1619 * _1621) * _1627), _1627) * 0.75), _880);
                                _1650 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1642.xy, uint(rint(_1642.z)), level(log(2048.0 * (abs(_1614) / powr(_1613, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1650 = float3(1.0);
                            }
                            float3 _1651 = fast::normalize(_1604);
                            float3 _1652 = fast::normalize(_1605);
                            float3 _1653 = fast::normalize(_1451 * _1603);
                            float3 _1654 = fast::normalize(_1607);
                            float _1655 = dot(_1651, _1652);
                            float _1656 = abs(_1655);
                            float _1664 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1656)) * _1656)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1656) * _1656));
                            float _1675 = dot(_1652, _1653);
                            float _1676 = abs(_1675);
                            float _1684 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1676)) * _1676)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1676) * _1676));
                            float _1696 = dot(_1653, _1654);
                            float _1697 = abs(_1696);
                            float _1705 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1697)) * _1697)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1697) * _1697));
                            float _1717 = dot(_1654, _1651);
                            float _1718 = abs(_1717);
                            float _1726 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1718)) * _1718)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1718) * _1718));
                            float3 _1737 = (((cross(_1651, _1652) * ((_1655 > 0.0) ? _1664 : ((0.5 * rsqrt(precise::max(1.0 - (_1655 * _1655), 1.0000000116860974230803549289703e-07))) - _1664))) + (cross(_1652, _1653) * ((_1675 > 0.0) ? _1684 : ((0.5 * rsqrt(precise::max(1.0 - (_1675 * _1675), 1.0000000116860974230803549289703e-07))) - _1684)))) + (cross(_1653, _1654) * ((_1696 > 0.0) ? _1705 : ((0.5 * rsqrt(precise::max(1.0 - (_1696 * _1696), 1.0000000116860974230803549289703e-07))) - _1705)))) + (cross(_1654, _1651) * ((_1717 > 0.0) ? _1726 : ((0.5 * rsqrt(precise::max(1.0 - (_1717 * _1717), 1.0000000116860974230803549289703e-07))) - _1726)));
                            float _1738 = length(_1737);
                            float _1739 = _1737.z;
                            _1756 = float3(_1585 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_917 ? (-_1586) : _1586) / _1585) * 0.5) + 0.5, _1585) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1497;
                            _1757 = float3(_1738 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_917 ? (-_1739) : _1739) / _1738) * 0.5) + 0.5, _1738) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1650;
                        }
                        else
                        {
                            float3 _1444;
                            float3 _1445;
                            if (_901 == 2u)
                            {
                                float3 _967;
                                float3 _969;
                                float3 _971;
                                float3 _1206;
                                do
                                {
                                    float3x3 _960 = float3x3(_947, _948, _253);
                                    float3 _961 = _915 * _960;
                                    float3 _963 = (_891 - in.in_var_TEXCOORD2.xyz) * _960;
                                    float3 _965 = (_895 - in.in_var_TEXCOORD2.xyz) * _960;
                                    _967 = (_961 + _965) * 0.5;
                                    _969 = (_963 - _965) * 0.5;
                                    _971 = (_963 - _961) * 0.5;
                                    float3 _972 = _967 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _973 = _969 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _974 = _971 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _976 = dot(cross(_973, _974), _972);
                                    bool _977 = _976 < 9.9999999747524270787835121154785e-07;
                                    if (_918 && _977)
                                    {
                                        _1206 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_903 && _977) && (_976 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1206 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _987 = dot(_973, _973);
                                    float _988 = dot(_974, _974);
                                    float _989 = dot(_973, _974);
                                    float _991 = _987 * _988;
                                    float _1044;
                                    float _1045;
                                    float3 _1046;
                                    float3 _1047;
                                    if ((abs(_989) / sqrt(_991)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1004 = _987 + _988;
                                        float _1009 = 2.0 * sqrt(((-_989) * _989) + _991);
                                        float _1012 = 0.5 * sqrt(_1004 - _1009);
                                        float _1015 = 0.5 * sqrt(_1004 + _1009);
                                        float _1016 = _1012 + _1015;
                                        float _1017 = _1012 - _1015;
                                        float _1018 = _1016 * _1016;
                                        float _1019 = _1017 * _1017;
                                        float3 _1038;
                                        float3 _1039;
                                        if (_987 > _988)
                                        {
                                            float3 _1031 = _973 * _989;
                                            _1038 = _1031 + (_974 * (_1019 - _987));
                                            _1039 = _1031 + (_974 * (_1018 - _987));
                                        }
                                        else
                                        {
                                            float3 _1024 = _974 * _989;
                                            _1038 = _1024 + (_973 * (_1019 - _988));
                                            _1039 = _1024 + (_973 * (_1018 - _988));
                                        }
                                        _1044 = 1.0 / _1019;
                                        _1045 = 1.0 / _1018;
                                        _1046 = fast::normalize(_1038);
                                        _1047 = fast::normalize(_1039);
                                    }
                                    else
                                    {
                                        float _998 = 1.0 / _987;
                                        float _999 = 1.0 / _988;
                                        _1044 = _999;
                                        _1045 = _998;
                                        _1046 = _974 * sqrt(_999);
                                        _1047 = _973 * sqrt(_998);
                                    }
                                    float3 _1048 = cross(_1047, _1046);
                                    float3 _1054;
                                    if (dot(_972, _1048) < 0.0)
                                    {
                                        _1054 = _1048 * (-1.0);
                                    }
                                    else
                                    {
                                        _1054 = _1048;
                                    }
                                    float _1055 = dot(_1054, _972);
                                    float _1057 = dot(_1047, _972) / _1055;
                                    float _1059 = dot(_1046, _972) / _1055;
                                    float _1060 = _1055 * _1055;
                                    float _1061 = _1045 * _1060;
                                    float _1062 = _1044 * _1060;
                                    float _1063 = _1061 * _1062;
                                    float _1065 = 1.0 + (_1057 * _1057);
                                    float _1066 = _1059 * _1059;
                                    float4 _1076 = float4(_1063, ((_1063 * (_1065 + _1066)) - _1061) - _1062, (1.0 - (_1061 * _1065)) - (_1062 * (1.0 + _1066)), 1.0);
                                    float2 _1078 = _1076.yz * float2(0.3333333432674407958984375);
                                    float _1080 = _1078.y;
                                    float _1081 = _1078.x;
                                    float _1082 = -_1080;
                                    float _1084 = (_1082 * _1080) + _1081;
                                    float _1085 = -_1081;
                                    float _1087 = (_1085 * _1080) + _1063;
                                    float _1090 = dot(float2(_1080, _1085), float4(_1076.x, _1078.x, _1078.y, _1076.w).xy);
                                    float _1100 = sqrt(dot(float2(4.0 * _1084, -_1087), float3(_1084, _1087, _1090).zy));
                                    float _1103 = precise::atan2(_1100, -((((-2.0) * _1080) * _1084) + _1087)) * 0.3333333432674407958984375;
                                    float _1106 = 2.0 * sqrt(-_1084);
                                    float _1108 = _1106 * cos(_1103);
                                    float _1111 = _1106 * cos(_1103 + 2.0943334102630615234375);
                                    float _1116 = (((_1108 + _1111) > (2.0 * _1080)) ? _1108 : _1111) - _1080;
                                    float _1117 = -_1063;
                                    float _1119 = 2.0 * _1081;
                                    float _1125 = precise::atan2(_1063 * _1100, -((_1117 * _1087) + (_1119 * _1090))) * 0.3333333432674407958984375;
                                    float _1128 = 2.0 * sqrt(-_1090);
                                    float _1130 = _1128 * cos(_1125);
                                    float _1133 = _1128 * cos(_1125 + 2.0943334102630615234375);
                                    float _1137 = (((_1130 + _1133) < _1119) ? _1130 : _1133) + _1081;
                                    float _1140 = ((-_1116) * _1137) - _1117;
                                    float _1148 = _1117 / _1137;
                                    float _1149 = ((_1081 * _1140) - (_1080 * (_1116 * _1117))) / ((_1082 * _1140) + (_1081 * _1137));
                                    float3 _1150 = float3(_1148, _1149, _1116);
                                    float3 _1165;
                                    if ((_1148 < _1149) && (_1148 < _1116))
                                    {
                                        _1165 = _1150.yxz;
                                    }
                                    else
                                    {
                                        float3 _1163;
                                        if ((_1116 < _1148) && (_1116 < _1149))
                                        {
                                            _1163 = _1150.xzy;
                                        }
                                        else
                                        {
                                            _1163 = _1150;
                                        }
                                        _1165 = _1163;
                                    }
                                    float _1180 = -_1165.y;
                                    float _1182 = sqrt(_1180 / _1165.z);
                                    float _1184 = sqrt(_1180 / _1165.x);
                                    float _1192 = (_1182 * _1184) * rsqrt((1.0 + (_1182 * _1182)) * (1.0 + (_1184 * _1184)));
                                    _1206 = float3(_1192 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1061 * _1057) / (_1061 - _1165.y), (_1062 * _1059) / (_1062 - _1165.y), 1.0) * transpose(float3x3(_1047, _1046, _1054))).z * 0.5) + 0.5, _1192) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1443;
                                do
                                {
                                    float3 _1209 = _967 * _944;
                                    float3 _1210 = _969 * _944;
                                    float3 _1211 = _971 * _944;
                                    float _1213 = dot(cross(_1210, _1211), _1209);
                                    bool _1214 = _1213 < 9.9999999747524270787835121154785e-07;
                                    if (_918 && _1214)
                                    {
                                        _1443 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_903 && _1214) && (_1213 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1443 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1224 = dot(_1210, _1210);
                                    float _1225 = dot(_1211, _1211);
                                    float _1226 = dot(_1210, _1211);
                                    float _1228 = _1224 * _1225;
                                    float _1281;
                                    float _1282;
                                    float3 _1283;
                                    float3 _1284;
                                    if ((abs(_1226) / sqrt(_1228)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1241 = _1224 + _1225;
                                        float _1246 = 2.0 * sqrt(((-_1226) * _1226) + _1228);
                                        float _1249 = 0.5 * sqrt(_1241 - _1246);
                                        float _1252 = 0.5 * sqrt(_1241 + _1246);
                                        float _1253 = _1249 + _1252;
                                        float _1254 = _1249 - _1252;
                                        float _1255 = _1253 * _1253;
                                        float _1256 = _1254 * _1254;
                                        float3 _1275;
                                        float3 _1276;
                                        if (_1224 > _1225)
                                        {
                                            float3 _1268 = _1210 * _1226;
                                            _1275 = _1268 + (_1211 * (_1256 - _1224));
                                            _1276 = _1268 + (_1211 * (_1255 - _1224));
                                        }
                                        else
                                        {
                                            float3 _1261 = _1211 * _1226;
                                            _1275 = _1261 + (_1210 * (_1256 - _1225));
                                            _1276 = _1261 + (_1210 * (_1255 - _1225));
                                        }
                                        _1281 = 1.0 / _1256;
                                        _1282 = 1.0 / _1255;
                                        _1283 = fast::normalize(_1275);
                                        _1284 = fast::normalize(_1276);
                                    }
                                    else
                                    {
                                        float _1235 = 1.0 / _1224;
                                        float _1236 = 1.0 / _1225;
                                        _1281 = _1236;
                                        _1282 = _1235;
                                        _1283 = _1211 * sqrt(_1236);
                                        _1284 = _1210 * sqrt(_1235);
                                    }
                                    float3 _1285 = cross(_1284, _1283);
                                    float3 _1291;
                                    if (dot(_1209, _1285) < 0.0)
                                    {
                                        _1291 = _1285 * (-1.0);
                                    }
                                    else
                                    {
                                        _1291 = _1285;
                                    }
                                    float _1292 = dot(_1291, _1209);
                                    float _1294 = dot(_1284, _1209) / _1292;
                                    float _1296 = dot(_1283, _1209) / _1292;
                                    float _1297 = _1292 * _1292;
                                    float _1298 = _1282 * _1297;
                                    float _1299 = _1281 * _1297;
                                    float _1300 = _1298 * _1299;
                                    float _1302 = 1.0 + (_1294 * _1294);
                                    float _1303 = _1296 * _1296;
                                    float4 _1313 = float4(_1300, ((_1300 * (_1302 + _1303)) - _1298) - _1299, (1.0 - (_1298 * _1302)) - (_1299 * (1.0 + _1303)), 1.0);
                                    float2 _1315 = _1313.yz * float2(0.3333333432674407958984375);
                                    float _1317 = _1315.y;
                                    float _1318 = _1315.x;
                                    float _1319 = -_1317;
                                    float _1321 = (_1319 * _1317) + _1318;
                                    float _1322 = -_1318;
                                    float _1324 = (_1322 * _1317) + _1300;
                                    float _1327 = dot(float2(_1317, _1322), float4(_1313.x, _1315.x, _1315.y, _1313.w).xy);
                                    float _1337 = sqrt(dot(float2(4.0 * _1321, -_1324), float3(_1321, _1324, _1327).zy));
                                    float _1340 = precise::atan2(_1337, -((((-2.0) * _1317) * _1321) + _1324)) * 0.3333333432674407958984375;
                                    float _1343 = 2.0 * sqrt(-_1321);
                                    float _1345 = _1343 * cos(_1340);
                                    float _1348 = _1343 * cos(_1340 + 2.0943334102630615234375);
                                    float _1353 = (((_1345 + _1348) > (2.0 * _1317)) ? _1345 : _1348) - _1317;
                                    float _1354 = -_1300;
                                    float _1356 = 2.0 * _1318;
                                    float _1362 = precise::atan2(_1300 * _1337, -((_1354 * _1324) + (_1356 * _1327))) * 0.3333333432674407958984375;
                                    float _1365 = 2.0 * sqrt(-_1327);
                                    float _1367 = _1365 * cos(_1362);
                                    float _1370 = _1365 * cos(_1362 + 2.0943334102630615234375);
                                    float _1374 = (((_1367 + _1370) < _1356) ? _1367 : _1370) + _1318;
                                    float _1377 = ((-_1353) * _1374) - _1354;
                                    float _1385 = _1354 / _1374;
                                    float _1386 = ((_1318 * _1377) - (_1317 * (_1353 * _1354))) / ((_1319 * _1377) + (_1318 * _1374));
                                    float3 _1387 = float3(_1385, _1386, _1353);
                                    float3 _1402;
                                    if ((_1385 < _1386) && (_1385 < _1353))
                                    {
                                        _1402 = _1387.yxz;
                                    }
                                    else
                                    {
                                        float3 _1400;
                                        if ((_1353 < _1385) && (_1353 < _1386))
                                        {
                                            _1400 = _1387.xzy;
                                        }
                                        else
                                        {
                                            _1400 = _1387;
                                        }
                                        _1402 = _1400;
                                    }
                                    float _1417 = -_1402.y;
                                    float _1419 = sqrt(_1417 / _1402.z);
                                    float _1421 = sqrt(_1417 / _1402.x);
                                    float _1429 = (_1419 * _1421) * rsqrt((1.0 + (_1419 * _1419)) * (1.0 + (_1421 * _1421)));
                                    _1443 = float3(_1429 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1298 * _1294) / (_1298 - _1402.y), (_1299 * _1296) / (_1299 - _1402.y), 1.0) * transpose(float3x3(_1284, _1283, _1291))).z * 0.5) + 0.5, _1429) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1444 = _1206;
                                _1445 = _1443;
                            }
                            else
                            {
                                _1444 = float3(0.0);
                                _1445 = float3(0.0);
                            }
                            _1756 = _1444;
                            _1757 = _1445;
                        }
                        _1766 = _1756;
                        _1767 = _1757 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_661].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD2.xyz, _253), 0.0, 1.0)) * _937.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _937.y));
                        break;
                    } while(false);
                    _1768 = _1766;
                    _1769 = _1767;
                }
                else
                {
                    float3 _830 = fast::normalize(_282 + _685);
                    float3 _833 = float3(_824);
                    float3 _834 = float3(fast::clamp(dot(_282, _830), 0.0, 1.0));
                    float3 _838 = _301 + (((_834 * 2.0) * _834) * _287);
                    float _839 = _838.x;
                    float3 _840 = float3(1.0) - _833;
                    float _841 = _840.x;
                    float3 _852;
                    _852.x = (_833 * ((mix(1.0, _839, (((_841 * _841) * _841) * _841) * _841) * mix(1.0, _839, _319)) * _300)).x;
                    float _854 = fast::clamp(dot(_253, _830), 0.0, 1.0);
                    float _858 = (((_854 * _328) - _854) * _854) + 1.0;
                    _1768 = _852;
                    _1769 = (mix(PER_MATERIAL.MatSpecColor.xyz, _357, float3(powr(1.0 - fast::clamp(dot(_685, _830), 0.0, 1.0), 5.0))) * ((_328 / (_858 * _858)) * (0.5 / ((_824 * _342) + (_294 * sqrt(((((-_824) * _328) + _824) * _824) + _328)))))) * _824;
                }
                _1775 = _614 + (_1769 * _817);
                _1776 = _616 + (_817 * _1768.x);
            }
            else
            {
                _1775 = _614;
                _1776 = _616;
            }
            _615 = _1775;
            _617 = _1776;
        }
        else
        {
            _615 = _614;
            _617 = _616;
        }
        _612 = _611;
        _619 = _618;
        int _1779;
        uint _1781;
        uint _1782;
        int _1778 = _620;
        for (;;)
        {
            if (_619 < 8u)
            {
                _1779 = int(spvFindLSB(_612 & uint((_1778 < 31) ? (~((1 << ((_1778 + 1) & 31)) - 1)) : 0)));
                if (_1779 >= 0)
                {
                    _621 = _1779;
                    break;
                }
                _1782 = _619 + 1u;
                _1781 = Fwd_TileLightMask._m0[_1782 + _384];
                _1778 = _1779;
                _612 = _1781;
                _619 = _1782;
                continue;
            }
            else
            {
                _621 = _1778;
                break;
            }
        }
        _611 = _612;
        _614 = _615;
        _616 = _617;
        _618 = _619;
        _620 = _621;
        continue;
    }
    float3 _631 = (_616 * (((_218 * _218) * PER_MATERIAL.MatDifColor.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _614;
    float4 _632 = float4(_631.x, _631.y, _631.z, float4(0.0).w);
    float4 _636 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _637 = _636.x;
    _632.w = fast::clamp(powr((_637 * fast::clamp(fast::clamp((_637 * 2.0) - 1.0, 0.0, 1.0) + heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x, 0.0, 1.0)) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.x), PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.y), 0.0, 1.0);
    out.out_var_SV_Target0 = float4(_632.x, _632.y, _632.z, _632.w);
    return out;
}

