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
    char _m6_pad[64];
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

constant float3 _162 = {};
constant float3 _163 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> LTCTex_2 [[texture(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> Bump2Tex [[texture(5)]], texture2d<float> smoothnessTex [[texture(6)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(7)]], texture2d<float> BlendTex [[texture(8)]], texture2d<float> LTCTex_1 [[texture(9)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(10)]], texture2d_array<float> Fwd_SpotTexArray [[texture(11)]], texture2d<float> smoothness2Tex [[texture(12)]], texture2d<float> Fwd_RandomRotations [[texture(13)]], texture2d<float> diffuseTex [[texture(14)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(15)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1836;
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
            _1836 = float4(_205.x, _205.y, _205.z, float4(0.0).w);
            break;
        }
        float4 _224 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _225 = float3(_224.y, _224.x, _162.z);
        float2 _226 = _224.yx;
        _225.z = sqrt(fast::clamp(1.0 + dot(_226, -_226), 0.0, 1.0));
        float4 _239 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float4 _247 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _264 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
        float _270 = fast::clamp(powr((in.in_var_COLOR0.w * _264.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
        float2 _274 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float4 _277 = Diffuse2Tex.sample(ssMaterialAnisoHigh, _274);
        float3 _282 = float3(_270);
        float4 _287 = smoothness2Tex.sample(ssMaterialTrilinear, _274);
        float _289 = mix(PER_MATERIAL.MatSpecColor.w * _239.x, _287.x, _270);
        float3 _293 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _282);
        float4 _297 = Bump2Tex.sample(ssMaterialAnisoHigh, _274);
        float3 _298 = float3(_297.y, _297.x, _162.z);
        float2 _299 = _297.yx;
        _298.z = sqrt(fast::clamp(1.0 + dot(_299, -_299), 0.0, 1.0));
        float3 _311 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * mix(_225, _298, _282));
        float2 _316 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _321 = _316 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _324 = int(_321.x);
        int _325 = int(_321.y);
        int3 _327 = int4(_324, _325, 0, 0).xyz;
        float3 _338 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_327.xy), uint(_327.z), 0).x);
        float3 _340 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _342 = fast::clamp(dot(_311, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _344 = 1.0 - precise::min(_289, 1.0);
        float _345 = _344 * _344;
        float3 _347 = fast::normalize(_340 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _351 = abs(dot(_311, _340));
        float _352 = _351 + 9.9999997473787516355514526367188e-06;
        float3 _353 = float3(_342);
        float3 _355 = float3(fast::clamp(dot(_340, _347), 0.0, 1.0));
        float _358 = mix(1.0, 0.662251651287078857421875, _345);
        float3 _359 = float3(0.5 * _345);
        float3 _363 = _359 + (((_355 * 2.0) * _355) * _345);
        float _364 = _363.x;
        float3 _365 = float3(1.0) - _353;
        float _366 = _365.x;
        float3 _372 = float3(1.0) - precise::max(float3(_352), float3(0.100000001490116119384765625));
        float _373 = _372.x;
        float _377 = (((_373 * _373) * _373) * _373) * _373;
        float _383 = 1.0 - _289;
        float _384 = _383 * _383;
        float _385 = precise::max(_384, 0.001000000047497451305389404296875);
        float _386 = _385 * _385;
        float _388 = fast::clamp(dot(_311, _347), 0.0, 1.0);
        float _392 = (((_388 * _386) - _388) * _388) + 1.0;
        float _400 = sqrt((((((-9.9999997473787516355514526367188e-06) - _351) * _386) + _352) * _352) + _386);
        float3 _415 = float3(fast::clamp(dot(_293, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _429 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _431 = _429.x;
        uint _442 = ((uint(_316.y * float(_429.y)) * _431) + uint(_316.x * float(_431))) * 8u;
        float3 _443 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _444 = -_443;
        float _446 = 6.0 - (_289 * 6.0);
        float _448 = fast::clamp(dot(_444, _311), 0.0, 1.0);
        float4 _452 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_448, _289), level(0.0));
        float3 _455 = mix(_452.xxx, _452.yyy, _293);
        float4 _458 = Fwd_RandomRotations.read(uint2(uint2(_321)), 0u);
        float _459 = _458.w;
        float _461 = fast::clamp(1.0 - _459, 0.0, 1.0);
        float _464 = fast::clamp(1.0 - (_459 * 1.5), 0.0, 1.0);
        float _465 = _461 * _461;
        float _467 = precise::max(_464 * _464, 0.300000011920928955078125);
        float _472 = fast::clamp((powr(_448 + _467, _289) - 1.0) + _467, 0.0, 1.0);
        float3 _476;
        float3 _479;
        _476 = ((mix(_293, _415, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _347), 0.0, 1.0), 5.0))) * ((_386 / (_392 * _392)) * (0.5 / ((_342 * _400) + (_352 * sqrt(((((-_342) * _386) + _342) * _342) + _386)))))) * _342) * _338;
        _479 = _338 * (_353 * ((mix(1.0, _364, (((_366 * _366) * _366) * _366) * _366) * mix(1.0, _364, _377)) * _358)).x;
        float3 _477;
        float3 _480;
        float _482;
        int _484;
        uint _486;
        uint _488;
        int _491;
        float _481 = 0.0;
        int _483 = -1;
        uint _485 = Fwd_TileLightMask._m0[_442];
        uint _487 = 0u;
        for (;;)
        {
            _491 = _483;
            _486 = _485;
            _488 = _487;
            int _492;
            uint _494;
            uint _495;
            for (;;)
            {
                if (_488 < 8u)
                {
                    _492 = int(spvFindLSB(_486 & uint((_491 < 31) ? (~((1 << ((_491 + 1) & 31)) - 1)) : 0)));
                    if (_492 >= 0)
                    {
                        _484 = _492;
                        break;
                    }
                    _495 = _488 + 1u;
                    _494 = Fwd_TileLightMask._m0[_495 + _442];
                    _491 = _492;
                    _486 = _494;
                    _488 = _495;
                    continue;
                }
                else
                {
                    _484 = _491;
                    break;
                }
            }
            uint _516 = uint(_484) + (_488 * 32u);
            int _519 = int(Fwd_TiledLightsShadeInfo._m0[_516].lightType);
            if ((_484 < 0) || (_519 > 4))
            {
                break;
            }
            if (((_519 == 1) && (_481 < 1.0)) && true)
            {
                float3 _542 = Fwd_TiledLightsShadeInfo._m0[_516].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _546 = dot(Fwd_TiledLightsShadeInfo._m0[_516].projectorMatrix[0u].xyz, _542);
                float _550 = dot(Fwd_TiledLightsShadeInfo._m0[_516].projectorMatrix[1u].xyz, _542);
                float _554 = dot(Fwd_TiledLightsShadeInfo._m0[_516].projectorMatrix[2u].xyz, _542);
                float3 _555 = float3(_546, _550, _554);
                float3 _666;
                float3 _667;
                float _668;
                if (((abs(_546) < 1.0) && (abs(_550) < 1.0)) && (abs(_554) < 1.0))
                {
                    float3 _566 = _555 * _555;
                    float3 _567 = _566.yzx;
                    float3 _568 = _566.zxy;
                    float3 _581 = (_555 * sqrt((float3(1.0) - ((_567 + _568) * 0.5)) + ((_567 * _568) * 0.3333333432674407958984375))) * 1.0;
                    float _587 = fast::clamp(fast::clamp(1.0 + dot(_581, -_581), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_516].attenuationParams)[1], 0.0, 1.0);
                    float _603 = (1.0 - _481) * (((_587 * _587) * (3.0 - (2.0 * _587))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_516].attenuationParams)[0]);
                    float _605 = float(Fwd_TiledLightsShadeInfo._m0[_516].resIndex & 65535u);
                    float4 _609 = float4(_311, _605);
                    float3 _619 = Fwd_TiledLightsShadeInfo._m0[_516].color.xyz * _603;
                    float3 _630 = fast::normalize(reflect(_443, _311));
                    float3 _636 = select((_542 + Fwd_TiledLightsShadeInfo._m0[_516].shadowMatrix[0u].xyz) / _630, (_542 + Fwd_TiledLightsShadeInfo._m0[_516].shadowMatrix[1u].xyz) / _630, _630 > float3(0.0));
                    float4 _649 = float4((-_542) + (_630 * precise::min(precise::min(_636.x, _636.y), _636.z)), _605);
                    _666 = _476 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _649.xyz, uint(rint(_649.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_516].resIndex >> 24u) & 255u), _446))).xyz) * _455).xyz * _619) * _472) * Fwd_TiledLightsShadeInfo._m0[_516].color.w);
                    _667 = _479 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _609.xyz, uint(rint(_609.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_516].resIndex >> 16u) & 255u))).xyz).xyz * _619) * _465);
                    _668 = _481 + _603;
                }
                else
                {
                    _666 = _476;
                    _667 = _479;
                    _668 = _481;
                }
                _477 = _666;
                _480 = _667;
                _482 = _668;
            }
            else
            {
                _477 = _476;
                _480 = _479;
                _482 = _481;
            }
            _476 = _477;
            _479 = _480;
            _481 = _482;
            _483 = _484;
            _485 = _486;
            _487 = _488;
            continue;
        }
        float3 _672;
        float3 _674;
        _672 = _476;
        _674 = _479;
        uint _670;
        float3 _673;
        float3 _675;
        uint _677;
        int _679;
        uint _669 = _486;
        uint _676 = _488;
        int _678 = _484;
        for (;;)
        {
            if (_678 < 0)
            {
                break;
            }
            uint _696 = uint(_678) + (_676 * 32u);
            int _699 = int(Fwd_TiledLightsShadeInfo._m0[_696].lightType);
            float3 _710 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _711 = Fwd_TiledLightsShadeInfo._m0[_696].posRad.xyz - _710;
            float _714 = length(_711);
            if ((true && (_699 > 4)) && (_714 < Fwd_TiledLightsShadeInfo._m0[_696].posRad.w))
            {
                float3 _720 = fast::normalize(_711);
                float _729 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_696].posRad.w - _714) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_696].posRad.w), 0.0, 1.0);
                float _733 = 1.0 + (precise::max(_714 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_696].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_696].attenuationParams)[0]);
                float _736 = (_729 * _729) / (_733 * _733);
                float3 _737 = Fwd_TiledLightsShadeInfo._m0[_696].color.xyz * _736;
                float3 _834;
                bool _835;
                bool _836;
                if (_699 == 6)
                {
                    float3 _831;
                    bool _832;
                    bool _833;
                    if (_736 > 0.0)
                    {
                        float4 _795 = float4(_710, 1.0) * Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix;
                        float _796 = _795.w;
                        float2 _799 = _795.xy / float2(_796);
                        float _801 = _799.x;
                        float _802 = _799.y;
                        bool _808 = ((_796 < 0.0) || (precise::min(_801, _802) < 0.0)) || (precise::max(_801, _802) > 1.0);
                        float3 _825;
                        if (_808)
                        {
                            _825 = _737;
                        }
                        else
                        {
                            float3 _819 = float3(_801, _802, float(Fwd_TiledLightsShadeInfo._m0[_696].resIndex & 65535u));
                            _825 = _737 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _819.xy, uint(rint(_819.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_696].resIndex >> 16u) & 255u))).xxx;
                        }
                        _831 = _825;
                        _832 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_696].shadowParams)[0] > 0.0) ? true : false;
                        _833 = _808 ? true : false;
                    }
                    else
                    {
                        _831 = _737;
                        _832 = false;
                        _833 = false;
                    }
                    _834 = _831;
                    _835 = _832;
                    _836 = _833;
                }
                else
                {
                    bool _742 = _699 == 7;
                    bool _784;
                    if (_742)
                    {
                        float3 _745 = abs(_711);
                        float _746 = _745.x;
                        float _747 = _745.y;
                        float _749 = _745.z;
                        _784 = Fwd_TiledLightsShadeInfo._m0[_696].resIndex != uint((((int(_746 > _747) * int(_746 > _749)) * int(_711.x == _746)) + ((int(_746 <= _747) * int(_747 > _749)) * (2 + int(_711.y == _747)))) + ((int(_746 <= _749) * int(_747 <= _749)) * (4 + int(_711.z == _749))));
                    }
                    else
                    {
                        _784 = false;
                    }
                    _834 = _737;
                    _835 = _742 ? true : false;
                    _836 = _784;
                }
                float3 _1810;
                float3 _1811;
                if (!_836)
                {
                    float _851;
                    if (_835)
                    {
                        uint3 _846 = uint3(int3(_324, _325, int(Fwd_TiledLightsShadeInfo._m0[_696].shadowMaskIndex)));
                        _851 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_846.xy), uint(_846.z), 0u)).x;
                    }
                    else
                    {
                        _851 = 1.0;
                    }
                    float3 _852 = _834 * _851;
                    float _859 = fast::clamp(dot(_311, _720), 0.0, 1.0);
                    float3 _1803;
                    float3 _1804;
                    if (_699 == 8)
                    {
                        float _915 = float(Fwd_TiledLightsShadeInfo._m0[_696].resIndex & 65535u);
                        float3 _1801;
                        float3 _1802;
                        do
                        {
                            float3 _922 = float3(Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[0].z);
                            float3 _926 = float3(Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[1].z);
                            float3 _930 = float3(Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[2].z);
                            float3 _934 = float3(Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[3].z);
                            uint _936 = uint(Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[0].w);
                            bool _938 = Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[1].w != 0.0;
                            bool _940 = Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[2].w != 0.0;
                            float3 _950 = _922 - in.in_var_TEXCOORD3.xyz;
                            bool _952 = dot(_950, cross(_926 - _922, _934 - _922)) < 0.0;
                            bool _953 = !_938;
                            if (_952 && _953)
                            {
                                _1801 = float3(0.0);
                                _1802 = float3(0.0);
                                break;
                            }
                            float _959 = fast::clamp(dot(_311, _444), 0.0, 1.0);
                            float2 _964 = (float2(precise::max(_384, 0.0199999995529651641845703125), sqrt(1.0 - _959)) * 0.984375) + float2(0.0078125);
                            float4 _968 = LTCTex_1.sample(SampStateTrilinearClamp, _964, level(0.0));
                            float4 _972 = LTCTex_2.sample(SampStateTrilinearClamp, _964, level(0.0));
                            float3x3 _979 = float3x3(float3(_968.x, 0.0, _968.z), float3(0.0, 1.0, 0.0), float3(_968.y, 0.0, _968.w));
                            float3 _982 = fast::normalize(_444 - (_311 * _959));
                            float3 _983 = cross(_311, _982);
                            float3 _1791;
                            float3 _1792;
                            if (_936 == 1u)
                            {
                                float3x3 _1481 = float3x3(_982, _983, _311);
                                float3x3 _1482 = _1481 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1483 = _950 * _1482;
                                float3 _1484 = _926 - in.in_var_TEXCOORD3.xyz;
                                float3 _1485 = _1484 * _1482;
                                float3 _1486 = _930 - in.in_var_TEXCOORD3.xyz;
                                float3 _1488 = _934 - in.in_var_TEXCOORD3.xyz;
                                float3 _1489 = _1488 * _1482;
                                float3 _1532;
                                if (_940)
                                {
                                    float3 _1492 = _1485 - _1483;
                                    float3 _1493 = _1489 - _1483;
                                    float3 _1494 = cross(_1492, _1493);
                                    float _1495 = dot(_1494, _1494);
                                    float _1496 = dot(_1494, _1483);
                                    float3 _1500 = ((_1494 * _1496) / float3(_1495)) - _1483;
                                    float _1501 = dot(_1492, _1493);
                                    float _1503 = 1.0 / dot(_1492, _1492);
                                    float3 _1506 = _1493 - ((_1492 * _1501) * _1503);
                                    float _1509 = dot(_1506, _1500) / dot(_1506, _1506);
                                    float3 _1524 = float3(float2(0.125) + (float2((dot(_1492, _1500) * _1503) - ((_1501 * _1503) * _1509), _1509) * 0.75), _915);
                                    _1532 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1524.xy, uint(rint(_1524.z)), level(log(2048.0 * (abs(_1496) / powr(_1495, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1532 = float3(1.0);
                                }
                                float3 _1533 = fast::normalize(_1483);
                                float3 _1534 = fast::normalize(_1485);
                                float3 _1535 = fast::normalize(_1486 * _1482);
                                float3 _1536 = fast::normalize(_1489);
                                float _1537 = dot(_1533, _1534);
                                float _1538 = abs(_1537);
                                float _1546 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1538)) * _1538)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1538) * _1538));
                                float _1557 = dot(_1534, _1535);
                                float _1558 = abs(_1557);
                                float _1566 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1558)) * _1558)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1558) * _1558));
                                float _1578 = dot(_1535, _1536);
                                float _1579 = abs(_1578);
                                float _1587 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1579)) * _1579)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1579) * _1579));
                                float _1599 = dot(_1536, _1533);
                                float _1600 = abs(_1599);
                                float _1608 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1600)) * _1600)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1600) * _1600));
                                float3 _1619 = (((cross(_1533, _1534) * ((_1537 > 0.0) ? _1546 : ((0.5 * rsqrt(precise::max(1.0 - (_1537 * _1537), 1.0000000116860974230803549289703e-07))) - _1546))) + (cross(_1534, _1535) * ((_1557 > 0.0) ? _1566 : ((0.5 * rsqrt(precise::max(1.0 - (_1557 * _1557), 1.0000000116860974230803549289703e-07))) - _1566)))) + (cross(_1535, _1536) * ((_1578 > 0.0) ? _1587 : ((0.5 * rsqrt(precise::max(1.0 - (_1578 * _1578), 1.0000000116860974230803549289703e-07))) - _1587)))) + (cross(_1536, _1533) * ((_1599 > 0.0) ? _1608 : ((0.5 * rsqrt(precise::max(1.0 - (_1599 * _1599), 1.0000000116860974230803549289703e-07))) - _1608)));
                                float _1620 = length(_1619);
                                float _1621 = _1619.z;
                                float3x3 _1638 = _1481 * _979;
                                float3 _1639 = _950 * _1638;
                                float3 _1640 = _1484 * _1638;
                                float3 _1642 = _1488 * _1638;
                                float3 _1685;
                                if (_940)
                                {
                                    float3 _1645 = _1640 - _1639;
                                    float3 _1646 = _1642 - _1639;
                                    float3 _1647 = cross(_1645, _1646);
                                    float _1648 = dot(_1647, _1647);
                                    float _1649 = dot(_1647, _1639);
                                    float3 _1653 = ((_1647 * _1649) / float3(_1648)) - _1639;
                                    float _1654 = dot(_1645, _1646);
                                    float _1656 = 1.0 / dot(_1645, _1645);
                                    float3 _1659 = _1646 - ((_1645 * _1654) * _1656);
                                    float _1662 = dot(_1659, _1653) / dot(_1659, _1659);
                                    float3 _1677 = float3(float2(0.125) + (float2((dot(_1645, _1653) * _1656) - ((_1654 * _1656) * _1662), _1662) * 0.75), _915);
                                    _1685 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1677.xy, uint(rint(_1677.z)), level(log(2048.0 * (abs(_1649) / powr(_1648, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1685 = float3(1.0);
                                }
                                float3 _1686 = fast::normalize(_1639);
                                float3 _1687 = fast::normalize(_1640);
                                float3 _1688 = fast::normalize(_1486 * _1638);
                                float3 _1689 = fast::normalize(_1642);
                                float _1690 = dot(_1686, _1687);
                                float _1691 = abs(_1690);
                                float _1699 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1691)) * _1691)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1691) * _1691));
                                float _1710 = dot(_1687, _1688);
                                float _1711 = abs(_1710);
                                float _1719 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1711)) * _1711)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1711) * _1711));
                                float _1731 = dot(_1688, _1689);
                                float _1732 = abs(_1731);
                                float _1740 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1732)) * _1732)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1732) * _1732));
                                float _1752 = dot(_1689, _1686);
                                float _1753 = abs(_1752);
                                float _1761 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1753)) * _1753)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1753) * _1753));
                                float3 _1772 = (((cross(_1686, _1687) * ((_1690 > 0.0) ? _1699 : ((0.5 * rsqrt(precise::max(1.0 - (_1690 * _1690), 1.0000000116860974230803549289703e-07))) - _1699))) + (cross(_1687, _1688) * ((_1710 > 0.0) ? _1719 : ((0.5 * rsqrt(precise::max(1.0 - (_1710 * _1710), 1.0000000116860974230803549289703e-07))) - _1719)))) + (cross(_1688, _1689) * ((_1731 > 0.0) ? _1740 : ((0.5 * rsqrt(precise::max(1.0 - (_1731 * _1731), 1.0000000116860974230803549289703e-07))) - _1740)))) + (cross(_1689, _1686) * ((_1752 > 0.0) ? _1761 : ((0.5 * rsqrt(precise::max(1.0 - (_1752 * _1752), 1.0000000116860974230803549289703e-07))) - _1761)));
                                float _1773 = length(_1772);
                                float _1774 = _1772.z;
                                _1791 = float3(_1620 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_952 ? (-_1621) : _1621) / _1620) * 0.5) + 0.5, _1620) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1532;
                                _1792 = float3(_1773 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_952 ? (-_1774) : _1774) / _1773) * 0.5) + 0.5, _1773) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1685;
                            }
                            else
                            {
                                float3 _1479;
                                float3 _1480;
                                if (_936 == 2u)
                                {
                                    float3 _1002;
                                    float3 _1004;
                                    float3 _1006;
                                    float3 _1241;
                                    do
                                    {
                                        float3x3 _995 = float3x3(_982, _983, _311);
                                        float3 _996 = _950 * _995;
                                        float3 _998 = (_926 - in.in_var_TEXCOORD3.xyz) * _995;
                                        float3 _1000 = (_930 - in.in_var_TEXCOORD3.xyz) * _995;
                                        _1002 = (_996 + _1000) * 0.5;
                                        _1004 = (_998 - _1000) * 0.5;
                                        _1006 = (_998 - _996) * 0.5;
                                        float3 _1007 = _1002 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1008 = _1004 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1009 = _1006 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1011 = dot(cross(_1008, _1009), _1007);
                                        bool _1012 = _1011 < 9.9999999747524270787835121154785e-07;
                                        if (_953 && _1012)
                                        {
                                            _1241 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_938 && _1012) && (_1011 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1241 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1022 = dot(_1008, _1008);
                                        float _1023 = dot(_1009, _1009);
                                        float _1024 = dot(_1008, _1009);
                                        float _1026 = _1022 * _1023;
                                        float _1079;
                                        float _1080;
                                        float3 _1081;
                                        float3 _1082;
                                        if ((abs(_1024) / sqrt(_1026)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1039 = _1022 + _1023;
                                            float _1044 = 2.0 * sqrt(((-_1024) * _1024) + _1026);
                                            float _1047 = 0.5 * sqrt(_1039 - _1044);
                                            float _1050 = 0.5 * sqrt(_1039 + _1044);
                                            float _1051 = _1047 + _1050;
                                            float _1052 = _1047 - _1050;
                                            float _1053 = _1051 * _1051;
                                            float _1054 = _1052 * _1052;
                                            float3 _1073;
                                            float3 _1074;
                                            if (_1022 > _1023)
                                            {
                                                float3 _1066 = _1008 * _1024;
                                                _1073 = _1066 + (_1009 * (_1054 - _1022));
                                                _1074 = _1066 + (_1009 * (_1053 - _1022));
                                            }
                                            else
                                            {
                                                float3 _1059 = _1009 * _1024;
                                                _1073 = _1059 + (_1008 * (_1054 - _1023));
                                                _1074 = _1059 + (_1008 * (_1053 - _1023));
                                            }
                                            _1079 = 1.0 / _1054;
                                            _1080 = 1.0 / _1053;
                                            _1081 = fast::normalize(_1073);
                                            _1082 = fast::normalize(_1074);
                                        }
                                        else
                                        {
                                            float _1033 = 1.0 / _1022;
                                            float _1034 = 1.0 / _1023;
                                            _1079 = _1034;
                                            _1080 = _1033;
                                            _1081 = _1009 * sqrt(_1034);
                                            _1082 = _1008 * sqrt(_1033);
                                        }
                                        float3 _1083 = cross(_1082, _1081);
                                        float3 _1089;
                                        if (dot(_1007, _1083) < 0.0)
                                        {
                                            _1089 = _1083 * (-1.0);
                                        }
                                        else
                                        {
                                            _1089 = _1083;
                                        }
                                        float _1090 = dot(_1089, _1007);
                                        float _1092 = dot(_1082, _1007) / _1090;
                                        float _1094 = dot(_1081, _1007) / _1090;
                                        float _1095 = _1090 * _1090;
                                        float _1096 = _1080 * _1095;
                                        float _1097 = _1079 * _1095;
                                        float _1098 = _1096 * _1097;
                                        float _1100 = 1.0 + (_1092 * _1092);
                                        float _1101 = _1094 * _1094;
                                        float4 _1111 = float4(_1098, ((_1098 * (_1100 + _1101)) - _1096) - _1097, (1.0 - (_1096 * _1100)) - (_1097 * (1.0 + _1101)), 1.0);
                                        float2 _1113 = _1111.yz * float2(0.3333333432674407958984375);
                                        float _1115 = _1113.y;
                                        float _1116 = _1113.x;
                                        float _1117 = -_1115;
                                        float _1119 = (_1117 * _1115) + _1116;
                                        float _1120 = -_1116;
                                        float _1122 = (_1120 * _1115) + _1098;
                                        float _1125 = dot(float2(_1115, _1120), float4(_1111.x, _1113.x, _1113.y, _1111.w).xy);
                                        float _1135 = sqrt(dot(float2(4.0 * _1119, -_1122), float3(_1119, _1122, _1125).zy));
                                        float _1138 = precise::atan2(_1135, -((((-2.0) * _1115) * _1119) + _1122)) * 0.3333333432674407958984375;
                                        float _1141 = 2.0 * sqrt(-_1119);
                                        float _1143 = _1141 * cos(_1138);
                                        float _1146 = _1141 * cos(_1138 + 2.0943334102630615234375);
                                        float _1151 = (((_1143 + _1146) > (2.0 * _1115)) ? _1143 : _1146) - _1115;
                                        float _1152 = -_1098;
                                        float _1154 = 2.0 * _1116;
                                        float _1160 = precise::atan2(_1098 * _1135, -((_1152 * _1122) + (_1154 * _1125))) * 0.3333333432674407958984375;
                                        float _1163 = 2.0 * sqrt(-_1125);
                                        float _1165 = _1163 * cos(_1160);
                                        float _1168 = _1163 * cos(_1160 + 2.0943334102630615234375);
                                        float _1172 = (((_1165 + _1168) < _1154) ? _1165 : _1168) + _1116;
                                        float _1175 = ((-_1151) * _1172) - _1152;
                                        float _1183 = _1152 / _1172;
                                        float _1184 = ((_1116 * _1175) - (_1115 * (_1151 * _1152))) / ((_1117 * _1175) + (_1116 * _1172));
                                        float3 _1185 = float3(_1183, _1184, _1151);
                                        float3 _1200;
                                        if ((_1183 < _1184) && (_1183 < _1151))
                                        {
                                            _1200 = _1185.yxz;
                                        }
                                        else
                                        {
                                            float3 _1198;
                                            if ((_1151 < _1183) && (_1151 < _1184))
                                            {
                                                _1198 = _1185.xzy;
                                            }
                                            else
                                            {
                                                _1198 = _1185;
                                            }
                                            _1200 = _1198;
                                        }
                                        float _1215 = -_1200.y;
                                        float _1217 = sqrt(_1215 / _1200.z);
                                        float _1219 = sqrt(_1215 / _1200.x);
                                        float _1227 = (_1217 * _1219) * rsqrt((1.0 + (_1217 * _1217)) * (1.0 + (_1219 * _1219)));
                                        _1241 = float3(_1227 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1096 * _1092) / (_1096 - _1200.y), (_1097 * _1094) / (_1097 - _1200.y), 1.0) * transpose(float3x3(_1082, _1081, _1089))).z * 0.5) + 0.5, _1227) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1478;
                                    do
                                    {
                                        float3 _1244 = _1002 * _979;
                                        float3 _1245 = _1004 * _979;
                                        float3 _1246 = _1006 * _979;
                                        float _1248 = dot(cross(_1245, _1246), _1244);
                                        bool _1249 = _1248 < 9.9999999747524270787835121154785e-07;
                                        if (_953 && _1249)
                                        {
                                            _1478 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_938 && _1249) && (_1248 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1478 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1259 = dot(_1245, _1245);
                                        float _1260 = dot(_1246, _1246);
                                        float _1261 = dot(_1245, _1246);
                                        float _1263 = _1259 * _1260;
                                        float _1316;
                                        float _1317;
                                        float3 _1318;
                                        float3 _1319;
                                        if ((abs(_1261) / sqrt(_1263)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1276 = _1259 + _1260;
                                            float _1281 = 2.0 * sqrt(((-_1261) * _1261) + _1263);
                                            float _1284 = 0.5 * sqrt(_1276 - _1281);
                                            float _1287 = 0.5 * sqrt(_1276 + _1281);
                                            float _1288 = _1284 + _1287;
                                            float _1289 = _1284 - _1287;
                                            float _1290 = _1288 * _1288;
                                            float _1291 = _1289 * _1289;
                                            float3 _1310;
                                            float3 _1311;
                                            if (_1259 > _1260)
                                            {
                                                float3 _1303 = _1245 * _1261;
                                                _1310 = _1303 + (_1246 * (_1291 - _1259));
                                                _1311 = _1303 + (_1246 * (_1290 - _1259));
                                            }
                                            else
                                            {
                                                float3 _1296 = _1246 * _1261;
                                                _1310 = _1296 + (_1245 * (_1291 - _1260));
                                                _1311 = _1296 + (_1245 * (_1290 - _1260));
                                            }
                                            _1316 = 1.0 / _1291;
                                            _1317 = 1.0 / _1290;
                                            _1318 = fast::normalize(_1310);
                                            _1319 = fast::normalize(_1311);
                                        }
                                        else
                                        {
                                            float _1270 = 1.0 / _1259;
                                            float _1271 = 1.0 / _1260;
                                            _1316 = _1271;
                                            _1317 = _1270;
                                            _1318 = _1246 * sqrt(_1271);
                                            _1319 = _1245 * sqrt(_1270);
                                        }
                                        float3 _1320 = cross(_1319, _1318);
                                        float3 _1326;
                                        if (dot(_1244, _1320) < 0.0)
                                        {
                                            _1326 = _1320 * (-1.0);
                                        }
                                        else
                                        {
                                            _1326 = _1320;
                                        }
                                        float _1327 = dot(_1326, _1244);
                                        float _1329 = dot(_1319, _1244) / _1327;
                                        float _1331 = dot(_1318, _1244) / _1327;
                                        float _1332 = _1327 * _1327;
                                        float _1333 = _1317 * _1332;
                                        float _1334 = _1316 * _1332;
                                        float _1335 = _1333 * _1334;
                                        float _1337 = 1.0 + (_1329 * _1329);
                                        float _1338 = _1331 * _1331;
                                        float4 _1348 = float4(_1335, ((_1335 * (_1337 + _1338)) - _1333) - _1334, (1.0 - (_1333 * _1337)) - (_1334 * (1.0 + _1338)), 1.0);
                                        float2 _1350 = _1348.yz * float2(0.3333333432674407958984375);
                                        float _1352 = _1350.y;
                                        float _1353 = _1350.x;
                                        float _1354 = -_1352;
                                        float _1356 = (_1354 * _1352) + _1353;
                                        float _1357 = -_1353;
                                        float _1359 = (_1357 * _1352) + _1335;
                                        float _1362 = dot(float2(_1352, _1357), float4(_1348.x, _1350.x, _1350.y, _1348.w).xy);
                                        float _1372 = sqrt(dot(float2(4.0 * _1356, -_1359), float3(_1356, _1359, _1362).zy));
                                        float _1375 = precise::atan2(_1372, -((((-2.0) * _1352) * _1356) + _1359)) * 0.3333333432674407958984375;
                                        float _1378 = 2.0 * sqrt(-_1356);
                                        float _1380 = _1378 * cos(_1375);
                                        float _1383 = _1378 * cos(_1375 + 2.0943334102630615234375);
                                        float _1388 = (((_1380 + _1383) > (2.0 * _1352)) ? _1380 : _1383) - _1352;
                                        float _1389 = -_1335;
                                        float _1391 = 2.0 * _1353;
                                        float _1397 = precise::atan2(_1335 * _1372, -((_1389 * _1359) + (_1391 * _1362))) * 0.3333333432674407958984375;
                                        float _1400 = 2.0 * sqrt(-_1362);
                                        float _1402 = _1400 * cos(_1397);
                                        float _1405 = _1400 * cos(_1397 + 2.0943334102630615234375);
                                        float _1409 = (((_1402 + _1405) < _1391) ? _1402 : _1405) + _1353;
                                        float _1412 = ((-_1388) * _1409) - _1389;
                                        float _1420 = _1389 / _1409;
                                        float _1421 = ((_1353 * _1412) - (_1352 * (_1388 * _1389))) / ((_1354 * _1412) + (_1353 * _1409));
                                        float3 _1422 = float3(_1420, _1421, _1388);
                                        float3 _1437;
                                        if ((_1420 < _1421) && (_1420 < _1388))
                                        {
                                            _1437 = _1422.yxz;
                                        }
                                        else
                                        {
                                            float3 _1435;
                                            if ((_1388 < _1420) && (_1388 < _1421))
                                            {
                                                _1435 = _1422.xzy;
                                            }
                                            else
                                            {
                                                _1435 = _1422;
                                            }
                                            _1437 = _1435;
                                        }
                                        float _1452 = -_1437.y;
                                        float _1454 = sqrt(_1452 / _1437.z);
                                        float _1456 = sqrt(_1452 / _1437.x);
                                        float _1464 = (_1454 * _1456) * rsqrt((1.0 + (_1454 * _1454)) * (1.0 + (_1456 * _1456)));
                                        _1478 = float3(_1464 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1333 * _1329) / (_1333 - _1437.y), (_1334 * _1331) / (_1334 - _1437.y), 1.0) * transpose(float3x3(_1319, _1318, _1326))).z * 0.5) + 0.5, _1464) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1479 = _1241;
                                    _1480 = _1478;
                                }
                                else
                                {
                                    _1479 = float3(0.0);
                                    _1480 = float3(0.0);
                                }
                                _1791 = _1479;
                                _1792 = _1480;
                            }
                            _1801 = _1791;
                            _1802 = _1792 * (((_293 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_696].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _311), 0.0, 1.0)) * _972.x) + ((float3(1.0) - _293) * _972.y));
                            break;
                        } while(false);
                        _1803 = _1801;
                        _1804 = _1802;
                    }
                    else
                    {
                        float3 _865 = fast::normalize(_340 + _720);
                        float3 _868 = float3(_859);
                        float3 _869 = float3(fast::clamp(dot(_340, _865), 0.0, 1.0));
                        float3 _873 = _359 + (((_869 * 2.0) * _869) * _345);
                        float _874 = _873.x;
                        float3 _875 = float3(1.0) - _868;
                        float _876 = _875.x;
                        float3 _887;
                        _887.x = (_868 * ((mix(1.0, _874, (((_876 * _876) * _876) * _876) * _876) * mix(1.0, _874, _377)) * _358)).x;
                        float _889 = fast::clamp(dot(_311, _865), 0.0, 1.0);
                        float _893 = (((_889 * _386) - _889) * _889) + 1.0;
                        _1803 = _887;
                        _1804 = (mix(_293, _415, float3(powr(1.0 - fast::clamp(dot(_720, _865), 0.0, 1.0), 5.0))) * ((_386 / (_893 * _893)) * (0.5 / ((_859 * _400) + (_352 * sqrt(((((-_859) * _386) + _859) * _859) + _386)))))) * _859;
                    }
                    _1810 = _672 + (_1804 * _852);
                    _1811 = _674 + (_852 * _1803.x);
                }
                else
                {
                    _1810 = _672;
                    _1811 = _674;
                }
                _673 = _1810;
                _675 = _1811;
            }
            else
            {
                _673 = _672;
                _675 = _674;
            }
            _670 = _669;
            _677 = _676;
            int _1814;
            uint _1816;
            uint _1817;
            int _1813 = _678;
            for (;;)
            {
                if (_677 < 8u)
                {
                    _1814 = int(spvFindLSB(_670 & uint((_1813 < 31) ? (~((1 << ((_1813 + 1) & 31)) - 1)) : 0)));
                    if (_1814 >= 0)
                    {
                        _679 = _1814;
                        break;
                    }
                    _1817 = _677 + 1u;
                    _1816 = Fwd_TileLightMask._m0[_1817 + _442];
                    _1813 = _1814;
                    _670 = _1816;
                    _677 = _1817;
                    continue;
                }
                else
                {
                    _679 = _1813;
                    break;
                }
            }
            _669 = _670;
            _672 = _673;
            _674 = _675;
            _676 = _677;
            _678 = _679;
            continue;
        }
        float3 _690 = ((_674 * ((mix(PER_MATERIAL.MatDifColor.xyz * _247.xyz, float3(_277.xyz), _282) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(_293, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _672) + _205;
        float4 _691 = float4(_690.x, _690.y, _690.z, float4(0.0).w);
        _691.w = 1.0;
        _1836 = float4(_691.x, _691.y, _691.z, _691.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1836;
    return out;
}

