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

struct anon_cbFog
{
    float4 vfParams;
    float4 vfRampParams;
    float4 vfSunDir;
    packed_float3 vfColGradBase;
    float padding0;
    packed_float3 vfColGradDelta;
    float padding1;
    float4 vfColGradParams;
    float4 vfColGradRadial;
    float4 vfShadowDarkening;
    float4 vfShadowDarkeningSunAmb;
};

struct anon_cbVoxelFog
{
    float4 vfSamplingParams;
    float4 vfDistributionParams;
    float4 vfScatteringParams;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 vfScatteringSecondaryColor;
    float4 vfHeightDensityParams;
    float4 vfHeightDensityRampParams;
    float4 vfDistanceParams;
    float4 vfGlobalEnvProbeParams0;
    float4 vfGlobalEnvProbeParams1;
};

struct anon_cbShadowSampling
{
    float4x4 TexGen0;
    float4x4 TexGen1;
    float4x4 TexGen2;
    float4x4 TexGen3;
    float4 vInvShadowMapSize;
    float4 fDepthTestBias;
    float4 fOneDivFarDist;
    float4 fKernelRadius;
    float4 CloudShadowParams;
    float4 CloudShadowAnimParams;
    float4 irreg_kernel_2d[8];
};

struct anon_cbClouds
{
    float4 CloudShadingColorSun;
    float4 CloudShadingColorSky;
};

struct anon_cbSVOGI
{
    float4 IntegrationMode;
};

struct type_CBPerPassForward
{
    anon_cbFog cbFog;
    anon_cbVoxelFog cbVoxelFog;
    anon_cbShadowSampling cbShadowSampling;
    anon_cbClouds cbClouds;
    anon_cbSVOGI cbSVOGI;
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

constant float3 _169 = {};
constant float3 _170 = {};
constant float _171 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1899;
    do
    {
        float3 _187 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _189 = dot(_187, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _213;
        if (_189)
        {
            float4 _198 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _199 = _198.xyz;
            _213 = _187 * precise::max((_199 * powr(precise::max(dot(_199, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _198.w, float3(0.0)).xyz;
        }
        else
        {
            _213 = _187;
        }
        if (_189 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1899 = float4(_213.x, _213.y, _213.z, float4(0.0).w);
            break;
        }
        if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
        {
            discard_fragment();
        }
        float4 _243 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _244 = float3(_243.y, _243.x, _169.z);
        float2 _245 = _243.yx;
        _244.z = sqrt(fast::clamp(1.0 + dot(_245, -_245), 0.0, 1.0));
        float4 _258 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _260 = PER_MATERIAL.MatSpecColor.w * _258.x;
        float4 _266 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _275 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _244);
        float2 _280 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _285 = _280 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _288 = int(_285.x);
        int _289 = int(_285.y);
        int3 _291 = int4(_288, _289, 0, 0).xyz;
        float3 _302 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_291.xy), uint(_291.z), 0).x);
        float3 _304 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _306 = fast::clamp(dot(_275, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _308 = 1.0 - precise::min(_260, 1.0);
        float _309 = _308 * _308;
        float3 _311 = fast::normalize(_304 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _315 = abs(dot(_275, _304));
        float _316 = _315 + 9.9999997473787516355514526367188e-06;
        float3 _317 = float3(_306);
        float3 _319 = float3(fast::clamp(dot(_304, _311), 0.0, 1.0));
        float _322 = mix(1.0, 0.662251651287078857421875, _309);
        float3 _323 = float3(0.5 * _309);
        float3 _327 = _323 + (((_319 * 2.0) * _319) * _309);
        float _328 = _327.x;
        float3 _329 = float3(1.0) - _317;
        float _330 = _329.x;
        float3 _336 = float3(1.0) - precise::max(float3(_316), float3(0.100000001490116119384765625));
        float _337 = _336.x;
        float _341 = (((_337 * _337) * _337) * _337) * _337;
        float _347 = 1.0 - _260;
        float _348 = _347 * _347;
        float _349 = precise::max(_348, 0.001000000047497451305389404296875);
        float _350 = _349 * _349;
        float _352 = fast::clamp(dot(_275, _311), 0.0, 1.0);
        float _356 = (((_352 * _350) - _352) * _352) + 1.0;
        float _364 = sqrt((((((-9.9999997473787516355514526367188e-06) - _315) * _350) + _316) * _316) + _350);
        float3 _379 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _393 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _395 = _393.x;
        uint _406 = ((uint(_280.y * float(_393.y)) * _395) + uint(_280.x * float(_395))) * 8u;
        float3 _407 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _408 = -_407;
        float _410 = 6.0 - (_260 * 6.0);
        float _412 = fast::clamp(dot(_408, _275), 0.0, 1.0);
        float4 _416 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_412, _260), level(0.0));
        float3 _419 = mix(_416.xxx, _416.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _422 = Fwd_RandomRotations.read(uint2(uint2(_285)), 0u);
        float _423 = _422.w;
        float _425 = fast::clamp(1.0 - _423, 0.0, 1.0);
        float _428 = fast::clamp(1.0 - (_423 * 1.5), 0.0, 1.0);
        float _429 = _425 * _425;
        float _431 = precise::max(_428 * _428, 0.300000011920928955078125);
        float _436 = fast::clamp((powr(_412 + _431, _260) - 1.0) + _431, 0.0, 1.0);
        float3 _440;
        float3 _443;
        _440 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _379, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _311), 0.0, 1.0), 5.0))) * ((_350 / (_356 * _356)) * (0.5 / ((_306 * _364) + (_316 * sqrt(((((-_306) * _350) + _306) * _306) + _350)))))) * _306) * _302;
        _443 = _302 * (_317 * ((mix(1.0, _328, (((_330 * _330) * _330) * _330) * _330) * mix(1.0, _328, _341)) * _322)).x;
        float3 _441;
        float3 _444;
        float _446;
        int _448;
        uint _450;
        uint _452;
        int _455;
        float _445 = 0.0;
        int _447 = -1;
        uint _449 = Fwd_TileLightMask._m0[_406];
        uint _451 = 0u;
        for (;;)
        {
            _455 = _447;
            _450 = _449;
            _452 = _451;
            int _456;
            uint _458;
            uint _459;
            for (;;)
            {
                if (_452 < 8u)
                {
                    _456 = int(spvFindLSB(_450 & uint((_455 < 31) ? (~((1 << ((_455 + 1) & 31)) - 1)) : 0)));
                    if (_456 >= 0)
                    {
                        _448 = _456;
                        break;
                    }
                    _459 = _452 + 1u;
                    _458 = Fwd_TileLightMask._m0[_459 + _406];
                    _455 = _456;
                    _450 = _458;
                    _452 = _459;
                    continue;
                }
                else
                {
                    _448 = _455;
                    break;
                }
            }
            uint _480 = uint(_448) + (_452 * 32u);
            int _483 = int(Fwd_TiledLightsShadeInfo._m0[_480].lightType);
            if ((_448 < 0) || (_483 > 4))
            {
                break;
            }
            if (((_483 == 1) && (_445 < 1.0)) && true)
            {
                float3 _506 = Fwd_TiledLightsShadeInfo._m0[_480].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _510 = dot(Fwd_TiledLightsShadeInfo._m0[_480].projectorMatrix[0u].xyz, _506);
                float _514 = dot(Fwd_TiledLightsShadeInfo._m0[_480].projectorMatrix[1u].xyz, _506);
                float _518 = dot(Fwd_TiledLightsShadeInfo._m0[_480].projectorMatrix[2u].xyz, _506);
                float3 _519 = float3(_510, _514, _518);
                float3 _630;
                float3 _631;
                float _632;
                if (((abs(_510) < 1.0) && (abs(_514) < 1.0)) && (abs(_518) < 1.0))
                {
                    float3 _530 = _519 * _519;
                    float3 _531 = _530.yzx;
                    float3 _532 = _530.zxy;
                    float3 _545 = (_519 * sqrt((float3(1.0) - ((_531 + _532) * 0.5)) + ((_531 * _532) * 0.3333333432674407958984375))) * 1.0;
                    float _551 = fast::clamp(fast::clamp(1.0 + dot(_545, -_545), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_480].attenuationParams)[1], 0.0, 1.0);
                    float _567 = (1.0 - _445) * (((_551 * _551) * (3.0 - (2.0 * _551))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_480].attenuationParams)[0]);
                    float _569 = float(Fwd_TiledLightsShadeInfo._m0[_480].resIndex & 65535u);
                    float4 _573 = float4(_275, _569);
                    float3 _583 = Fwd_TiledLightsShadeInfo._m0[_480].color.xyz * _567;
                    float3 _594 = fast::normalize(reflect(_407, _275));
                    float3 _600 = select((_506 + Fwd_TiledLightsShadeInfo._m0[_480].shadowMatrix[0u].xyz) / _594, (_506 + Fwd_TiledLightsShadeInfo._m0[_480].shadowMatrix[1u].xyz) / _594, _594 > float3(0.0));
                    float4 _613 = float4((-_506) + (_594 * precise::min(precise::min(_600.x, _600.y), _600.z)), _569);
                    float4 _617 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _613.xyz, uint(rint(_613.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_480].resIndex >> 24u) & 255u), _410)));
                    _630 = _440 + ((((float3(_617.xyz) * _419).xyz * _583) * _436) * Fwd_TiledLightsShadeInfo._m0[_480].color.w);
                    _631 = _443 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _573.xyz, uint(rint(_573.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_480].resIndex >> 16u) & 255u))).xyz).xyz * _583) * _429);
                    _632 = _445 + _567;
                }
                else
                {
                    _630 = _440;
                    _631 = _443;
                    _632 = _445;
                }
                _441 = _630;
                _444 = _631;
                _446 = _632;
            }
            else
            {
                _441 = _440;
                _444 = _443;
                _446 = _445;
            }
            _440 = _441;
            _443 = _444;
            _445 = _446;
            _447 = _448;
            _449 = _450;
            _451 = _452;
            continue;
        }
        float3 _636;
        float3 _638;
        _636 = _440;
        _638 = _443;
        uint _634;
        float3 _637;
        float3 _639;
        uint _641;
        int _643;
        uint _633 = _450;
        uint _640 = _452;
        int _642 = _448;
        for (;;)
        {
            if (_642 < 0)
            {
                break;
            }
            uint _703 = uint(_642) + (_640 * 32u);
            int _706 = int(Fwd_TiledLightsShadeInfo._m0[_703].lightType);
            float3 _717 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _718 = Fwd_TiledLightsShadeInfo._m0[_703].posRad.xyz - _717;
            float _721 = length(_718);
            if ((true && (_706 > 4)) && (_721 < Fwd_TiledLightsShadeInfo._m0[_703].posRad.w))
            {
                float3 _727 = fast::normalize(_718);
                float _736 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_703].posRad.w - _721) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_703].posRad.w), 0.0, 1.0);
                float _740 = 1.0 + (precise::max(_721 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_703].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_703].attenuationParams)[0]);
                float _743 = (_736 * _736) / (_740 * _740);
                float3 _744 = Fwd_TiledLightsShadeInfo._m0[_703].color.xyz * _743;
                float3 _841;
                bool _842;
                bool _843;
                if (_706 == 6)
                {
                    float3 _838;
                    bool _839;
                    bool _840;
                    if (_743 > 0.0)
                    {
                        float4 _802 = float4(_717, 1.0) * Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix;
                        float _803 = _802.w;
                        float2 _806 = _802.xy / float2(_803);
                        float _808 = _806.x;
                        float _809 = _806.y;
                        bool _815 = ((_803 < 0.0) || (precise::min(_808, _809) < 0.0)) || (precise::max(_808, _809) > 1.0);
                        float3 _832;
                        if (_815)
                        {
                            _832 = _744;
                        }
                        else
                        {
                            float3 _826 = float3(_808, _809, float(Fwd_TiledLightsShadeInfo._m0[_703].resIndex & 65535u));
                            _832 = _744 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _826.xy, uint(rint(_826.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_703].resIndex >> 16u) & 255u))).xxx;
                        }
                        _838 = _832;
                        _839 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_703].shadowParams)[0] > 0.0) ? true : false;
                        _840 = _815 ? true : false;
                    }
                    else
                    {
                        _838 = _744;
                        _839 = false;
                        _840 = false;
                    }
                    _841 = _838;
                    _842 = _839;
                    _843 = _840;
                }
                else
                {
                    bool _749 = _706 == 7;
                    bool _791;
                    if (_749)
                    {
                        float3 _752 = abs(_718);
                        float _753 = _752.x;
                        float _754 = _752.y;
                        float _756 = _752.z;
                        _791 = Fwd_TiledLightsShadeInfo._m0[_703].resIndex != uint((((int(_753 > _754) * int(_753 > _756)) * int(_718.x == _753)) + ((int(_753 <= _754) * int(_754 > _756)) * (2 + int(_718.y == _754)))) + ((int(_753 <= _756) * int(_754 <= _756)) * (4 + int(_718.z == _756))));
                    }
                    else
                    {
                        _791 = false;
                    }
                    _841 = _744;
                    _842 = _749 ? true : false;
                    _843 = _791;
                }
                float3 _1817;
                float3 _1818;
                if (!_843)
                {
                    float _858;
                    if (_842)
                    {
                        uint3 _853 = uint3(int3(_288, _289, int(Fwd_TiledLightsShadeInfo._m0[_703].shadowMaskIndex)));
                        _858 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_853.xy), uint(_853.z), 0u)).x;
                    }
                    else
                    {
                        _858 = 1.0;
                    }
                    float3 _859 = _841 * _858;
                    float _866 = fast::clamp(dot(_275, _727), 0.0, 1.0);
                    float3 _1810;
                    float3 _1811;
                    if (_706 == 8)
                    {
                        float _922 = float(Fwd_TiledLightsShadeInfo._m0[_703].resIndex & 65535u);
                        float3 _1808;
                        float3 _1809;
                        do
                        {
                            float3 _929 = float3(Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[0].z);
                            float3 _933 = float3(Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[1].z);
                            float3 _937 = float3(Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[2].z);
                            float3 _941 = float3(Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[3].z);
                            uint _943 = uint(Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[0].w);
                            bool _945 = Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[1].w != 0.0;
                            bool _947 = Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[2].w != 0.0;
                            float3 _957 = _929 - in.in_var_TEXCOORD3.xyz;
                            bool _959 = dot(_957, cross(_933 - _929, _941 - _929)) < 0.0;
                            bool _960 = !_945;
                            if (_959 && _960)
                            {
                                _1808 = float3(0.0);
                                _1809 = float3(0.0);
                                break;
                            }
                            float _966 = fast::clamp(dot(_275, _408), 0.0, 1.0);
                            float2 _971 = (float2(precise::max(_348, 0.0199999995529651641845703125), sqrt(1.0 - _966)) * 0.984375) + float2(0.0078125);
                            float4 _975 = LTCTex_1.sample(SampStateTrilinearClamp, _971, level(0.0));
                            float4 _979 = LTCTex_2.sample(SampStateTrilinearClamp, _971, level(0.0));
                            float3x3 _986 = float3x3(float3(_975.x, 0.0, _975.z), float3(0.0, 1.0, 0.0), float3(_975.y, 0.0, _975.w));
                            float3 _989 = fast::normalize(_408 - (_275 * _966));
                            float3 _990 = cross(_275, _989);
                            float3 _1798;
                            float3 _1799;
                            if (_943 == 1u)
                            {
                                float3x3 _1488 = float3x3(_989, _990, _275);
                                float3x3 _1489 = _1488 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1490 = _957 * _1489;
                                float3 _1491 = _933 - in.in_var_TEXCOORD3.xyz;
                                float3 _1492 = _1491 * _1489;
                                float3 _1493 = _937 - in.in_var_TEXCOORD3.xyz;
                                float3 _1495 = _941 - in.in_var_TEXCOORD3.xyz;
                                float3 _1496 = _1495 * _1489;
                                float3 _1539;
                                if (_947)
                                {
                                    float3 _1499 = _1492 - _1490;
                                    float3 _1500 = _1496 - _1490;
                                    float3 _1501 = cross(_1499, _1500);
                                    float _1502 = dot(_1501, _1501);
                                    float _1503 = dot(_1501, _1490);
                                    float3 _1507 = ((_1501 * _1503) / float3(_1502)) - _1490;
                                    float _1508 = dot(_1499, _1500);
                                    float _1510 = 1.0 / dot(_1499, _1499);
                                    float3 _1513 = _1500 - ((_1499 * _1508) * _1510);
                                    float _1516 = dot(_1513, _1507) / dot(_1513, _1513);
                                    float3 _1531 = float3(float2(0.125) + (float2((dot(_1499, _1507) * _1510) - ((_1508 * _1510) * _1516), _1516) * 0.75), _922);
                                    _1539 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1531.xy, uint(rint(_1531.z)), level(log(2048.0 * (abs(_1503) / powr(_1502, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1539 = float3(1.0);
                                }
                                float3 _1540 = fast::normalize(_1490);
                                float3 _1541 = fast::normalize(_1492);
                                float3 _1542 = fast::normalize(_1493 * _1489);
                                float3 _1543 = fast::normalize(_1496);
                                float _1544 = dot(_1540, _1541);
                                float _1545 = abs(_1544);
                                float _1553 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1545)) * _1545)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1545) * _1545));
                                float _1564 = dot(_1541, _1542);
                                float _1565 = abs(_1564);
                                float _1573 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1565)) * _1565)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1565) * _1565));
                                float _1585 = dot(_1542, _1543);
                                float _1586 = abs(_1585);
                                float _1594 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1586)) * _1586)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1586) * _1586));
                                float _1606 = dot(_1543, _1540);
                                float _1607 = abs(_1606);
                                float _1615 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1607)) * _1607)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1607) * _1607));
                                float3 _1626 = (((cross(_1540, _1541) * ((_1544 > 0.0) ? _1553 : ((0.5 * rsqrt(precise::max(1.0 - (_1544 * _1544), 1.0000000116860974230803549289703e-07))) - _1553))) + (cross(_1541, _1542) * ((_1564 > 0.0) ? _1573 : ((0.5 * rsqrt(precise::max(1.0 - (_1564 * _1564), 1.0000000116860974230803549289703e-07))) - _1573)))) + (cross(_1542, _1543) * ((_1585 > 0.0) ? _1594 : ((0.5 * rsqrt(precise::max(1.0 - (_1585 * _1585), 1.0000000116860974230803549289703e-07))) - _1594)))) + (cross(_1543, _1540) * ((_1606 > 0.0) ? _1615 : ((0.5 * rsqrt(precise::max(1.0 - (_1606 * _1606), 1.0000000116860974230803549289703e-07))) - _1615)));
                                float _1627 = length(_1626);
                                float3x3 _1645 = _1488 * _986;
                                float3 _1646 = _957 * _1645;
                                float3 _1647 = _1491 * _1645;
                                float3 _1649 = _1495 * _1645;
                                float3 _1692;
                                if (_947)
                                {
                                    float3 _1652 = _1647 - _1646;
                                    float3 _1653 = _1649 - _1646;
                                    float3 _1654 = cross(_1652, _1653);
                                    float _1655 = dot(_1654, _1654);
                                    float _1656 = dot(_1654, _1646);
                                    float3 _1660 = ((_1654 * _1656) / float3(_1655)) - _1646;
                                    float _1661 = dot(_1652, _1653);
                                    float _1663 = 1.0 / dot(_1652, _1652);
                                    float3 _1666 = _1653 - ((_1652 * _1661) * _1663);
                                    float _1669 = dot(_1666, _1660) / dot(_1666, _1666);
                                    float3 _1684 = float3(float2(0.125) + (float2((dot(_1652, _1660) * _1663) - ((_1661 * _1663) * _1669), _1669) * 0.75), _922);
                                    _1692 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1684.xy, uint(rint(_1684.z)), level(log(2048.0 * (abs(_1656) / powr(_1655, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1692 = float3(1.0);
                                }
                                float3 _1693 = fast::normalize(_1646);
                                float3 _1694 = fast::normalize(_1647);
                                float3 _1695 = fast::normalize(_1493 * _1645);
                                float3 _1696 = fast::normalize(_1649);
                                float _1697 = dot(_1693, _1694);
                                float _1698 = abs(_1697);
                                float _1706 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1698)) * _1698)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1698) * _1698));
                                float _1717 = dot(_1694, _1695);
                                float _1718 = abs(_1717);
                                float _1726 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1718)) * _1718)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1718) * _1718));
                                float _1738 = dot(_1695, _1696);
                                float _1739 = abs(_1738);
                                float _1747 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1739)) * _1739)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1739) * _1739));
                                float _1759 = dot(_1696, _1693);
                                float _1760 = abs(_1759);
                                float _1768 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1760)) * _1760)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1760) * _1760));
                                float3 _1779 = (((cross(_1693, _1694) * ((_1697 > 0.0) ? _1706 : ((0.5 * rsqrt(precise::max(1.0 - (_1697 * _1697), 1.0000000116860974230803549289703e-07))) - _1706))) + (cross(_1694, _1695) * ((_1717 > 0.0) ? _1726 : ((0.5 * rsqrt(precise::max(1.0 - (_1717 * _1717), 1.0000000116860974230803549289703e-07))) - _1726)))) + (cross(_1695, _1696) * ((_1738 > 0.0) ? _1747 : ((0.5 * rsqrt(precise::max(1.0 - (_1738 * _1738), 1.0000000116860974230803549289703e-07))) - _1747)))) + (cross(_1696, _1693) * ((_1759 > 0.0) ? _1768 : ((0.5 * rsqrt(precise::max(1.0 - (_1759 * _1759), 1.0000000116860974230803549289703e-07))) - _1768)));
                                float _1780 = length(_1779);
                                float _1781 = _1779.z;
                                _1798 = float3(_1627 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_959 ? (-_1626.z) : _1626.z) / _1627) * 0.5) + 0.5, _1627) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1539;
                                _1799 = float3(_1780 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_959 ? (-_1781) : _1781) / _1780) * 0.5) + 0.5, _1780) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1692;
                            }
                            else
                            {
                                float3 _1486;
                                float3 _1487;
                                if (_943 == 2u)
                                {
                                    float3 _1009;
                                    float3 _1011;
                                    float3 _1013;
                                    float3 _1248;
                                    do
                                    {
                                        float3x3 _1002 = float3x3(_989, _990, _275);
                                        float3 _1003 = _957 * _1002;
                                        float3 _1005 = (_933 - in.in_var_TEXCOORD3.xyz) * _1002;
                                        float3 _1007 = (_937 - in.in_var_TEXCOORD3.xyz) * _1002;
                                        _1009 = (_1003 + _1007) * 0.5;
                                        _1011 = (_1005 - _1007) * 0.5;
                                        _1013 = (_1005 - _1003) * 0.5;
                                        float3 _1014 = _1009 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1015 = _1011 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1016 = _1013 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1018 = dot(cross(_1015, _1016), _1014);
                                        bool _1019 = _1018 < 9.9999999747524270787835121154785e-07;
                                        if (_960 && _1019)
                                        {
                                            _1248 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_945 && _1019) && (_1018 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1248 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1029 = dot(_1015, _1015);
                                        float _1030 = dot(_1016, _1016);
                                        float _1031 = dot(_1015, _1016);
                                        float _1033 = _1029 * _1030;
                                        float _1086;
                                        float _1087;
                                        float3 _1088;
                                        float3 _1089;
                                        if ((abs(_1031) / sqrt(_1033)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1046 = _1029 + _1030;
                                            float _1051 = 2.0 * sqrt(((-_1031) * _1031) + _1033);
                                            float _1054 = 0.5 * sqrt(_1046 - _1051);
                                            float _1057 = 0.5 * sqrt(_1046 + _1051);
                                            float _1058 = _1054 + _1057;
                                            float _1059 = _1054 - _1057;
                                            float _1060 = _1058 * _1058;
                                            float _1061 = _1059 * _1059;
                                            float3 _1080;
                                            float3 _1081;
                                            if (_1029 > _1030)
                                            {
                                                float3 _1073 = _1015 * _1031;
                                                _1080 = _1073 + (_1016 * (_1061 - _1029));
                                                _1081 = _1073 + (_1016 * (_1060 - _1029));
                                            }
                                            else
                                            {
                                                float3 _1066 = _1016 * _1031;
                                                _1080 = _1066 + (_1015 * (_1061 - _1030));
                                                _1081 = _1066 + (_1015 * (_1060 - _1030));
                                            }
                                            _1086 = 1.0 / _1061;
                                            _1087 = 1.0 / _1060;
                                            _1088 = fast::normalize(_1080);
                                            _1089 = fast::normalize(_1081);
                                        }
                                        else
                                        {
                                            float _1040 = 1.0 / _1029;
                                            float _1041 = 1.0 / _1030;
                                            _1086 = _1041;
                                            _1087 = _1040;
                                            _1088 = _1016 * sqrt(_1041);
                                            _1089 = _1015 * sqrt(_1040);
                                        }
                                        float3 _1090 = cross(_1089, _1088);
                                        float3 _1096;
                                        if (dot(_1014, _1090) < 0.0)
                                        {
                                            _1096 = _1090 * (-1.0);
                                        }
                                        else
                                        {
                                            _1096 = _1090;
                                        }
                                        float _1097 = dot(_1096, _1014);
                                        float _1099 = dot(_1089, _1014) / _1097;
                                        float _1101 = dot(_1088, _1014) / _1097;
                                        float _1102 = _1097 * _1097;
                                        float _1103 = _1087 * _1102;
                                        float _1104 = _1086 * _1102;
                                        float _1105 = _1103 * _1104;
                                        float _1107 = 1.0 + (_1099 * _1099);
                                        float _1108 = _1101 * _1101;
                                        float4 _1118 = float4(_1105, ((_1105 * (_1107 + _1108)) - _1103) - _1104, (1.0 - (_1103 * _1107)) - (_1104 * (1.0 + _1108)), 1.0);
                                        float2 _1120 = _1118.yz * float2(0.3333333432674407958984375);
                                        float _1122 = _1120.y;
                                        float _1123 = _1120.x;
                                        float _1124 = -_1122;
                                        float _1126 = (_1124 * _1122) + _1123;
                                        float _1127 = -_1123;
                                        float _1129 = (_1127 * _1122) + _1105;
                                        float _1132 = dot(float2(_1122, _1127), float4(_1118.x, _1120.x, _1120.y, _1118.w).xy);
                                        float _1142 = sqrt(dot(float2(4.0 * _1126, -_1129), float3(_1126, _1129, _1132).zy));
                                        float _1145 = precise::atan2(_1142, -((((-2.0) * _1122) * _1126) + _1129)) * 0.3333333432674407958984375;
                                        float _1148 = 2.0 * sqrt(-_1126);
                                        float _1150 = _1148 * cos(_1145);
                                        float _1153 = _1148 * cos(_1145 + 2.0943334102630615234375);
                                        float _1158 = (((_1150 + _1153) > (2.0 * _1122)) ? _1150 : _1153) - _1122;
                                        float _1159 = -_1105;
                                        float _1161 = 2.0 * _1123;
                                        float _1167 = precise::atan2(_1105 * _1142, -((_1159 * _1129) + (_1161 * _1132))) * 0.3333333432674407958984375;
                                        float _1170 = 2.0 * sqrt(-_1132);
                                        float _1172 = _1170 * cos(_1167);
                                        float _1175 = _1170 * cos(_1167 + 2.0943334102630615234375);
                                        float _1179 = (((_1172 + _1175) < _1161) ? _1172 : _1175) + _1123;
                                        float _1182 = ((-_1158) * _1179) - _1159;
                                        float _1190 = _1159 / _1179;
                                        float _1191 = ((_1123 * _1182) - (_1122 * (_1158 * _1159))) / ((_1124 * _1182) + (_1123 * _1179));
                                        float3 _1192 = float3(_1190, _1191, _1158);
                                        float3 _1207;
                                        if ((_1190 < _1191) && (_1190 < _1158))
                                        {
                                            _1207 = _1192.yxz;
                                        }
                                        else
                                        {
                                            float3 _1205;
                                            if ((_1158 < _1190) && (_1158 < _1191))
                                            {
                                                _1205 = _1192.xzy;
                                            }
                                            else
                                            {
                                                _1205 = _1192;
                                            }
                                            _1207 = _1205;
                                        }
                                        float _1222 = -_1207.y;
                                        float _1224 = sqrt(_1222 / _1207.z);
                                        float _1226 = sqrt(_1222 / _1207.x);
                                        float _1234 = (_1224 * _1226) * rsqrt((1.0 + (_1224 * _1224)) * (1.0 + (_1226 * _1226)));
                                        _1248 = float3(_1234 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1103 * _1099) / (_1103 - _1207.y), (_1104 * _1101) / (_1104 - _1207.y), 1.0) * transpose(float3x3(_1089, _1088, _1096))).z * 0.5) + 0.5, _1234) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1485;
                                    do
                                    {
                                        float3 _1251 = _1009 * _986;
                                        float3 _1252 = _1011 * _986;
                                        float3 _1253 = _1013 * _986;
                                        float _1255 = dot(cross(_1252, _1253), _1251);
                                        bool _1256 = _1255 < 9.9999999747524270787835121154785e-07;
                                        if (_960 && _1256)
                                        {
                                            _1485 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_945 && _1256) && (_1255 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1485 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1266 = dot(_1252, _1252);
                                        float _1267 = dot(_1253, _1253);
                                        float _1268 = dot(_1252, _1253);
                                        float _1270 = _1266 * _1267;
                                        float _1323;
                                        float _1324;
                                        float3 _1325;
                                        float3 _1326;
                                        if ((abs(_1268) / sqrt(_1270)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1283 = _1266 + _1267;
                                            float _1288 = 2.0 * sqrt(((-_1268) * _1268) + _1270);
                                            float _1291 = 0.5 * sqrt(_1283 - _1288);
                                            float _1294 = 0.5 * sqrt(_1283 + _1288);
                                            float _1295 = _1291 + _1294;
                                            float _1296 = _1291 - _1294;
                                            float _1297 = _1295 * _1295;
                                            float _1298 = _1296 * _1296;
                                            float3 _1317;
                                            float3 _1318;
                                            if (_1266 > _1267)
                                            {
                                                float3 _1310 = _1252 * _1268;
                                                _1317 = _1310 + (_1253 * (_1298 - _1266));
                                                _1318 = _1310 + (_1253 * (_1297 - _1266));
                                            }
                                            else
                                            {
                                                float3 _1303 = _1253 * _1268;
                                                _1317 = _1303 + (_1252 * (_1298 - _1267));
                                                _1318 = _1303 + (_1252 * (_1297 - _1267));
                                            }
                                            _1323 = 1.0 / _1298;
                                            _1324 = 1.0 / _1297;
                                            _1325 = fast::normalize(_1317);
                                            _1326 = fast::normalize(_1318);
                                        }
                                        else
                                        {
                                            float _1277 = 1.0 / _1266;
                                            float _1278 = 1.0 / _1267;
                                            _1323 = _1278;
                                            _1324 = _1277;
                                            _1325 = _1253 * sqrt(_1278);
                                            _1326 = _1252 * sqrt(_1277);
                                        }
                                        float3 _1327 = cross(_1326, _1325);
                                        float3 _1333;
                                        if (dot(_1251, _1327) < 0.0)
                                        {
                                            _1333 = _1327 * (-1.0);
                                        }
                                        else
                                        {
                                            _1333 = _1327;
                                        }
                                        float _1334 = dot(_1333, _1251);
                                        float _1336 = dot(_1326, _1251) / _1334;
                                        float _1338 = dot(_1325, _1251) / _1334;
                                        float _1339 = _1334 * _1334;
                                        float _1340 = _1324 * _1339;
                                        float _1341 = _1323 * _1339;
                                        float _1342 = _1340 * _1341;
                                        float _1344 = 1.0 + (_1336 * _1336);
                                        float _1345 = _1338 * _1338;
                                        float4 _1355 = float4(_1342, ((_1342 * (_1344 + _1345)) - _1340) - _1341, (1.0 - (_1340 * _1344)) - (_1341 * (1.0 + _1345)), 1.0);
                                        float2 _1357 = _1355.yz * float2(0.3333333432674407958984375);
                                        float _1359 = _1357.y;
                                        float _1360 = _1357.x;
                                        float _1361 = -_1359;
                                        float _1363 = (_1361 * _1359) + _1360;
                                        float _1364 = -_1360;
                                        float _1366 = (_1364 * _1359) + _1342;
                                        float _1369 = dot(float2(_1359, _1364), float4(_1355.x, _1357.x, _1357.y, _1355.w).xy);
                                        float _1379 = sqrt(dot(float2(4.0 * _1363, -_1366), float3(_1363, _1366, _1369).zy));
                                        float _1382 = precise::atan2(_1379, -((((-2.0) * _1359) * _1363) + _1366)) * 0.3333333432674407958984375;
                                        float _1385 = 2.0 * sqrt(-_1363);
                                        float _1387 = _1385 * cos(_1382);
                                        float _1390 = _1385 * cos(_1382 + 2.0943334102630615234375);
                                        float _1395 = (((_1387 + _1390) > (2.0 * _1359)) ? _1387 : _1390) - _1359;
                                        float _1396 = -_1342;
                                        float _1398 = 2.0 * _1360;
                                        float _1404 = precise::atan2(_1342 * _1379, -((_1396 * _1366) + (_1398 * _1369))) * 0.3333333432674407958984375;
                                        float _1407 = 2.0 * sqrt(-_1369);
                                        float _1409 = _1407 * cos(_1404);
                                        float _1412 = _1407 * cos(_1404 + 2.0943334102630615234375);
                                        float _1416 = (((_1409 + _1412) < _1398) ? _1409 : _1412) + _1360;
                                        float _1419 = ((-_1395) * _1416) - _1396;
                                        float _1427 = _1396 / _1416;
                                        float _1428 = ((_1360 * _1419) - (_1359 * (_1395 * _1396))) / ((_1361 * _1419) + (_1360 * _1416));
                                        float3 _1429 = float3(_1427, _1428, _1395);
                                        float3 _1444;
                                        if ((_1427 < _1428) && (_1427 < _1395))
                                        {
                                            _1444 = _1429.yxz;
                                        }
                                        else
                                        {
                                            float3 _1442;
                                            if ((_1395 < _1427) && (_1395 < _1428))
                                            {
                                                _1442 = _1429.xzy;
                                            }
                                            else
                                            {
                                                _1442 = _1429;
                                            }
                                            _1444 = _1442;
                                        }
                                        float _1459 = -_1444.y;
                                        float _1461 = sqrt(_1459 / _1444.z);
                                        float _1463 = sqrt(_1459 / _1444.x);
                                        float _1471 = (_1461 * _1463) * rsqrt((1.0 + (_1461 * _1461)) * (1.0 + (_1463 * _1463)));
                                        _1485 = float3(_1471 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1340 * _1336) / (_1340 - _1444.y), (_1341 * _1338) / (_1341 - _1444.y), 1.0) * transpose(float3x3(_1326, _1325, _1333))).z * 0.5) + 0.5, _1471) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1486 = _1248;
                                    _1487 = _1485;
                                }
                                else
                                {
                                    _1486 = float3(0.0);
                                    _1487 = float3(0.0);
                                }
                                _1798 = _1486;
                                _1799 = _1487;
                            }
                            _1808 = _1798;
                            _1809 = _1799 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_703].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _275), 0.0, 1.0)) * _979.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _979.y));
                            break;
                        } while(false);
                        _1810 = _1808;
                        _1811 = _1809;
                    }
                    else
                    {
                        float3 _872 = fast::normalize(_304 + _727);
                        float3 _875 = float3(_866);
                        float3 _876 = float3(fast::clamp(dot(_304, _872), 0.0, 1.0));
                        float3 _880 = _323 + (((_876 * 2.0) * _876) * _309);
                        float _881 = _880.x;
                        float3 _882 = float3(1.0) - _875;
                        float _883 = _882.x;
                        float3 _894;
                        _894.x = (_875 * ((mix(1.0, _881, (((_883 * _883) * _883) * _883) * _883) * mix(1.0, _881, _341)) * _322)).x;
                        float _896 = fast::clamp(dot(_275, _872), 0.0, 1.0);
                        float _900 = (((_896 * _350) - _896) * _896) + 1.0;
                        _1810 = _894;
                        _1811 = (mix(PER_MATERIAL.MatSpecColor.xyz, _379, float3(powr(1.0 - fast::clamp(dot(_727, _872), 0.0, 1.0), 5.0))) * ((_350 / (_900 * _900)) * (0.5 / ((_866 * _364) + (_316 * sqrt(((((-_866) * _350) + _866) * _866) + _350)))))) * _866;
                    }
                    _1817 = _636 + (_1811 * _859);
                    _1818 = _638 + (_859 * _1810.x);
                }
                else
                {
                    _1817 = _636;
                    _1818 = _638;
                }
                _637 = _1817;
                _639 = _1818;
            }
            else
            {
                _637 = _636;
                _639 = _638;
            }
            _634 = _633;
            _641 = _640;
            int _1821;
            uint _1823;
            uint _1824;
            int _1820 = _642;
            for (;;)
            {
                if (_641 < 8u)
                {
                    _1821 = int(spvFindLSB(_634 & uint((_1820 < 31) ? (~((1 << ((_1820 + 1) & 31)) - 1)) : 0)));
                    if (_1821 >= 0)
                    {
                        _643 = _1821;
                        break;
                    }
                    _1824 = _641 + 1u;
                    _1823 = Fwd_TileLightMask._m0[_1824 + _406];
                    _1820 = _1821;
                    _634 = _1823;
                    _641 = _1824;
                    continue;
                }
                else
                {
                    _643 = _1820;
                    break;
                }
            }
            _633 = _634;
            _636 = _637;
            _638 = _639;
            _640 = _641;
            _642 = _643;
            continue;
        }
        float3 _654 = ((_638 * (((PER_MATERIAL.MatDifColor.xyz * _266.xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _636) + _213;
        float4 _655 = float4(_654.x, _654.y, _654.z, float4(0.0).w);
        _655.w = 1.0;
        float _695 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1847;
        if (abs(_695) > 0.00999999977648258209228515625)
        {
            _1847 = (exp(_695 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _695;
        }
        else
        {
            _1847 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1848 = length(in.in_var_TEXCOORD3.xyz);
        float _1858 = fast::clamp((_1848 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1868 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1847 * (_1848 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1858 * (2.0 - _1858)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1872 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_171, _171, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1897 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1872 * (2.0 - _1872)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1848 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_407, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1868).xyz, _655.xyz, float3(fast::clamp(_1868, 0.0, 1.0)));
        _1899 = float4(_1897.x, _1897.y, _1897.z, _655.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1899;
    return out;
}

