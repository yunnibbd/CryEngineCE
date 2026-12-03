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

constant float3 _164 = {};
constant float3 _165 = {};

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
    uint2 _186 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _188 = float(_186.x);
    float _190 = float(_186.y);
    float3x3 _198 = float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz);
    float _202 = PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.y * in.in_var_TEXCOORD5.w;
    float3 _203 = -fast::normalize((in.in_var_TEXCOORD2.xyz * _198) * float3((float2(1.0) / float2(_188, _190)) * precise::min(_188, _190), 1.0));
    float _204 = -PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.w;
    float3 _209;
    _209 = float3(in.in_var_TEXCOORD3.xy, 0.0);
    for (int _212 = 0; _212 < 2; )
    {
        float2 _221 = normalsTex.sample(ssMaterialAnisoHigh, _209.xy).yx;
        _209 += (_203 * (((_202 * (heightTex.sample(ssMaterialTrilinear, _209.xy).x + _204)) - _209.z) * sqrt(fast::clamp(1.0 + dot(_221, -_221), 0.0, 1.0))));
        _212++;
        continue;
    }
    float4 _242 = diffuseTex.sample(ssMaterialAnisoHigh, _209.xy);
    float4 _247 = terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float4 _262 = diffuseTex.sample(ssMaterialAnisoHigh, float4(_209.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z));
    float3 _267 = sqrt((_247 * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _279 = fast::clamp(_267 + ((_242.xyz - float3(_262.xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), float3(PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), _267)), float3(0.0), float3(1.0));
    float4 _288 = normalsTex.sample(ssMaterialAnisoHigh, _209.xy);
    float3 _289 = float3(_288.y, _288.x, _164.z);
    float2 _290 = _288.yx;
    _289.z = sqrt(fast::clamp(1.0 + dot(_290, -_290), 0.0, 1.0));
    float4 _303 = smoothnessTex.sample(ssMaterialTrilinear, _209.xy);
    float _305 = PER_MATERIAL.MatSpecColor.w * _303.x;
    float3 _313 = fast::normalize(_198 * mix(float3(0.0, 0.0, 1.0), _289, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z)));
    float2 _318 = in.in_var_TEXCOORD6_centroid.xy / float2(in.in_var_TEXCOORD6_centroid.w);
    float2 _322 = _318 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _325 = int(_322.x);
    int _326 = int(_322.y);
    int3 _328 = int4(_325, _326, 0, 0).xyz;
    float3 _339 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_328.xy), uint(_328.z), 0).x);
    float3 _341 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _343 = fast::clamp(dot(_313, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _345 = 1.0 - precise::min(_305, 1.0);
    float _346 = _345 * _345;
    float3 _348 = fast::normalize(_341 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _352 = abs(dot(_313, _341));
    float _353 = _352 + 9.9999997473787516355514526367188e-06;
    float3 _354 = float3(_343);
    float3 _356 = float3(fast::clamp(dot(_341, _348), 0.0, 1.0));
    float _359 = mix(1.0, 0.662251651287078857421875, _346);
    float3 _360 = float3(0.5 * _346);
    float3 _364 = _360 + (((_356 * 2.0) * _356) * _346);
    float _365 = _364.x;
    float3 _366 = float3(1.0) - _354;
    float _367 = _366.x;
    float3 _373 = float3(1.0) - precise::max(float3(_353), float3(0.100000001490116119384765625));
    float _374 = _373.x;
    float _378 = (((_374 * _374) * _374) * _374) * _374;
    float _384 = 1.0 - _305;
    float _385 = _384 * _384;
    float _386 = precise::max(_385, 0.001000000047497451305389404296875);
    float _387 = _386 * _386;
    float _389 = fast::clamp(dot(_313, _348), 0.0, 1.0);
    float _393 = (((_389 * _387) - _389) * _389) + 1.0;
    float _401 = sqrt((((((-9.9999997473787516355514526367188e-06) - _352) * _387) + _353) * _353) + _387);
    float3 _416 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    uint2 _430 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _432 = _430.x;
    uint _443 = ((uint(_318.y * float(_430.y)) * _432) + uint(_318.x * float(_432))) * 8u;
    float3 _444 = fast::normalize(in.in_var_TEXCOORD2.xyz);
    float3 _445 = -_444;
    float _447 = 6.0 - (_305 * 6.0);
    float _449 = fast::clamp(dot(_445, _313), 0.0, 1.0);
    float4 _453 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_449, _305), level(0.0));
    float3 _456 = mix(_453.xxx, _453.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _459 = Fwd_RandomRotations.read(uint2(uint2(_322)), 0u);
    float _460 = _459.w;
    float _462 = fast::clamp(1.0 - _460, 0.0, 1.0);
    float _465 = fast::clamp(1.0 - (_460 * 1.5), 0.0, 1.0);
    float _466 = _462 * _462;
    float _468 = precise::max(_465 * _465, 0.300000011920928955078125);
    float _473 = fast::clamp((powr(_449 + _468, _305) - 1.0) + _468, 0.0, 1.0);
    float3 _477;
    float3 _480;
    _477 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _416, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _348), 0.0, 1.0), 5.0))) * ((_387 / (_393 * _393)) * (0.5 / ((_343 * _401) + (_353 * sqrt(((((-_343) * _387) + _343) * _343) + _387)))))) * _343) * _339;
    _480 = _339 * (_354 * ((mix(1.0, _365, (((_367 * _367) * _367) * _367) * _367) * mix(1.0, _365, _378)) * _359)).x;
    float3 _478;
    float3 _481;
    float _483;
    int _485;
    uint _487;
    uint _489;
    int _492;
    float _482 = 0.0;
    int _484 = -1;
    uint _486 = Fwd_TileLightMask._m0[_443];
    uint _488 = 0u;
    for (;;)
    {
        _492 = _484;
        _487 = _486;
        _489 = _488;
        int _493;
        uint _495;
        uint _496;
        for (;;)
        {
            if (_489 < 8u)
            {
                _493 = int(spvFindLSB(_487 & uint((_492 < 31) ? (~((1 << ((_492 + 1) & 31)) - 1)) : 0)));
                if (_493 >= 0)
                {
                    _485 = _493;
                    break;
                }
                _496 = _489 + 1u;
                _495 = Fwd_TileLightMask._m0[_496 + _443];
                _492 = _493;
                _487 = _495;
                _489 = _496;
                continue;
            }
            else
            {
                _485 = _492;
                break;
            }
        }
        uint _517 = uint(_485) + (_489 * 32u);
        int _520 = int(Fwd_TiledLightsShadeInfo._m0[_517].lightType);
        if ((_485 < 0) || (_520 > 4))
        {
            break;
        }
        if (((_520 == 1) && (_482 < 1.0)) && true)
        {
            float3 _543 = Fwd_TiledLightsShadeInfo._m0[_517].posRad.xyz - (in.in_var_TEXCOORD2.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _547 = dot(Fwd_TiledLightsShadeInfo._m0[_517].projectorMatrix[0u].xyz, _543);
            float _551 = dot(Fwd_TiledLightsShadeInfo._m0[_517].projectorMatrix[1u].xyz, _543);
            float _555 = dot(Fwd_TiledLightsShadeInfo._m0[_517].projectorMatrix[2u].xyz, _543);
            float3 _556 = float3(_547, _551, _555);
            float3 _667;
            float3 _668;
            float _669;
            if (((abs(_547) < 1.0) && (abs(_551) < 1.0)) && (abs(_555) < 1.0))
            {
                float3 _567 = _556 * _556;
                float3 _568 = _567.yzx;
                float3 _569 = _567.zxy;
                float3 _582 = (_556 * sqrt((float3(1.0) - ((_568 + _569) * 0.5)) + ((_568 * _569) * 0.3333333432674407958984375))) * 1.0;
                float _588 = fast::clamp(fast::clamp(1.0 + dot(_582, -_582), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_517].attenuationParams)[1], 0.0, 1.0);
                float _604 = (1.0 - _482) * (((_588 * _588) * (3.0 - (2.0 * _588))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_517].attenuationParams)[0]);
                float _606 = float(Fwd_TiledLightsShadeInfo._m0[_517].resIndex & 65535u);
                float4 _610 = float4(_313, _606);
                float3 _620 = Fwd_TiledLightsShadeInfo._m0[_517].color.xyz * _604;
                float3 _631 = fast::normalize(reflect(_444, _313));
                float3 _637 = select((_543 + Fwd_TiledLightsShadeInfo._m0[_517].shadowMatrix[0u].xyz) / _631, (_543 + Fwd_TiledLightsShadeInfo._m0[_517].shadowMatrix[1u].xyz) / _631, _631 > float3(0.0));
                float4 _650 = float4((-_543) + (_631 * precise::min(precise::min(_637.x, _637.y), _637.z)), _606);
                float4 _654 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _650.xyz, uint(rint(_650.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_517].resIndex >> 24u) & 255u), _447)));
                _667 = _477 + ((((float3(_654.xyz) * _456).xyz * _620) * _473) * Fwd_TiledLightsShadeInfo._m0[_517].color.w);
                _668 = _480 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _610.xyz, uint(rint(_610.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_517].resIndex >> 16u) & 255u))).xyz).xyz * _620) * _466);
                _669 = _482 + _604;
            }
            else
            {
                _667 = _477;
                _668 = _480;
                _669 = _482;
            }
            _478 = _667;
            _481 = _668;
            _483 = _669;
        }
        else
        {
            _478 = _477;
            _481 = _480;
            _483 = _482;
        }
        _477 = _478;
        _480 = _481;
        _482 = _483;
        _484 = _485;
        _486 = _487;
        _488 = _489;
        continue;
    }
    float3 _673;
    float3 _675;
    _673 = _477;
    _675 = _480;
    uint _671;
    float3 _674;
    float3 _676;
    uint _678;
    int _680;
    uint _670 = _487;
    uint _677 = _489;
    int _679 = _485;
    for (;;)
    {
        if (_679 < 0)
        {
            break;
        }
        uint _719 = uint(_679) + (_677 * 32u);
        int _722 = int(Fwd_TiledLightsShadeInfo._m0[_719].lightType);
        float3 _733 = in.in_var_TEXCOORD2.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _734 = Fwd_TiledLightsShadeInfo._m0[_719].posRad.xyz - _733;
        float _737 = length(_734);
        if ((true && (_722 > 4)) && (_737 < Fwd_TiledLightsShadeInfo._m0[_719].posRad.w))
        {
            float3 _743 = fast::normalize(_734);
            float _752 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_719].posRad.w - _737) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_719].posRad.w), 0.0, 1.0);
            float _756 = 1.0 + (precise::max(_737 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_719].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_719].attenuationParams)[0]);
            float _759 = (_752 * _752) / (_756 * _756);
            float3 _760 = Fwd_TiledLightsShadeInfo._m0[_719].color.xyz * _759;
            float3 _857;
            bool _858;
            bool _859;
            if (_722 == 6)
            {
                float3 _854;
                bool _855;
                bool _856;
                if (_759 > 0.0)
                {
                    float4 _818 = float4(_733, 1.0) * Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix;
                    float _819 = _818.w;
                    float2 _822 = _818.xy / float2(_819);
                    float _824 = _822.x;
                    float _825 = _822.y;
                    bool _831 = ((_819 < 0.0) || (precise::min(_824, _825) < 0.0)) || (precise::max(_824, _825) > 1.0);
                    float3 _848;
                    if (_831)
                    {
                        _848 = _760;
                    }
                    else
                    {
                        float3 _842 = float3(_824, _825, float(Fwd_TiledLightsShadeInfo._m0[_719].resIndex & 65535u));
                        _848 = _760 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _842.xy, uint(rint(_842.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_719].resIndex >> 16u) & 255u))).xxx;
                    }
                    _854 = _848;
                    _855 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_719].shadowParams)[0] > 0.0) ? true : false;
                    _856 = _831 ? true : false;
                }
                else
                {
                    _854 = _760;
                    _855 = false;
                    _856 = false;
                }
                _857 = _854;
                _858 = _855;
                _859 = _856;
            }
            else
            {
                bool _765 = _722 == 7;
                bool _807;
                if (_765)
                {
                    float3 _768 = abs(_734);
                    float _769 = _768.x;
                    float _770 = _768.y;
                    float _772 = _768.z;
                    _807 = Fwd_TiledLightsShadeInfo._m0[_719].resIndex != uint((((int(_769 > _770) * int(_769 > _772)) * int(_734.x == _769)) + ((int(_769 <= _770) * int(_770 > _772)) * (2 + int(_734.y == _770)))) + ((int(_769 <= _772) * int(_770 <= _772)) * (4 + int(_734.z == _772))));
                }
                else
                {
                    _807 = false;
                }
                _857 = _760;
                _858 = _765 ? true : false;
                _859 = _807;
            }
            float3 _1833;
            float3 _1834;
            if (!_859)
            {
                float _874;
                if (_858)
                {
                    uint3 _869 = uint3(int3(_325, _326, int(Fwd_TiledLightsShadeInfo._m0[_719].shadowMaskIndex)));
                    _874 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_869.xy), uint(_869.z), 0u)).x;
                }
                else
                {
                    _874 = 1.0;
                }
                float3 _875 = _857 * _874;
                float _882 = fast::clamp(dot(_313, _743), 0.0, 1.0);
                float3 _1826;
                float3 _1827;
                if (_722 == 8)
                {
                    float _938 = float(Fwd_TiledLightsShadeInfo._m0[_719].resIndex & 65535u);
                    float3 _1824;
                    float3 _1825;
                    do
                    {
                        float3 _945 = float3(Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[0].z);
                        float3 _949 = float3(Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[1].z);
                        float3 _953 = float3(Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[2].z);
                        float3 _957 = float3(Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[3].z);
                        uint _959 = uint(Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[0].w);
                        bool _961 = Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[1].w != 0.0;
                        bool _963 = Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[2].w != 0.0;
                        float3 _973 = _945 - in.in_var_TEXCOORD2.xyz;
                        bool _975 = dot(_973, cross(_949 - _945, _957 - _945)) < 0.0;
                        bool _976 = !_961;
                        if (_975 && _976)
                        {
                            _1824 = float3(0.0);
                            _1825 = float3(0.0);
                            break;
                        }
                        float _982 = fast::clamp(dot(_313, _445), 0.0, 1.0);
                        float2 _987 = (float2(precise::max(_385, 0.0199999995529651641845703125), sqrt(1.0 - _982)) * 0.984375) + float2(0.0078125);
                        float4 _991 = LTCTex_1.sample(SampStateTrilinearClamp, _987, level(0.0));
                        float4 _995 = LTCTex_2.sample(SampStateTrilinearClamp, _987, level(0.0));
                        float3x3 _1002 = float3x3(float3(_991.x, 0.0, _991.z), float3(0.0, 1.0, 0.0), float3(_991.y, 0.0, _991.w));
                        float3 _1005 = fast::normalize(_445 - (_313 * _982));
                        float3 _1006 = cross(_313, _1005);
                        float3 _1814;
                        float3 _1815;
                        if (_959 == 1u)
                        {
                            float3x3 _1504 = float3x3(_1005, _1006, _313);
                            float3x3 _1505 = _1504 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1506 = _973 * _1505;
                            float3 _1507 = _949 - in.in_var_TEXCOORD2.xyz;
                            float3 _1508 = _1507 * _1505;
                            float3 _1509 = _953 - in.in_var_TEXCOORD2.xyz;
                            float3 _1511 = _957 - in.in_var_TEXCOORD2.xyz;
                            float3 _1512 = _1511 * _1505;
                            float3 _1555;
                            if (_963)
                            {
                                float3 _1515 = _1508 - _1506;
                                float3 _1516 = _1512 - _1506;
                                float3 _1517 = cross(_1515, _1516);
                                float _1518 = dot(_1517, _1517);
                                float _1519 = dot(_1517, _1506);
                                float3 _1523 = ((_1517 * _1519) / float3(_1518)) - _1506;
                                float _1524 = dot(_1515, _1516);
                                float _1526 = 1.0 / dot(_1515, _1515);
                                float3 _1529 = _1516 - ((_1515 * _1524) * _1526);
                                float _1532 = dot(_1529, _1523) / dot(_1529, _1529);
                                float3 _1547 = float3(float2(0.125) + (float2((dot(_1515, _1523) * _1526) - ((_1524 * _1526) * _1532), _1532) * 0.75), _938);
                                _1555 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1547.xy, uint(rint(_1547.z)), level(log(2048.0 * (abs(_1519) / powr(_1518, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1555 = float3(1.0);
                            }
                            float3 _1556 = fast::normalize(_1506);
                            float3 _1557 = fast::normalize(_1508);
                            float3 _1558 = fast::normalize(_1509 * _1505);
                            float3 _1559 = fast::normalize(_1512);
                            float _1560 = dot(_1556, _1557);
                            float _1561 = abs(_1560);
                            float _1569 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1561)) * _1561)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1561) * _1561));
                            float _1580 = dot(_1557, _1558);
                            float _1581 = abs(_1580);
                            float _1589 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1581)) * _1581)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1581) * _1581));
                            float _1601 = dot(_1558, _1559);
                            float _1602 = abs(_1601);
                            float _1610 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1602)) * _1602)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1602) * _1602));
                            float _1622 = dot(_1559, _1556);
                            float _1623 = abs(_1622);
                            float _1631 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1623)) * _1623)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1623) * _1623));
                            float3 _1642 = (((cross(_1556, _1557) * ((_1560 > 0.0) ? _1569 : ((0.5 * rsqrt(precise::max(1.0 - (_1560 * _1560), 1.0000000116860974230803549289703e-07))) - _1569))) + (cross(_1557, _1558) * ((_1580 > 0.0) ? _1589 : ((0.5 * rsqrt(precise::max(1.0 - (_1580 * _1580), 1.0000000116860974230803549289703e-07))) - _1589)))) + (cross(_1558, _1559) * ((_1601 > 0.0) ? _1610 : ((0.5 * rsqrt(precise::max(1.0 - (_1601 * _1601), 1.0000000116860974230803549289703e-07))) - _1610)))) + (cross(_1559, _1556) * ((_1622 > 0.0) ? _1631 : ((0.5 * rsqrt(precise::max(1.0 - (_1622 * _1622), 1.0000000116860974230803549289703e-07))) - _1631)));
                            float _1643 = length(_1642);
                            float _1644 = _1642.z;
                            float3x3 _1661 = _1504 * _1002;
                            float3 _1662 = _973 * _1661;
                            float3 _1663 = _1507 * _1661;
                            float3 _1665 = _1511 * _1661;
                            float3 _1708;
                            if (_963)
                            {
                                float3 _1668 = _1663 - _1662;
                                float3 _1669 = _1665 - _1662;
                                float3 _1670 = cross(_1668, _1669);
                                float _1671 = dot(_1670, _1670);
                                float _1672 = dot(_1670, _1662);
                                float3 _1676 = ((_1670 * _1672) / float3(_1671)) - _1662;
                                float _1677 = dot(_1668, _1669);
                                float _1679 = 1.0 / dot(_1668, _1668);
                                float3 _1682 = _1669 - ((_1668 * _1677) * _1679);
                                float _1685 = dot(_1682, _1676) / dot(_1682, _1682);
                                float3 _1700 = float3(float2(0.125) + (float2((dot(_1668, _1676) * _1679) - ((_1677 * _1679) * _1685), _1685) * 0.75), _938);
                                _1708 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1700.xy, uint(rint(_1700.z)), level(log(2048.0 * (abs(_1672) / powr(_1671, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1708 = float3(1.0);
                            }
                            float3 _1709 = fast::normalize(_1662);
                            float3 _1710 = fast::normalize(_1663);
                            float3 _1711 = fast::normalize(_1509 * _1661);
                            float3 _1712 = fast::normalize(_1665);
                            float _1713 = dot(_1709, _1710);
                            float _1714 = abs(_1713);
                            float _1722 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1714)) * _1714)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1714) * _1714));
                            float _1733 = dot(_1710, _1711);
                            float _1734 = abs(_1733);
                            float _1742 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1734)) * _1734)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1734) * _1734));
                            float _1754 = dot(_1711, _1712);
                            float _1755 = abs(_1754);
                            float _1763 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1755)) * _1755)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1755) * _1755));
                            float _1775 = dot(_1712, _1709);
                            float _1776 = abs(_1775);
                            float _1784 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1776)) * _1776)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1776) * _1776));
                            float3 _1795 = (((cross(_1709, _1710) * ((_1713 > 0.0) ? _1722 : ((0.5 * rsqrt(precise::max(1.0 - (_1713 * _1713), 1.0000000116860974230803549289703e-07))) - _1722))) + (cross(_1710, _1711) * ((_1733 > 0.0) ? _1742 : ((0.5 * rsqrt(precise::max(1.0 - (_1733 * _1733), 1.0000000116860974230803549289703e-07))) - _1742)))) + (cross(_1711, _1712) * ((_1754 > 0.0) ? _1763 : ((0.5 * rsqrt(precise::max(1.0 - (_1754 * _1754), 1.0000000116860974230803549289703e-07))) - _1763)))) + (cross(_1712, _1709) * ((_1775 > 0.0) ? _1784 : ((0.5 * rsqrt(precise::max(1.0 - (_1775 * _1775), 1.0000000116860974230803549289703e-07))) - _1784)));
                            float _1796 = length(_1795);
                            float _1797 = _1795.z;
                            _1814 = float3(_1643 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_975 ? (-_1644) : _1644) / _1643) * 0.5) + 0.5, _1643) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1555;
                            _1815 = float3(_1796 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_975 ? (-_1797) : _1797) / _1796) * 0.5) + 0.5, _1796) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1708;
                        }
                        else
                        {
                            float3 _1502;
                            float3 _1503;
                            if (_959 == 2u)
                            {
                                float3 _1025;
                                float3 _1027;
                                float3 _1029;
                                float3 _1264;
                                do
                                {
                                    float3x3 _1018 = float3x3(_1005, _1006, _313);
                                    float3 _1019 = _973 * _1018;
                                    float3 _1021 = (_949 - in.in_var_TEXCOORD2.xyz) * _1018;
                                    float3 _1023 = (_953 - in.in_var_TEXCOORD2.xyz) * _1018;
                                    _1025 = (_1019 + _1023) * 0.5;
                                    _1027 = (_1021 - _1023) * 0.5;
                                    _1029 = (_1021 - _1019) * 0.5;
                                    float3 _1030 = _1025 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1031 = _1027 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1032 = _1029 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _1034 = dot(cross(_1031, _1032), _1030);
                                    bool _1035 = _1034 < 9.9999999747524270787835121154785e-07;
                                    if (_976 && _1035)
                                    {
                                        _1264 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_961 && _1035) && (_1034 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1264 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1045 = dot(_1031, _1031);
                                    float _1046 = dot(_1032, _1032);
                                    float _1047 = dot(_1031, _1032);
                                    float _1049 = _1045 * _1046;
                                    float _1102;
                                    float _1103;
                                    float3 _1104;
                                    float3 _1105;
                                    if ((abs(_1047) / sqrt(_1049)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1062 = _1045 + _1046;
                                        float _1067 = 2.0 * sqrt(((-_1047) * _1047) + _1049);
                                        float _1070 = 0.5 * sqrt(_1062 - _1067);
                                        float _1073 = 0.5 * sqrt(_1062 + _1067);
                                        float _1074 = _1070 + _1073;
                                        float _1075 = _1070 - _1073;
                                        float _1076 = _1074 * _1074;
                                        float _1077 = _1075 * _1075;
                                        float3 _1096;
                                        float3 _1097;
                                        if (_1045 > _1046)
                                        {
                                            float3 _1089 = _1031 * _1047;
                                            _1096 = _1089 + (_1032 * (_1077 - _1045));
                                            _1097 = _1089 + (_1032 * (_1076 - _1045));
                                        }
                                        else
                                        {
                                            float3 _1082 = _1032 * _1047;
                                            _1096 = _1082 + (_1031 * (_1077 - _1046));
                                            _1097 = _1082 + (_1031 * (_1076 - _1046));
                                        }
                                        _1102 = 1.0 / _1077;
                                        _1103 = 1.0 / _1076;
                                        _1104 = fast::normalize(_1096);
                                        _1105 = fast::normalize(_1097);
                                    }
                                    else
                                    {
                                        float _1056 = 1.0 / _1045;
                                        float _1057 = 1.0 / _1046;
                                        _1102 = _1057;
                                        _1103 = _1056;
                                        _1104 = _1032 * sqrt(_1057);
                                        _1105 = _1031 * sqrt(_1056);
                                    }
                                    float3 _1106 = cross(_1105, _1104);
                                    float3 _1112;
                                    if (dot(_1030, _1106) < 0.0)
                                    {
                                        _1112 = _1106 * (-1.0);
                                    }
                                    else
                                    {
                                        _1112 = _1106;
                                    }
                                    float _1113 = dot(_1112, _1030);
                                    float _1115 = dot(_1105, _1030) / _1113;
                                    float _1117 = dot(_1104, _1030) / _1113;
                                    float _1118 = _1113 * _1113;
                                    float _1119 = _1103 * _1118;
                                    float _1120 = _1102 * _1118;
                                    float _1121 = _1119 * _1120;
                                    float _1123 = 1.0 + (_1115 * _1115);
                                    float _1124 = _1117 * _1117;
                                    float4 _1134 = float4(_1121, ((_1121 * (_1123 + _1124)) - _1119) - _1120, (1.0 - (_1119 * _1123)) - (_1120 * (1.0 + _1124)), 1.0);
                                    float2 _1136 = _1134.yz * float2(0.3333333432674407958984375);
                                    float _1138 = _1136.y;
                                    float _1139 = _1136.x;
                                    float _1140 = -_1138;
                                    float _1142 = (_1140 * _1138) + _1139;
                                    float _1143 = -_1139;
                                    float _1145 = (_1143 * _1138) + _1121;
                                    float _1148 = dot(float2(_1138, _1143), float4(_1134.x, _1136.x, _1136.y, _1134.w).xy);
                                    float _1158 = sqrt(dot(float2(4.0 * _1142, -_1145), float3(_1142, _1145, _1148).zy));
                                    float _1161 = precise::atan2(_1158, -((((-2.0) * _1138) * _1142) + _1145)) * 0.3333333432674407958984375;
                                    float _1164 = 2.0 * sqrt(-_1142);
                                    float _1166 = _1164 * cos(_1161);
                                    float _1169 = _1164 * cos(_1161 + 2.0943334102630615234375);
                                    float _1174 = (((_1166 + _1169) > (2.0 * _1138)) ? _1166 : _1169) - _1138;
                                    float _1175 = -_1121;
                                    float _1177 = 2.0 * _1139;
                                    float _1183 = precise::atan2(_1121 * _1158, -((_1175 * _1145) + (_1177 * _1148))) * 0.3333333432674407958984375;
                                    float _1186 = 2.0 * sqrt(-_1148);
                                    float _1188 = _1186 * cos(_1183);
                                    float _1191 = _1186 * cos(_1183 + 2.0943334102630615234375);
                                    float _1195 = (((_1188 + _1191) < _1177) ? _1188 : _1191) + _1139;
                                    float _1198 = ((-_1174) * _1195) - _1175;
                                    float _1206 = _1175 / _1195;
                                    float _1207 = ((_1139 * _1198) - (_1138 * (_1174 * _1175))) / ((_1140 * _1198) + (_1139 * _1195));
                                    float3 _1208 = float3(_1206, _1207, _1174);
                                    float3 _1223;
                                    if ((_1206 < _1207) && (_1206 < _1174))
                                    {
                                        _1223 = _1208.yxz;
                                    }
                                    else
                                    {
                                        float3 _1221;
                                        if ((_1174 < _1206) && (_1174 < _1207))
                                        {
                                            _1221 = _1208.xzy;
                                        }
                                        else
                                        {
                                            _1221 = _1208;
                                        }
                                        _1223 = _1221;
                                    }
                                    float _1238 = -_1223.y;
                                    float _1240 = sqrt(_1238 / _1223.z);
                                    float _1242 = sqrt(_1238 / _1223.x);
                                    float _1250 = (_1240 * _1242) * rsqrt((1.0 + (_1240 * _1240)) * (1.0 + (_1242 * _1242)));
                                    _1264 = float3(_1250 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1119 * _1115) / (_1119 - _1223.y), (_1120 * _1117) / (_1120 - _1223.y), 1.0) * transpose(float3x3(_1105, _1104, _1112))).z * 0.5) + 0.5, _1250) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1501;
                                do
                                {
                                    float3 _1267 = _1025 * _1002;
                                    float3 _1268 = _1027 * _1002;
                                    float3 _1269 = _1029 * _1002;
                                    float _1271 = dot(cross(_1268, _1269), _1267);
                                    bool _1272 = _1271 < 9.9999999747524270787835121154785e-07;
                                    if (_976 && _1272)
                                    {
                                        _1501 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_961 && _1272) && (_1271 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1501 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1282 = dot(_1268, _1268);
                                    float _1283 = dot(_1269, _1269);
                                    float _1284 = dot(_1268, _1269);
                                    float _1286 = _1282 * _1283;
                                    float _1339;
                                    float _1340;
                                    float3 _1341;
                                    float3 _1342;
                                    if ((abs(_1284) / sqrt(_1286)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1299 = _1282 + _1283;
                                        float _1304 = 2.0 * sqrt(((-_1284) * _1284) + _1286);
                                        float _1307 = 0.5 * sqrt(_1299 - _1304);
                                        float _1310 = 0.5 * sqrt(_1299 + _1304);
                                        float _1311 = _1307 + _1310;
                                        float _1312 = _1307 - _1310;
                                        float _1313 = _1311 * _1311;
                                        float _1314 = _1312 * _1312;
                                        float3 _1333;
                                        float3 _1334;
                                        if (_1282 > _1283)
                                        {
                                            float3 _1326 = _1268 * _1284;
                                            _1333 = _1326 + (_1269 * (_1314 - _1282));
                                            _1334 = _1326 + (_1269 * (_1313 - _1282));
                                        }
                                        else
                                        {
                                            float3 _1319 = _1269 * _1284;
                                            _1333 = _1319 + (_1268 * (_1314 - _1283));
                                            _1334 = _1319 + (_1268 * (_1313 - _1283));
                                        }
                                        _1339 = 1.0 / _1314;
                                        _1340 = 1.0 / _1313;
                                        _1341 = fast::normalize(_1333);
                                        _1342 = fast::normalize(_1334);
                                    }
                                    else
                                    {
                                        float _1293 = 1.0 / _1282;
                                        float _1294 = 1.0 / _1283;
                                        _1339 = _1294;
                                        _1340 = _1293;
                                        _1341 = _1269 * sqrt(_1294);
                                        _1342 = _1268 * sqrt(_1293);
                                    }
                                    float3 _1343 = cross(_1342, _1341);
                                    float3 _1349;
                                    if (dot(_1267, _1343) < 0.0)
                                    {
                                        _1349 = _1343 * (-1.0);
                                    }
                                    else
                                    {
                                        _1349 = _1343;
                                    }
                                    float _1350 = dot(_1349, _1267);
                                    float _1352 = dot(_1342, _1267) / _1350;
                                    float _1354 = dot(_1341, _1267) / _1350;
                                    float _1355 = _1350 * _1350;
                                    float _1356 = _1340 * _1355;
                                    float _1357 = _1339 * _1355;
                                    float _1358 = _1356 * _1357;
                                    float _1360 = 1.0 + (_1352 * _1352);
                                    float _1361 = _1354 * _1354;
                                    float4 _1371 = float4(_1358, ((_1358 * (_1360 + _1361)) - _1356) - _1357, (1.0 - (_1356 * _1360)) - (_1357 * (1.0 + _1361)), 1.0);
                                    float2 _1373 = _1371.yz * float2(0.3333333432674407958984375);
                                    float _1375 = _1373.y;
                                    float _1376 = _1373.x;
                                    float _1377 = -_1375;
                                    float _1379 = (_1377 * _1375) + _1376;
                                    float _1380 = -_1376;
                                    float _1382 = (_1380 * _1375) + _1358;
                                    float _1385 = dot(float2(_1375, _1380), float4(_1371.x, _1373.x, _1373.y, _1371.w).xy);
                                    float _1395 = sqrt(dot(float2(4.0 * _1379, -_1382), float3(_1379, _1382, _1385).zy));
                                    float _1398 = precise::atan2(_1395, -((((-2.0) * _1375) * _1379) + _1382)) * 0.3333333432674407958984375;
                                    float _1401 = 2.0 * sqrt(-_1379);
                                    float _1403 = _1401 * cos(_1398);
                                    float _1406 = _1401 * cos(_1398 + 2.0943334102630615234375);
                                    float _1411 = (((_1403 + _1406) > (2.0 * _1375)) ? _1403 : _1406) - _1375;
                                    float _1412 = -_1358;
                                    float _1414 = 2.0 * _1376;
                                    float _1420 = precise::atan2(_1358 * _1395, -((_1412 * _1382) + (_1414 * _1385))) * 0.3333333432674407958984375;
                                    float _1423 = 2.0 * sqrt(-_1385);
                                    float _1425 = _1423 * cos(_1420);
                                    float _1428 = _1423 * cos(_1420 + 2.0943334102630615234375);
                                    float _1432 = (((_1425 + _1428) < _1414) ? _1425 : _1428) + _1376;
                                    float _1435 = ((-_1411) * _1432) - _1412;
                                    float _1443 = _1412 / _1432;
                                    float _1444 = ((_1376 * _1435) - (_1375 * (_1411 * _1412))) / ((_1377 * _1435) + (_1376 * _1432));
                                    float3 _1445 = float3(_1443, _1444, _1411);
                                    float3 _1460;
                                    if ((_1443 < _1444) && (_1443 < _1411))
                                    {
                                        _1460 = _1445.yxz;
                                    }
                                    else
                                    {
                                        float3 _1458;
                                        if ((_1411 < _1443) && (_1411 < _1444))
                                        {
                                            _1458 = _1445.xzy;
                                        }
                                        else
                                        {
                                            _1458 = _1445;
                                        }
                                        _1460 = _1458;
                                    }
                                    float _1475 = -_1460.y;
                                    float _1477 = sqrt(_1475 / _1460.z);
                                    float _1479 = sqrt(_1475 / _1460.x);
                                    float _1487 = (_1477 * _1479) * rsqrt((1.0 + (_1477 * _1477)) * (1.0 + (_1479 * _1479)));
                                    _1501 = float3(_1487 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1356 * _1352) / (_1356 - _1460.y), (_1357 * _1354) / (_1357 - _1460.y), 1.0) * transpose(float3x3(_1342, _1341, _1349))).z * 0.5) + 0.5, _1487) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1502 = _1264;
                                _1503 = _1501;
                            }
                            else
                            {
                                _1502 = float3(0.0);
                                _1503 = float3(0.0);
                            }
                            _1814 = _1502;
                            _1815 = _1503;
                        }
                        _1824 = _1814;
                        _1825 = _1815 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_719].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD2.xyz, _313), 0.0, 1.0)) * _995.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _995.y));
                        break;
                    } while(false);
                    _1826 = _1824;
                    _1827 = _1825;
                }
                else
                {
                    float3 _888 = fast::normalize(_341 + _743);
                    float3 _891 = float3(_882);
                    float3 _892 = float3(fast::clamp(dot(_341, _888), 0.0, 1.0));
                    float3 _896 = _360 + (((_892 * 2.0) * _892) * _346);
                    float _897 = _896.x;
                    float3 _898 = float3(1.0) - _891;
                    float _899 = _898.x;
                    float3 _910;
                    _910.x = (_891 * ((mix(1.0, _897, (((_899 * _899) * _899) * _899) * _899) * mix(1.0, _897, _378)) * _359)).x;
                    float _912 = fast::clamp(dot(_313, _888), 0.0, 1.0);
                    float _916 = (((_912 * _387) - _912) * _912) + 1.0;
                    _1826 = _910;
                    _1827 = (mix(PER_MATERIAL.MatSpecColor.xyz, _416, float3(powr(1.0 - fast::clamp(dot(_743, _888), 0.0, 1.0), 5.0))) * ((_387 / (_916 * _916)) * (0.5 / ((_882 * _401) + (_353 * sqrt(((((-_882) * _387) + _882) * _882) + _387)))))) * _882;
                }
                _1833 = _673 + (_1827 * _875);
                _1834 = _675 + (_875 * _1826.x);
            }
            else
            {
                _1833 = _673;
                _1834 = _675;
            }
            _674 = _1833;
            _676 = _1834;
        }
        else
        {
            _674 = _673;
            _676 = _675;
        }
        _671 = _670;
        _678 = _677;
        int _1837;
        uint _1839;
        uint _1840;
        int _1836 = _679;
        for (;;)
        {
            if (_678 < 8u)
            {
                _1837 = int(spvFindLSB(_671 & uint((_1836 < 31) ? (~((1 << ((_1836 + 1) & 31)) - 1)) : 0)));
                if (_1837 >= 0)
                {
                    _680 = _1837;
                    break;
                }
                _1840 = _678 + 1u;
                _1839 = Fwd_TileLightMask._m0[_1840 + _443];
                _1836 = _1837;
                _671 = _1839;
                _678 = _1840;
                continue;
            }
            else
            {
                _680 = _1836;
                break;
            }
        }
        _670 = _671;
        _673 = _674;
        _675 = _676;
        _677 = _678;
        _679 = _680;
        continue;
    }
    float3 _690 = (_675 * (((_279 * _279) * PER_MATERIAL.MatDifColor.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _673;
    float4 _691 = float4(_690.x, _690.y, _690.z, float4(0.0).w);
    float4 _694 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _695 = _694.x;
    _691.w = fast::clamp(powr((_695 * fast::clamp(fast::clamp((_695 * 2.0) - 1.0, 0.0, 1.0) + heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x, 0.0, 1.0)) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.x), PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.y), 0.0, 1.0);
    out.out_var_SV_Target0 = float4(_691.x, _691.y, _691.z, _691.w);
    return out;
}

