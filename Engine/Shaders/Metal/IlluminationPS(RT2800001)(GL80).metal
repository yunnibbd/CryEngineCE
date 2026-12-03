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

constant float3 _167 = {};
constant float _168 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> detailTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1897;
    do
    {
        float3 _183 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _185 = dot(_183, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _209;
        if (_185)
        {
            float4 _194 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _195 = _194.xyz;
            _209 = _183 * precise::max((_195 * powr(precise::max(dot(_195, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _194.w, float3(0.0)).xyz;
        }
        else
        {
            _209 = _183;
        }
        if (_185 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1897 = float4(_209.x, _209.y, _209.z, float4(0.0).w);
            break;
        }
        float4 _231 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _233 = PER_MATERIAL.MatSpecColor.w * _231.x;
        float4 _239 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _241 = PER_MATERIAL.MatDifColor.xyz * _239.xyz;
        float4 _258 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _263 = ((_258.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float _267 = _233 + (_233 * _263.w);
        float3 _273 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_263.x, _263.y, float3(0.0, 0.0, 1.0).z));
        float2 _278 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _283 = _278 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _286 = int(_283.x);
        int _287 = int(_283.y);
        int3 _289 = int4(_286, _287, 0, 0).xyz;
        float3 _300 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_289.xy), uint(_289.z), 0).x);
        float3 _302 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _304 = fast::clamp(dot(_273, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _306 = 1.0 - precise::min(_267, 1.0);
        float _307 = _306 * _306;
        float3 _309 = fast::normalize(_302 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _313 = abs(dot(_273, _302));
        float _314 = _313 + 9.9999997473787516355514526367188e-06;
        float3 _315 = float3(_304);
        float3 _317 = float3(fast::clamp(dot(_302, _309), 0.0, 1.0));
        float _320 = mix(1.0, 0.662251651287078857421875, _307);
        float3 _321 = float3(0.5 * _307);
        float3 _325 = _321 + (((_317 * 2.0) * _317) * _307);
        float _326 = _325.x;
        float3 _327 = float3(1.0) - _315;
        float _328 = _327.x;
        float3 _334 = float3(1.0) - precise::max(float3(_314), float3(0.100000001490116119384765625));
        float _335 = _334.x;
        float _339 = (((_335 * _335) * _335) * _335) * _335;
        float _345 = 1.0 - _267;
        float _346 = _345 * _345;
        float _347 = precise::max(_346, 0.001000000047497451305389404296875);
        float _348 = _347 * _347;
        float _350 = fast::clamp(dot(_273, _309), 0.0, 1.0);
        float _354 = (((_350 * _348) - _350) * _350) + 1.0;
        float _362 = sqrt((((((-9.9999997473787516355514526367188e-06) - _313) * _348) + _314) * _314) + _348);
        float3 _377 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _391 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _393 = _391.x;
        uint _404 = ((uint(_278.y * float(_391.y)) * _393) + uint(_278.x * float(_393))) * 8u;
        float3 _405 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _406 = -_405;
        float _408 = 6.0 - (_267 * 6.0);
        float _410 = fast::clamp(dot(_406, _273), 0.0, 1.0);
        float4 _414 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_410, _267), level(0.0));
        float3 _417 = mix(_414.xxx, _414.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _420 = Fwd_RandomRotations.read(uint2(uint2(_283)), 0u);
        float _421 = _420.w;
        float _423 = fast::clamp(1.0 - _421, 0.0, 1.0);
        float _426 = fast::clamp(1.0 - (_421 * 1.5), 0.0, 1.0);
        float _427 = _423 * _423;
        float _429 = precise::max(_426 * _426, 0.300000011920928955078125);
        float _434 = fast::clamp((powr(_410 + _429, _267) - 1.0) + _429, 0.0, 1.0);
        float3 _438;
        float3 _441;
        _438 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _377, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _309), 0.0, 1.0), 5.0))) * ((_348 / (_354 * _354)) * (0.5 / ((_304 * _362) + (_314 * sqrt(((((-_304) * _348) + _304) * _304) + _348)))))) * _304) * _300;
        _441 = _300 * (_315 * ((mix(1.0, _326, (((_328 * _328) * _328) * _328) * _328) * mix(1.0, _326, _339)) * _320)).x;
        float3 _439;
        float3 _442;
        float _444;
        int _446;
        uint _448;
        uint _450;
        int _453;
        float _443 = 0.0;
        int _445 = -1;
        uint _447 = Fwd_TileLightMask._m0[_404];
        uint _449 = 0u;
        for (;;)
        {
            _453 = _445;
            _448 = _447;
            _450 = _449;
            int _454;
            uint _456;
            uint _457;
            for (;;)
            {
                if (_450 < 8u)
                {
                    _454 = int(spvFindLSB(_448 & uint((_453 < 31) ? (~((1 << ((_453 + 1) & 31)) - 1)) : 0)));
                    if (_454 >= 0)
                    {
                        _446 = _454;
                        break;
                    }
                    _457 = _450 + 1u;
                    _456 = Fwd_TileLightMask._m0[_457 + _404];
                    _453 = _454;
                    _448 = _456;
                    _450 = _457;
                    continue;
                }
                else
                {
                    _446 = _453;
                    break;
                }
            }
            uint _478 = uint(_446) + (_450 * 32u);
            int _481 = int(Fwd_TiledLightsShadeInfo._m0[_478].lightType);
            if ((_446 < 0) || (_481 > 4))
            {
                break;
            }
            if (((_481 == 1) && (_443 < 1.0)) && true)
            {
                float3 _504 = Fwd_TiledLightsShadeInfo._m0[_478].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _508 = dot(Fwd_TiledLightsShadeInfo._m0[_478].projectorMatrix[0u].xyz, _504);
                float _512 = dot(Fwd_TiledLightsShadeInfo._m0[_478].projectorMatrix[1u].xyz, _504);
                float _516 = dot(Fwd_TiledLightsShadeInfo._m0[_478].projectorMatrix[2u].xyz, _504);
                float3 _517 = float3(_508, _512, _516);
                float3 _628;
                float3 _629;
                float _630;
                if (((abs(_508) < 1.0) && (abs(_512) < 1.0)) && (abs(_516) < 1.0))
                {
                    float3 _528 = _517 * _517;
                    float3 _529 = _528.yzx;
                    float3 _530 = _528.zxy;
                    float3 _543 = (_517 * sqrt((float3(1.0) - ((_529 + _530) * 0.5)) + ((_529 * _530) * 0.3333333432674407958984375))) * 1.0;
                    float _549 = fast::clamp(fast::clamp(1.0 + dot(_543, -_543), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_478].attenuationParams)[1], 0.0, 1.0);
                    float _565 = (1.0 - _443) * (((_549 * _549) * (3.0 - (2.0 * _549))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_478].attenuationParams)[0]);
                    float _567 = float(Fwd_TiledLightsShadeInfo._m0[_478].resIndex & 65535u);
                    float4 _571 = float4(_273, _567);
                    float3 _581 = Fwd_TiledLightsShadeInfo._m0[_478].color.xyz * _565;
                    float3 _592 = fast::normalize(reflect(_405, _273));
                    float3 _598 = select((_504 + Fwd_TiledLightsShadeInfo._m0[_478].shadowMatrix[0u].xyz) / _592, (_504 + Fwd_TiledLightsShadeInfo._m0[_478].shadowMatrix[1u].xyz) / _592, _592 > float3(0.0));
                    float4 _611 = float4((-_504) + (_592 * precise::min(precise::min(_598.x, _598.y), _598.z)), _567);
                    float4 _615 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _611.xyz, uint(rint(_611.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_478].resIndex >> 24u) & 255u), _408)));
                    _628 = _438 + ((((float3(_615.xyz) * _417).xyz * _581) * _434) * Fwd_TiledLightsShadeInfo._m0[_478].color.w);
                    _629 = _441 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _571.xyz, uint(rint(_571.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_478].resIndex >> 16u) & 255u))).xyz).xyz * _581) * _427);
                    _630 = _443 + _565;
                }
                else
                {
                    _628 = _438;
                    _629 = _441;
                    _630 = _443;
                }
                _439 = _628;
                _442 = _629;
                _444 = _630;
            }
            else
            {
                _439 = _438;
                _442 = _441;
                _444 = _443;
            }
            _438 = _439;
            _441 = _442;
            _443 = _444;
            _445 = _446;
            _447 = _448;
            _449 = _450;
            continue;
        }
        float3 _634;
        float3 _636;
        _634 = _438;
        _636 = _441;
        uint _632;
        float3 _635;
        float3 _637;
        uint _639;
        int _641;
        uint _631 = _448;
        uint _638 = _450;
        int _640 = _446;
        for (;;)
        {
            if (_640 < 0)
            {
                break;
            }
            uint _701 = uint(_640) + (_638 * 32u);
            int _704 = int(Fwd_TiledLightsShadeInfo._m0[_701].lightType);
            float3 _715 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _716 = Fwd_TiledLightsShadeInfo._m0[_701].posRad.xyz - _715;
            float _719 = length(_716);
            if ((true && (_704 > 4)) && (_719 < Fwd_TiledLightsShadeInfo._m0[_701].posRad.w))
            {
                float3 _725 = fast::normalize(_716);
                float _734 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_701].posRad.w - _719) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_701].posRad.w), 0.0, 1.0);
                float _738 = 1.0 + (precise::max(_719 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_701].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_701].attenuationParams)[0]);
                float _741 = (_734 * _734) / (_738 * _738);
                float3 _742 = Fwd_TiledLightsShadeInfo._m0[_701].color.xyz * _741;
                float3 _839;
                bool _840;
                bool _841;
                if (_704 == 6)
                {
                    float3 _836;
                    bool _837;
                    bool _838;
                    if (_741 > 0.0)
                    {
                        float4 _800 = float4(_715, 1.0) * Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix;
                        float _801 = _800.w;
                        float2 _804 = _800.xy / float2(_801);
                        float _806 = _804.x;
                        float _807 = _804.y;
                        bool _813 = ((_801 < 0.0) || (precise::min(_806, _807) < 0.0)) || (precise::max(_806, _807) > 1.0);
                        float3 _830;
                        if (_813)
                        {
                            _830 = _742;
                        }
                        else
                        {
                            float3 _824 = float3(_806, _807, float(Fwd_TiledLightsShadeInfo._m0[_701].resIndex & 65535u));
                            _830 = _742 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _824.xy, uint(rint(_824.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_701].resIndex >> 16u) & 255u))).xxx;
                        }
                        _836 = _830;
                        _837 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_701].shadowParams)[0] > 0.0) ? true : false;
                        _838 = _813 ? true : false;
                    }
                    else
                    {
                        _836 = _742;
                        _837 = false;
                        _838 = false;
                    }
                    _839 = _836;
                    _840 = _837;
                    _841 = _838;
                }
                else
                {
                    bool _747 = _704 == 7;
                    bool _789;
                    if (_747)
                    {
                        float3 _750 = abs(_716);
                        float _751 = _750.x;
                        float _752 = _750.y;
                        float _754 = _750.z;
                        _789 = Fwd_TiledLightsShadeInfo._m0[_701].resIndex != uint((((int(_751 > _752) * int(_751 > _754)) * int(_716.x == _751)) + ((int(_751 <= _752) * int(_752 > _754)) * (2 + int(_716.y == _752)))) + ((int(_751 <= _754) * int(_752 <= _754)) * (4 + int(_716.z == _754))));
                    }
                    else
                    {
                        _789 = false;
                    }
                    _839 = _742;
                    _840 = _747 ? true : false;
                    _841 = _789;
                }
                float3 _1815;
                float3 _1816;
                if (!_841)
                {
                    float _856;
                    if (_840)
                    {
                        uint3 _851 = uint3(int3(_286, _287, int(Fwd_TiledLightsShadeInfo._m0[_701].shadowMaskIndex)));
                        _856 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_851.xy), uint(_851.z), 0u)).x;
                    }
                    else
                    {
                        _856 = 1.0;
                    }
                    float3 _857 = _839 * _856;
                    float _864 = fast::clamp(dot(_273, _725), 0.0, 1.0);
                    float3 _1808;
                    float3 _1809;
                    if (_704 == 8)
                    {
                        float _920 = float(Fwd_TiledLightsShadeInfo._m0[_701].resIndex & 65535u);
                        float3 _1806;
                        float3 _1807;
                        do
                        {
                            float3 _927 = float3(Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[0].z);
                            float3 _931 = float3(Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[1].z);
                            float3 _935 = float3(Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[2].z);
                            float3 _939 = float3(Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[3].z);
                            uint _941 = uint(Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[0].w);
                            bool _943 = Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[1].w != 0.0;
                            bool _945 = Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[2].w != 0.0;
                            float3 _955 = _927 - in.in_var_TEXCOORD3.xyz;
                            bool _957 = dot(_955, cross(_931 - _927, _939 - _927)) < 0.0;
                            bool _958 = !_943;
                            if (_957 && _958)
                            {
                                _1806 = float3(0.0);
                                _1807 = float3(0.0);
                                break;
                            }
                            float _964 = fast::clamp(dot(_273, _406), 0.0, 1.0);
                            float2 _969 = (float2(precise::max(_346, 0.0199999995529651641845703125), sqrt(1.0 - _964)) * 0.984375) + float2(0.0078125);
                            float4 _973 = LTCTex_1.sample(SampStateTrilinearClamp, _969, level(0.0));
                            float4 _977 = LTCTex_2.sample(SampStateTrilinearClamp, _969, level(0.0));
                            float3x3 _984 = float3x3(float3(_973.x, 0.0, _973.z), float3(0.0, 1.0, 0.0), float3(_973.y, 0.0, _973.w));
                            float3 _987 = fast::normalize(_406 - (_273 * _964));
                            float3 _988 = cross(_273, _987);
                            float3 _1796;
                            float3 _1797;
                            if (_941 == 1u)
                            {
                                float3x3 _1486 = float3x3(_987, _988, _273);
                                float3x3 _1487 = _1486 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1488 = _955 * _1487;
                                float3 _1489 = _931 - in.in_var_TEXCOORD3.xyz;
                                float3 _1490 = _1489 * _1487;
                                float3 _1491 = _935 - in.in_var_TEXCOORD3.xyz;
                                float3 _1493 = _939 - in.in_var_TEXCOORD3.xyz;
                                float3 _1494 = _1493 * _1487;
                                float3 _1537;
                                if (_945)
                                {
                                    float3 _1497 = _1490 - _1488;
                                    float3 _1498 = _1494 - _1488;
                                    float3 _1499 = cross(_1497, _1498);
                                    float _1500 = dot(_1499, _1499);
                                    float _1501 = dot(_1499, _1488);
                                    float3 _1505 = ((_1499 * _1501) / float3(_1500)) - _1488;
                                    float _1506 = dot(_1497, _1498);
                                    float _1508 = 1.0 / dot(_1497, _1497);
                                    float3 _1511 = _1498 - ((_1497 * _1506) * _1508);
                                    float _1514 = dot(_1511, _1505) / dot(_1511, _1511);
                                    float3 _1529 = float3(float2(0.125) + (float2((dot(_1497, _1505) * _1508) - ((_1506 * _1508) * _1514), _1514) * 0.75), _920);
                                    _1537 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1529.xy, uint(rint(_1529.z)), level(log(2048.0 * (abs(_1501) / powr(_1500, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1537 = float3(1.0);
                                }
                                float3 _1538 = fast::normalize(_1488);
                                float3 _1539 = fast::normalize(_1490);
                                float3 _1540 = fast::normalize(_1491 * _1487);
                                float3 _1541 = fast::normalize(_1494);
                                float _1542 = dot(_1538, _1539);
                                float _1543 = abs(_1542);
                                float _1551 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1543)) * _1543)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1543) * _1543));
                                float _1562 = dot(_1539, _1540);
                                float _1563 = abs(_1562);
                                float _1571 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1563)) * _1563)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1563) * _1563));
                                float _1583 = dot(_1540, _1541);
                                float _1584 = abs(_1583);
                                float _1592 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1584)) * _1584)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1584) * _1584));
                                float _1604 = dot(_1541, _1538);
                                float _1605 = abs(_1604);
                                float _1613 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1605)) * _1605)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1605) * _1605));
                                float3 _1624 = (((cross(_1538, _1539) * ((_1542 > 0.0) ? _1551 : ((0.5 * rsqrt(precise::max(1.0 - (_1542 * _1542), 1.0000000116860974230803549289703e-07))) - _1551))) + (cross(_1539, _1540) * ((_1562 > 0.0) ? _1571 : ((0.5 * rsqrt(precise::max(1.0 - (_1562 * _1562), 1.0000000116860974230803549289703e-07))) - _1571)))) + (cross(_1540, _1541) * ((_1583 > 0.0) ? _1592 : ((0.5 * rsqrt(precise::max(1.0 - (_1583 * _1583), 1.0000000116860974230803549289703e-07))) - _1592)))) + (cross(_1541, _1538) * ((_1604 > 0.0) ? _1613 : ((0.5 * rsqrt(precise::max(1.0 - (_1604 * _1604), 1.0000000116860974230803549289703e-07))) - _1613)));
                                float _1625 = length(_1624);
                                float _1626 = _1624.z;
                                float3x3 _1643 = _1486 * _984;
                                float3 _1644 = _955 * _1643;
                                float3 _1645 = _1489 * _1643;
                                float3 _1647 = _1493 * _1643;
                                float3 _1690;
                                if (_945)
                                {
                                    float3 _1650 = _1645 - _1644;
                                    float3 _1651 = _1647 - _1644;
                                    float3 _1652 = cross(_1650, _1651);
                                    float _1653 = dot(_1652, _1652);
                                    float _1654 = dot(_1652, _1644);
                                    float3 _1658 = ((_1652 * _1654) / float3(_1653)) - _1644;
                                    float _1659 = dot(_1650, _1651);
                                    float _1661 = 1.0 / dot(_1650, _1650);
                                    float3 _1664 = _1651 - ((_1650 * _1659) * _1661);
                                    float _1667 = dot(_1664, _1658) / dot(_1664, _1664);
                                    float3 _1682 = float3(float2(0.125) + (float2((dot(_1650, _1658) * _1661) - ((_1659 * _1661) * _1667), _1667) * 0.75), _920);
                                    _1690 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1682.xy, uint(rint(_1682.z)), level(log(2048.0 * (abs(_1654) / powr(_1653, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1690 = float3(1.0);
                                }
                                float3 _1691 = fast::normalize(_1644);
                                float3 _1692 = fast::normalize(_1645);
                                float3 _1693 = fast::normalize(_1491 * _1643);
                                float3 _1694 = fast::normalize(_1647);
                                float _1695 = dot(_1691, _1692);
                                float _1696 = abs(_1695);
                                float _1704 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1696)) * _1696)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1696) * _1696));
                                float _1715 = dot(_1692, _1693);
                                float _1716 = abs(_1715);
                                float _1724 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1716)) * _1716)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1716) * _1716));
                                float _1736 = dot(_1693, _1694);
                                float _1737 = abs(_1736);
                                float _1745 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1737)) * _1737)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1737) * _1737));
                                float _1757 = dot(_1694, _1691);
                                float _1758 = abs(_1757);
                                float _1766 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1758)) * _1758)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1758) * _1758));
                                float3 _1777 = (((cross(_1691, _1692) * ((_1695 > 0.0) ? _1704 : ((0.5 * rsqrt(precise::max(1.0 - (_1695 * _1695), 1.0000000116860974230803549289703e-07))) - _1704))) + (cross(_1692, _1693) * ((_1715 > 0.0) ? _1724 : ((0.5 * rsqrt(precise::max(1.0 - (_1715 * _1715), 1.0000000116860974230803549289703e-07))) - _1724)))) + (cross(_1693, _1694) * ((_1736 > 0.0) ? _1745 : ((0.5 * rsqrt(precise::max(1.0 - (_1736 * _1736), 1.0000000116860974230803549289703e-07))) - _1745)))) + (cross(_1694, _1691) * ((_1757 > 0.0) ? _1766 : ((0.5 * rsqrt(precise::max(1.0 - (_1757 * _1757), 1.0000000116860974230803549289703e-07))) - _1766)));
                                float _1778 = length(_1777);
                                float _1779 = _1777.z;
                                _1796 = float3(_1625 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_957 ? (-_1626) : _1626) / _1625) * 0.5) + 0.5, _1625) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1537;
                                _1797 = float3(_1778 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_957 ? (-_1779) : _1779) / _1778) * 0.5) + 0.5, _1778) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1690;
                            }
                            else
                            {
                                float3 _1484;
                                float3 _1485;
                                if (_941 == 2u)
                                {
                                    float3 _1007;
                                    float3 _1009;
                                    float3 _1011;
                                    float3 _1246;
                                    do
                                    {
                                        float3x3 _1000 = float3x3(_987, _988, _273);
                                        float3 _1001 = _955 * _1000;
                                        float3 _1003 = (_931 - in.in_var_TEXCOORD3.xyz) * _1000;
                                        float3 _1005 = (_935 - in.in_var_TEXCOORD3.xyz) * _1000;
                                        _1007 = (_1001 + _1005) * 0.5;
                                        _1009 = (_1003 - _1005) * 0.5;
                                        _1011 = (_1003 - _1001) * 0.5;
                                        float3 _1012 = _1007 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1013 = _1009 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1014 = _1011 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1016 = dot(cross(_1013, _1014), _1012);
                                        bool _1017 = _1016 < 9.9999999747524270787835121154785e-07;
                                        if (_958 && _1017)
                                        {
                                            _1246 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_943 && _1017) && (_1016 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1246 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1027 = dot(_1013, _1013);
                                        float _1028 = dot(_1014, _1014);
                                        float _1029 = dot(_1013, _1014);
                                        float _1031 = _1027 * _1028;
                                        float _1084;
                                        float _1085;
                                        float3 _1086;
                                        float3 _1087;
                                        if ((abs(_1029) / sqrt(_1031)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1044 = _1027 + _1028;
                                            float _1049 = 2.0 * sqrt(((-_1029) * _1029) + _1031);
                                            float _1052 = 0.5 * sqrt(_1044 - _1049);
                                            float _1055 = 0.5 * sqrt(_1044 + _1049);
                                            float _1056 = _1052 + _1055;
                                            float _1057 = _1052 - _1055;
                                            float _1058 = _1056 * _1056;
                                            float _1059 = _1057 * _1057;
                                            float3 _1078;
                                            float3 _1079;
                                            if (_1027 > _1028)
                                            {
                                                float3 _1071 = _1013 * _1029;
                                                _1078 = _1071 + (_1014 * (_1059 - _1027));
                                                _1079 = _1071 + (_1014 * (_1058 - _1027));
                                            }
                                            else
                                            {
                                                float3 _1064 = _1014 * _1029;
                                                _1078 = _1064 + (_1013 * (_1059 - _1028));
                                                _1079 = _1064 + (_1013 * (_1058 - _1028));
                                            }
                                            _1084 = 1.0 / _1059;
                                            _1085 = 1.0 / _1058;
                                            _1086 = fast::normalize(_1078);
                                            _1087 = fast::normalize(_1079);
                                        }
                                        else
                                        {
                                            float _1038 = 1.0 / _1027;
                                            float _1039 = 1.0 / _1028;
                                            _1084 = _1039;
                                            _1085 = _1038;
                                            _1086 = _1014 * sqrt(_1039);
                                            _1087 = _1013 * sqrt(_1038);
                                        }
                                        float3 _1088 = cross(_1087, _1086);
                                        float3 _1094;
                                        if (dot(_1012, _1088) < 0.0)
                                        {
                                            _1094 = _1088 * (-1.0);
                                        }
                                        else
                                        {
                                            _1094 = _1088;
                                        }
                                        float _1095 = dot(_1094, _1012);
                                        float _1097 = dot(_1087, _1012) / _1095;
                                        float _1099 = dot(_1086, _1012) / _1095;
                                        float _1100 = _1095 * _1095;
                                        float _1101 = _1085 * _1100;
                                        float _1102 = _1084 * _1100;
                                        float _1103 = _1101 * _1102;
                                        float _1105 = 1.0 + (_1097 * _1097);
                                        float _1106 = _1099 * _1099;
                                        float4 _1116 = float4(_1103, ((_1103 * (_1105 + _1106)) - _1101) - _1102, (1.0 - (_1101 * _1105)) - (_1102 * (1.0 + _1106)), 1.0);
                                        float2 _1118 = _1116.yz * float2(0.3333333432674407958984375);
                                        float _1120 = _1118.y;
                                        float _1121 = _1118.x;
                                        float _1122 = -_1120;
                                        float _1124 = (_1122 * _1120) + _1121;
                                        float _1125 = -_1121;
                                        float _1127 = (_1125 * _1120) + _1103;
                                        float _1130 = dot(float2(_1120, _1125), float4(_1116.x, _1118.x, _1118.y, _1116.w).xy);
                                        float _1140 = sqrt(dot(float2(4.0 * _1124, -_1127), float3(_1124, _1127, _1130).zy));
                                        float _1143 = precise::atan2(_1140, -((((-2.0) * _1120) * _1124) + _1127)) * 0.3333333432674407958984375;
                                        float _1146 = 2.0 * sqrt(-_1124);
                                        float _1148 = _1146 * cos(_1143);
                                        float _1151 = _1146 * cos(_1143 + 2.0943334102630615234375);
                                        float _1156 = (((_1148 + _1151) > (2.0 * _1120)) ? _1148 : _1151) - _1120;
                                        float _1157 = -_1103;
                                        float _1159 = 2.0 * _1121;
                                        float _1165 = precise::atan2(_1103 * _1140, -((_1157 * _1127) + (_1159 * _1130))) * 0.3333333432674407958984375;
                                        float _1168 = 2.0 * sqrt(-_1130);
                                        float _1170 = _1168 * cos(_1165);
                                        float _1173 = _1168 * cos(_1165 + 2.0943334102630615234375);
                                        float _1177 = (((_1170 + _1173) < _1159) ? _1170 : _1173) + _1121;
                                        float _1180 = ((-_1156) * _1177) - _1157;
                                        float _1188 = _1157 / _1177;
                                        float _1189 = ((_1121 * _1180) - (_1120 * (_1156 * _1157))) / ((_1122 * _1180) + (_1121 * _1177));
                                        float3 _1190 = float3(_1188, _1189, _1156);
                                        float3 _1205;
                                        if ((_1188 < _1189) && (_1188 < _1156))
                                        {
                                            _1205 = _1190.yxz;
                                        }
                                        else
                                        {
                                            float3 _1203;
                                            if ((_1156 < _1188) && (_1156 < _1189))
                                            {
                                                _1203 = _1190.xzy;
                                            }
                                            else
                                            {
                                                _1203 = _1190;
                                            }
                                            _1205 = _1203;
                                        }
                                        float _1220 = -_1205.y;
                                        float _1222 = sqrt(_1220 / _1205.z);
                                        float _1224 = sqrt(_1220 / _1205.x);
                                        float _1232 = (_1222 * _1224) * rsqrt((1.0 + (_1222 * _1222)) * (1.0 + (_1224 * _1224)));
                                        _1246 = float3(_1232 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1101 * _1097) / (_1101 - _1205.y), (_1102 * _1099) / (_1102 - _1205.y), 1.0) * transpose(float3x3(_1087, _1086, _1094))).z * 0.5) + 0.5, _1232) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1483;
                                    do
                                    {
                                        float3 _1249 = _1007 * _984;
                                        float3 _1250 = _1009 * _984;
                                        float3 _1251 = _1011 * _984;
                                        float _1253 = dot(cross(_1250, _1251), _1249);
                                        bool _1254 = _1253 < 9.9999999747524270787835121154785e-07;
                                        if (_958 && _1254)
                                        {
                                            _1483 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_943 && _1254) && (_1253 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1483 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1264 = dot(_1250, _1250);
                                        float _1265 = dot(_1251, _1251);
                                        float _1266 = dot(_1250, _1251);
                                        float _1268 = _1264 * _1265;
                                        float _1321;
                                        float _1322;
                                        float3 _1323;
                                        float3 _1324;
                                        if ((abs(_1266) / sqrt(_1268)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1281 = _1264 + _1265;
                                            float _1286 = 2.0 * sqrt(((-_1266) * _1266) + _1268);
                                            float _1289 = 0.5 * sqrt(_1281 - _1286);
                                            float _1292 = 0.5 * sqrt(_1281 + _1286);
                                            float _1293 = _1289 + _1292;
                                            float _1294 = _1289 - _1292;
                                            float _1295 = _1293 * _1293;
                                            float _1296 = _1294 * _1294;
                                            float3 _1315;
                                            float3 _1316;
                                            if (_1264 > _1265)
                                            {
                                                float3 _1308 = _1250 * _1266;
                                                _1315 = _1308 + (_1251 * (_1296 - _1264));
                                                _1316 = _1308 + (_1251 * (_1295 - _1264));
                                            }
                                            else
                                            {
                                                float3 _1301 = _1251 * _1266;
                                                _1315 = _1301 + (_1250 * (_1296 - _1265));
                                                _1316 = _1301 + (_1250 * (_1295 - _1265));
                                            }
                                            _1321 = 1.0 / _1296;
                                            _1322 = 1.0 / _1295;
                                            _1323 = fast::normalize(_1315);
                                            _1324 = fast::normalize(_1316);
                                        }
                                        else
                                        {
                                            float _1275 = 1.0 / _1264;
                                            float _1276 = 1.0 / _1265;
                                            _1321 = _1276;
                                            _1322 = _1275;
                                            _1323 = _1251 * sqrt(_1276);
                                            _1324 = _1250 * sqrt(_1275);
                                        }
                                        float3 _1325 = cross(_1324, _1323);
                                        float3 _1331;
                                        if (dot(_1249, _1325) < 0.0)
                                        {
                                            _1331 = _1325 * (-1.0);
                                        }
                                        else
                                        {
                                            _1331 = _1325;
                                        }
                                        float _1332 = dot(_1331, _1249);
                                        float _1334 = dot(_1324, _1249) / _1332;
                                        float _1336 = dot(_1323, _1249) / _1332;
                                        float _1337 = _1332 * _1332;
                                        float _1338 = _1322 * _1337;
                                        float _1339 = _1321 * _1337;
                                        float _1340 = _1338 * _1339;
                                        float _1342 = 1.0 + (_1334 * _1334);
                                        float _1343 = _1336 * _1336;
                                        float4 _1353 = float4(_1340, ((_1340 * (_1342 + _1343)) - _1338) - _1339, (1.0 - (_1338 * _1342)) - (_1339 * (1.0 + _1343)), 1.0);
                                        float2 _1355 = _1353.yz * float2(0.3333333432674407958984375);
                                        float _1357 = _1355.y;
                                        float _1358 = _1355.x;
                                        float _1359 = -_1357;
                                        float _1361 = (_1359 * _1357) + _1358;
                                        float _1362 = -_1358;
                                        float _1364 = (_1362 * _1357) + _1340;
                                        float _1367 = dot(float2(_1357, _1362), float4(_1353.x, _1355.x, _1355.y, _1353.w).xy);
                                        float _1377 = sqrt(dot(float2(4.0 * _1361, -_1364), float3(_1361, _1364, _1367).zy));
                                        float _1380 = precise::atan2(_1377, -((((-2.0) * _1357) * _1361) + _1364)) * 0.3333333432674407958984375;
                                        float _1383 = 2.0 * sqrt(-_1361);
                                        float _1385 = _1383 * cos(_1380);
                                        float _1388 = _1383 * cos(_1380 + 2.0943334102630615234375);
                                        float _1393 = (((_1385 + _1388) > (2.0 * _1357)) ? _1385 : _1388) - _1357;
                                        float _1394 = -_1340;
                                        float _1396 = 2.0 * _1358;
                                        float _1402 = precise::atan2(_1340 * _1377, -((_1394 * _1364) + (_1396 * _1367))) * 0.3333333432674407958984375;
                                        float _1405 = 2.0 * sqrt(-_1367);
                                        float _1407 = _1405 * cos(_1402);
                                        float _1410 = _1405 * cos(_1402 + 2.0943334102630615234375);
                                        float _1414 = (((_1407 + _1410) < _1396) ? _1407 : _1410) + _1358;
                                        float _1417 = ((-_1393) * _1414) - _1394;
                                        float _1425 = _1394 / _1414;
                                        float _1426 = ((_1358 * _1417) - (_1357 * (_1393 * _1394))) / ((_1359 * _1417) + (_1358 * _1414));
                                        float3 _1427 = float3(_1425, _1426, _1393);
                                        float3 _1442;
                                        if ((_1425 < _1426) && (_1425 < _1393))
                                        {
                                            _1442 = _1427.yxz;
                                        }
                                        else
                                        {
                                            float3 _1440;
                                            if ((_1393 < _1425) && (_1393 < _1426))
                                            {
                                                _1440 = _1427.xzy;
                                            }
                                            else
                                            {
                                                _1440 = _1427;
                                            }
                                            _1442 = _1440;
                                        }
                                        float _1457 = -_1442.y;
                                        float _1459 = sqrt(_1457 / _1442.z);
                                        float _1461 = sqrt(_1457 / _1442.x);
                                        float _1469 = (_1459 * _1461) * rsqrt((1.0 + (_1459 * _1459)) * (1.0 + (_1461 * _1461)));
                                        _1483 = float3(_1469 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1338 * _1334) / (_1338 - _1442.y), (_1339 * _1336) / (_1339 - _1442.y), 1.0) * transpose(float3x3(_1324, _1323, _1331))).z * 0.5) + 0.5, _1469) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1484 = _1246;
                                    _1485 = _1483;
                                }
                                else
                                {
                                    _1484 = float3(0.0);
                                    _1485 = float3(0.0);
                                }
                                _1796 = _1484;
                                _1797 = _1485;
                            }
                            _1806 = _1796;
                            _1807 = _1797 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_701].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _273), 0.0, 1.0)) * _977.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _977.y));
                            break;
                        } while(false);
                        _1808 = _1806;
                        _1809 = _1807;
                    }
                    else
                    {
                        float3 _870 = fast::normalize(_302 + _725);
                        float3 _873 = float3(_864);
                        float3 _874 = float3(fast::clamp(dot(_302, _870), 0.0, 1.0));
                        float3 _878 = _321 + (((_874 * 2.0) * _874) * _307);
                        float _879 = _878.x;
                        float3 _880 = float3(1.0) - _873;
                        float _881 = _880.x;
                        float3 _892;
                        _892.x = (_873 * ((mix(1.0, _879, (((_881 * _881) * _881) * _881) * _881) * mix(1.0, _879, _339)) * _320)).x;
                        float _894 = fast::clamp(dot(_273, _870), 0.0, 1.0);
                        float _898 = (((_894 * _348) - _894) * _894) + 1.0;
                        _1808 = _892;
                        _1809 = (mix(PER_MATERIAL.MatSpecColor.xyz, _377, float3(powr(1.0 - fast::clamp(dot(_725, _870), 0.0, 1.0), 5.0))) * ((_348 / (_898 * _898)) * (0.5 / ((_864 * _362) + (_314 * sqrt(((((-_864) * _348) + _864) * _864) + _348)))))) * _864;
                    }
                    _1815 = _634 + (_1809 * _857);
                    _1816 = _636 + (_857 * _1808.x);
                }
                else
                {
                    _1815 = _634;
                    _1816 = _636;
                }
                _635 = _1815;
                _637 = _1816;
            }
            else
            {
                _635 = _634;
                _637 = _636;
            }
            _632 = _631;
            _639 = _638;
            int _1819;
            uint _1821;
            uint _1822;
            int _1818 = _640;
            for (;;)
            {
                if (_639 < 8u)
                {
                    _1819 = int(spvFindLSB(_632 & uint((_1818 < 31) ? (~((1 << ((_1818 + 1) & 31)) - 1)) : 0)));
                    if (_1819 >= 0)
                    {
                        _641 = _1819;
                        break;
                    }
                    _1822 = _639 + 1u;
                    _1821 = Fwd_TileLightMask._m0[_1822 + _404];
                    _1818 = _1819;
                    _632 = _1821;
                    _639 = _1822;
                    continue;
                }
                else
                {
                    _641 = _1818;
                    break;
                }
            }
            _631 = _632;
            _634 = _635;
            _636 = _637;
            _638 = _639;
            _640 = _641;
            continue;
        }
        float3 _652 = ((_636 * ((_241 + (_241 * _263.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _634) + _209;
        float4 _653 = float4(_652.x, _652.y, _652.z, float4(0.0).w);
        _653.w = 1.0;
        float _693 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1845;
        if (abs(_693) > 0.00999999977648258209228515625)
        {
            _1845 = (exp(_693 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _693;
        }
        else
        {
            _1845 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1846 = length(in.in_var_TEXCOORD3.xyz);
        float _1856 = fast::clamp((_1846 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1866 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1845 * (_1846 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1856 * (2.0 - _1856)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1870 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_168, _168, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1895 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1870 * (2.0 - _1870)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1846 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_405, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1866).xyz, _653.xyz, float3(fast::clamp(_1866, 0.0, 1.0)));
        _1897 = float4(_1895.x, _1895.y, _1895.z, _653.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1897;
    return out;
}

