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

constant float3 _170 = {};
constant float3 _171 = {};
constant float _172 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> detailTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(6)]], texture2d<float> LTCTex_1 [[texture(7)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(8)]], texture2d_array<float> Fwd_SpotTexArray [[texture(9)]], texture2d<float> Fwd_RandomRotations [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1919;
    do
    {
        float3 _188 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _190 = dot(_188, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _214;
        if (_190)
        {
            float4 _199 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _200 = _199.xyz;
            _214 = _188 * precise::max((_200 * powr(precise::max(dot(_200, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _199.w, float3(0.0)).xyz;
        }
        else
        {
            _214 = _188;
        }
        if (_190 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1919 = float4(_214.x, _214.y, _214.z, float4(0.0).w);
            break;
        }
        float4 _233 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _234 = float3(_233.y, _233.x, _170.z);
        float2 _235 = _233.yx;
        _234.z = sqrt(fast::clamp(1.0 + dot(_235, -_235), 0.0, 1.0));
        float4 _248 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _250 = PER_MATERIAL.MatSpecColor.w * _248.x;
        float4 _256 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _262 = (PER_MATERIAL.MatDifColor.xyz * _256.xyz) * in.in_var_COLOR0.xyz;
        float4 _277 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _282 = ((_277.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _285 = _234.xy + _282.xy;
        float _289 = _250 + (_250 * _282.w);
        float3 _295 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_285.x, _285.y, _234.z));
        float2 _300 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _305 = _300 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _308 = int(_305.x);
        int _309 = int(_305.y);
        int3 _311 = int4(_308, _309, 0, 0).xyz;
        float3 _322 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_311.xy), uint(_311.z), 0).x);
        float3 _324 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _326 = fast::clamp(dot(_295, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _328 = 1.0 - precise::min(_289, 1.0);
        float _329 = _328 * _328;
        float3 _331 = fast::normalize(_324 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _335 = abs(dot(_295, _324));
        float _336 = _335 + 9.9999997473787516355514526367188e-06;
        float3 _337 = float3(_326);
        float3 _339 = float3(fast::clamp(dot(_324, _331), 0.0, 1.0));
        float _342 = mix(1.0, 0.662251651287078857421875, _329);
        float3 _343 = float3(0.5 * _329);
        float3 _347 = _343 + (((_339 * 2.0) * _339) * _329);
        float _348 = _347.x;
        float3 _349 = float3(1.0) - _337;
        float _350 = _349.x;
        float3 _356 = float3(1.0) - precise::max(float3(_336), float3(0.100000001490116119384765625));
        float _357 = _356.x;
        float _361 = (((_357 * _357) * _357) * _357) * _357;
        float _367 = 1.0 - _289;
        float _368 = _367 * _367;
        float _369 = precise::max(_368, 0.001000000047497451305389404296875);
        float _370 = _369 * _369;
        float _372 = fast::clamp(dot(_295, _331), 0.0, 1.0);
        float _376 = (((_372 * _370) - _372) * _372) + 1.0;
        float _384 = sqrt((((((-9.9999997473787516355514526367188e-06) - _335) * _370) + _336) * _336) + _370);
        float3 _399 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _413 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _415 = _413.x;
        uint _426 = ((uint(_300.y * float(_413.y)) * _415) + uint(_300.x * float(_415))) * 8u;
        float3 _427 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _428 = -_427;
        float _430 = 6.0 - (_289 * 6.0);
        float _432 = fast::clamp(dot(_428, _295), 0.0, 1.0);
        float4 _436 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_432, _289), level(0.0));
        float3 _439 = mix(_436.xxx, _436.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _442 = Fwd_RandomRotations.read(uint2(uint2(_305)), 0u);
        float _443 = _442.w;
        float _445 = fast::clamp(1.0 - _443, 0.0, 1.0);
        float _448 = fast::clamp(1.0 - (_443 * 1.5), 0.0, 1.0);
        float _449 = _445 * _445;
        float _451 = precise::max(_448 * _448, 0.300000011920928955078125);
        float _456 = fast::clamp((powr(_432 + _451, _289) - 1.0) + _451, 0.0, 1.0);
        float3 _460;
        float3 _463;
        _460 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _399, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _331), 0.0, 1.0), 5.0))) * ((_370 / (_376 * _376)) * (0.5 / ((_326 * _384) + (_336 * sqrt(((((-_326) * _370) + _326) * _326) + _370)))))) * _326) * _322;
        _463 = _322 * (_337 * ((mix(1.0, _348, (((_350 * _350) * _350) * _350) * _350) * mix(1.0, _348, _361)) * _342)).x;
        float3 _461;
        float3 _464;
        float _466;
        int _468;
        uint _470;
        uint _472;
        int _475;
        float _465 = 0.0;
        int _467 = -1;
        uint _469 = Fwd_TileLightMask._m0[_426];
        uint _471 = 0u;
        for (;;)
        {
            _475 = _467;
            _470 = _469;
            _472 = _471;
            int _476;
            uint _478;
            uint _479;
            for (;;)
            {
                if (_472 < 8u)
                {
                    _476 = int(spvFindLSB(_470 & uint((_475 < 31) ? (~((1 << ((_475 + 1) & 31)) - 1)) : 0)));
                    if (_476 >= 0)
                    {
                        _468 = _476;
                        break;
                    }
                    _479 = _472 + 1u;
                    _478 = Fwd_TileLightMask._m0[_479 + _426];
                    _475 = _476;
                    _470 = _478;
                    _472 = _479;
                    continue;
                }
                else
                {
                    _468 = _475;
                    break;
                }
            }
            uint _500 = uint(_468) + (_472 * 32u);
            int _503 = int(Fwd_TiledLightsShadeInfo._m0[_500].lightType);
            if ((_468 < 0) || (_503 > 4))
            {
                break;
            }
            if (((_503 == 1) && (_465 < 1.0)) && true)
            {
                float3 _526 = Fwd_TiledLightsShadeInfo._m0[_500].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _530 = dot(Fwd_TiledLightsShadeInfo._m0[_500].projectorMatrix[0u].xyz, _526);
                float _534 = dot(Fwd_TiledLightsShadeInfo._m0[_500].projectorMatrix[1u].xyz, _526);
                float _538 = dot(Fwd_TiledLightsShadeInfo._m0[_500].projectorMatrix[2u].xyz, _526);
                float3 _539 = float3(_530, _534, _538);
                float3 _650;
                float3 _651;
                float _652;
                if (((abs(_530) < 1.0) && (abs(_534) < 1.0)) && (abs(_538) < 1.0))
                {
                    float3 _550 = _539 * _539;
                    float3 _551 = _550.yzx;
                    float3 _552 = _550.zxy;
                    float3 _565 = (_539 * sqrt((float3(1.0) - ((_551 + _552) * 0.5)) + ((_551 * _552) * 0.3333333432674407958984375))) * 1.0;
                    float _571 = fast::clamp(fast::clamp(1.0 + dot(_565, -_565), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_500].attenuationParams)[1], 0.0, 1.0);
                    float _587 = (1.0 - _465) * (((_571 * _571) * (3.0 - (2.0 * _571))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_500].attenuationParams)[0]);
                    float _589 = float(Fwd_TiledLightsShadeInfo._m0[_500].resIndex & 65535u);
                    float4 _593 = float4(_295, _589);
                    float3 _603 = Fwd_TiledLightsShadeInfo._m0[_500].color.xyz * _587;
                    float3 _614 = fast::normalize(reflect(_427, _295));
                    float3 _620 = select((_526 + Fwd_TiledLightsShadeInfo._m0[_500].shadowMatrix[0u].xyz) / _614, (_526 + Fwd_TiledLightsShadeInfo._m0[_500].shadowMatrix[1u].xyz) / _614, _614 > float3(0.0));
                    float4 _633 = float4((-_526) + (_614 * precise::min(precise::min(_620.x, _620.y), _620.z)), _589);
                    _650 = _460 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _633.xyz, uint(rint(_633.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_500].resIndex >> 24u) & 255u), _430))).xyz) * _439).xyz * _603) * _456) * Fwd_TiledLightsShadeInfo._m0[_500].color.w);
                    _651 = _463 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _593.xyz, uint(rint(_593.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_500].resIndex >> 16u) & 255u))).xyz).xyz * _603) * _449);
                    _652 = _465 + _587;
                }
                else
                {
                    _650 = _460;
                    _651 = _463;
                    _652 = _465;
                }
                _461 = _650;
                _464 = _651;
                _466 = _652;
            }
            else
            {
                _461 = _460;
                _464 = _463;
                _466 = _465;
            }
            _460 = _461;
            _463 = _464;
            _465 = _466;
            _467 = _468;
            _469 = _470;
            _471 = _472;
            continue;
        }
        float3 _656;
        float3 _658;
        _656 = _460;
        _658 = _463;
        uint _654;
        float3 _657;
        float3 _659;
        uint _661;
        int _663;
        uint _653 = _470;
        uint _660 = _472;
        int _662 = _468;
        for (;;)
        {
            if (_662 < 0)
            {
                break;
            }
            uint _723 = uint(_662) + (_660 * 32u);
            int _726 = int(Fwd_TiledLightsShadeInfo._m0[_723].lightType);
            float3 _737 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _738 = Fwd_TiledLightsShadeInfo._m0[_723].posRad.xyz - _737;
            float _741 = length(_738);
            if ((true && (_726 > 4)) && (_741 < Fwd_TiledLightsShadeInfo._m0[_723].posRad.w))
            {
                float3 _747 = fast::normalize(_738);
                float _756 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_723].posRad.w - _741) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_723].posRad.w), 0.0, 1.0);
                float _760 = 1.0 + (precise::max(_741 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_723].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_723].attenuationParams)[0]);
                float _763 = (_756 * _756) / (_760 * _760);
                float3 _764 = Fwd_TiledLightsShadeInfo._m0[_723].color.xyz * _763;
                float3 _861;
                bool _862;
                bool _863;
                if (_726 == 6)
                {
                    float3 _858;
                    bool _859;
                    bool _860;
                    if (_763 > 0.0)
                    {
                        float4 _822 = float4(_737, 1.0) * Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix;
                        float _823 = _822.w;
                        float2 _826 = _822.xy / float2(_823);
                        float _828 = _826.x;
                        float _829 = _826.y;
                        bool _835 = ((_823 < 0.0) || (precise::min(_828, _829) < 0.0)) || (precise::max(_828, _829) > 1.0);
                        float3 _852;
                        if (_835)
                        {
                            _852 = _764;
                        }
                        else
                        {
                            float3 _846 = float3(_828, _829, float(Fwd_TiledLightsShadeInfo._m0[_723].resIndex & 65535u));
                            _852 = _764 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _846.xy, uint(rint(_846.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_723].resIndex >> 16u) & 255u))).xxx;
                        }
                        _858 = _852;
                        _859 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_723].shadowParams)[0] > 0.0) ? true : false;
                        _860 = _835 ? true : false;
                    }
                    else
                    {
                        _858 = _764;
                        _859 = false;
                        _860 = false;
                    }
                    _861 = _858;
                    _862 = _859;
                    _863 = _860;
                }
                else
                {
                    bool _769 = _726 == 7;
                    bool _811;
                    if (_769)
                    {
                        float3 _772 = abs(_738);
                        float _773 = _772.x;
                        float _774 = _772.y;
                        float _776 = _772.z;
                        _811 = Fwd_TiledLightsShadeInfo._m0[_723].resIndex != uint((((int(_773 > _774) * int(_773 > _776)) * int(_738.x == _773)) + ((int(_773 <= _774) * int(_774 > _776)) * (2 + int(_738.y == _774)))) + ((int(_773 <= _776) * int(_774 <= _776)) * (4 + int(_738.z == _776))));
                    }
                    else
                    {
                        _811 = false;
                    }
                    _861 = _764;
                    _862 = _769 ? true : false;
                    _863 = _811;
                }
                float3 _1837;
                float3 _1838;
                if (!_863)
                {
                    float _878;
                    if (_862)
                    {
                        uint3 _873 = uint3(int3(_308, _309, int(Fwd_TiledLightsShadeInfo._m0[_723].shadowMaskIndex)));
                        _878 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_873.xy), uint(_873.z), 0u)).x;
                    }
                    else
                    {
                        _878 = 1.0;
                    }
                    float3 _879 = _861 * _878;
                    float _886 = fast::clamp(dot(_295, _747), 0.0, 1.0);
                    float3 _1830;
                    float3 _1831;
                    if (_726 == 8)
                    {
                        float _942 = float(Fwd_TiledLightsShadeInfo._m0[_723].resIndex & 65535u);
                        float3 _1828;
                        float3 _1829;
                        do
                        {
                            float3 _949 = float3(Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[0].z);
                            float3 _953 = float3(Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[1].z);
                            float3 _957 = float3(Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[2].z);
                            float3 _961 = float3(Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[3].z);
                            uint _963 = uint(Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[0].w);
                            bool _965 = Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[1].w != 0.0;
                            bool _967 = Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[2].w != 0.0;
                            float3 _977 = _949 - in.in_var_TEXCOORD3.xyz;
                            bool _979 = dot(_977, cross(_953 - _949, _961 - _949)) < 0.0;
                            bool _980 = !_965;
                            if (_979 && _980)
                            {
                                _1828 = float3(0.0);
                                _1829 = float3(0.0);
                                break;
                            }
                            float _986 = fast::clamp(dot(_295, _428), 0.0, 1.0);
                            float2 _991 = (float2(precise::max(_368, 0.0199999995529651641845703125), sqrt(1.0 - _986)) * 0.984375) + float2(0.0078125);
                            float4 _995 = LTCTex_1.sample(SampStateTrilinearClamp, _991, level(0.0));
                            float4 _999 = LTCTex_2.sample(SampStateTrilinearClamp, _991, level(0.0));
                            float3x3 _1006 = float3x3(float3(_995.x, 0.0, _995.z), float3(0.0, 1.0, 0.0), float3(_995.y, 0.0, _995.w));
                            float3 _1009 = fast::normalize(_428 - (_295 * _986));
                            float3 _1010 = cross(_295, _1009);
                            float3 _1818;
                            float3 _1819;
                            if (_963 == 1u)
                            {
                                float3x3 _1508 = float3x3(_1009, _1010, _295);
                                float3x3 _1509 = _1508 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1510 = _977 * _1509;
                                float3 _1511 = _953 - in.in_var_TEXCOORD3.xyz;
                                float3 _1512 = _1511 * _1509;
                                float3 _1513 = _957 - in.in_var_TEXCOORD3.xyz;
                                float3 _1515 = _961 - in.in_var_TEXCOORD3.xyz;
                                float3 _1516 = _1515 * _1509;
                                float3 _1559;
                                if (_967)
                                {
                                    float3 _1519 = _1512 - _1510;
                                    float3 _1520 = _1516 - _1510;
                                    float3 _1521 = cross(_1519, _1520);
                                    float _1522 = dot(_1521, _1521);
                                    float _1523 = dot(_1521, _1510);
                                    float3 _1527 = ((_1521 * _1523) / float3(_1522)) - _1510;
                                    float _1528 = dot(_1519, _1520);
                                    float _1530 = 1.0 / dot(_1519, _1519);
                                    float3 _1533 = _1520 - ((_1519 * _1528) * _1530);
                                    float _1536 = dot(_1533, _1527) / dot(_1533, _1533);
                                    float3 _1551 = float3(float2(0.125) + (float2((dot(_1519, _1527) * _1530) - ((_1528 * _1530) * _1536), _1536) * 0.75), _942);
                                    _1559 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1551.xy, uint(rint(_1551.z)), level(log(2048.0 * (abs(_1523) / powr(_1522, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1559 = float3(1.0);
                                }
                                float3 _1560 = fast::normalize(_1510);
                                float3 _1561 = fast::normalize(_1512);
                                float3 _1562 = fast::normalize(_1513 * _1509);
                                float3 _1563 = fast::normalize(_1516);
                                float _1564 = dot(_1560, _1561);
                                float _1565 = abs(_1564);
                                float _1573 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1565)) * _1565)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1565) * _1565));
                                float _1584 = dot(_1561, _1562);
                                float _1585 = abs(_1584);
                                float _1593 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1585)) * _1585)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1585) * _1585));
                                float _1605 = dot(_1562, _1563);
                                float _1606 = abs(_1605);
                                float _1614 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1606)) * _1606)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1606) * _1606));
                                float _1626 = dot(_1563, _1560);
                                float _1627 = abs(_1626);
                                float _1635 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1627)) * _1627)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1627) * _1627));
                                float3 _1646 = (((cross(_1560, _1561) * ((_1564 > 0.0) ? _1573 : ((0.5 * rsqrt(precise::max(1.0 - (_1564 * _1564), 1.0000000116860974230803549289703e-07))) - _1573))) + (cross(_1561, _1562) * ((_1584 > 0.0) ? _1593 : ((0.5 * rsqrt(precise::max(1.0 - (_1584 * _1584), 1.0000000116860974230803549289703e-07))) - _1593)))) + (cross(_1562, _1563) * ((_1605 > 0.0) ? _1614 : ((0.5 * rsqrt(precise::max(1.0 - (_1605 * _1605), 1.0000000116860974230803549289703e-07))) - _1614)))) + (cross(_1563, _1560) * ((_1626 > 0.0) ? _1635 : ((0.5 * rsqrt(precise::max(1.0 - (_1626 * _1626), 1.0000000116860974230803549289703e-07))) - _1635)));
                                float _1647 = length(_1646);
                                float _1648 = _1646.z;
                                float3x3 _1665 = _1508 * _1006;
                                float3 _1666 = _977 * _1665;
                                float3 _1667 = _1511 * _1665;
                                float3 _1669 = _1515 * _1665;
                                float3 _1712;
                                if (_967)
                                {
                                    float3 _1672 = _1667 - _1666;
                                    float3 _1673 = _1669 - _1666;
                                    float3 _1674 = cross(_1672, _1673);
                                    float _1675 = dot(_1674, _1674);
                                    float _1676 = dot(_1674, _1666);
                                    float3 _1680 = ((_1674 * _1676) / float3(_1675)) - _1666;
                                    float _1681 = dot(_1672, _1673);
                                    float _1683 = 1.0 / dot(_1672, _1672);
                                    float3 _1686 = _1673 - ((_1672 * _1681) * _1683);
                                    float _1689 = dot(_1686, _1680) / dot(_1686, _1686);
                                    float3 _1704 = float3(float2(0.125) + (float2((dot(_1672, _1680) * _1683) - ((_1681 * _1683) * _1689), _1689) * 0.75), _942);
                                    _1712 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1704.xy, uint(rint(_1704.z)), level(log(2048.0 * (abs(_1676) / powr(_1675, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1712 = float3(1.0);
                                }
                                float3 _1713 = fast::normalize(_1666);
                                float3 _1714 = fast::normalize(_1667);
                                float3 _1715 = fast::normalize(_1513 * _1665);
                                float3 _1716 = fast::normalize(_1669);
                                float _1717 = dot(_1713, _1714);
                                float _1718 = abs(_1717);
                                float _1726 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1718)) * _1718)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1718) * _1718));
                                float _1737 = dot(_1714, _1715);
                                float _1738 = abs(_1737);
                                float _1746 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1738)) * _1738)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1738) * _1738));
                                float _1758 = dot(_1715, _1716);
                                float _1759 = abs(_1758);
                                float _1767 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1759)) * _1759)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1759) * _1759));
                                float _1779 = dot(_1716, _1713);
                                float _1780 = abs(_1779);
                                float _1788 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1780)) * _1780)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1780) * _1780));
                                float3 _1799 = (((cross(_1713, _1714) * ((_1717 > 0.0) ? _1726 : ((0.5 * rsqrt(precise::max(1.0 - (_1717 * _1717), 1.0000000116860974230803549289703e-07))) - _1726))) + (cross(_1714, _1715) * ((_1737 > 0.0) ? _1746 : ((0.5 * rsqrt(precise::max(1.0 - (_1737 * _1737), 1.0000000116860974230803549289703e-07))) - _1746)))) + (cross(_1715, _1716) * ((_1758 > 0.0) ? _1767 : ((0.5 * rsqrt(precise::max(1.0 - (_1758 * _1758), 1.0000000116860974230803549289703e-07))) - _1767)))) + (cross(_1716, _1713) * ((_1779 > 0.0) ? _1788 : ((0.5 * rsqrt(precise::max(1.0 - (_1779 * _1779), 1.0000000116860974230803549289703e-07))) - _1788)));
                                float _1800 = length(_1799);
                                float _1801 = _1799.z;
                                _1818 = float3(_1647 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_979 ? (-_1648) : _1648) / _1647) * 0.5) + 0.5, _1647) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1559;
                                _1819 = float3(_1800 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_979 ? (-_1801) : _1801) / _1800) * 0.5) + 0.5, _1800) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1712;
                            }
                            else
                            {
                                float3 _1506;
                                float3 _1507;
                                if (_963 == 2u)
                                {
                                    float3 _1029;
                                    float3 _1031;
                                    float3 _1033;
                                    float3 _1268;
                                    do
                                    {
                                        float3x3 _1022 = float3x3(_1009, _1010, _295);
                                        float3 _1023 = _977 * _1022;
                                        float3 _1025 = (_953 - in.in_var_TEXCOORD3.xyz) * _1022;
                                        float3 _1027 = (_957 - in.in_var_TEXCOORD3.xyz) * _1022;
                                        _1029 = (_1023 + _1027) * 0.5;
                                        _1031 = (_1025 - _1027) * 0.5;
                                        _1033 = (_1025 - _1023) * 0.5;
                                        float3 _1034 = _1029 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1035 = _1031 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1036 = _1033 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1038 = dot(cross(_1035, _1036), _1034);
                                        bool _1039 = _1038 < 9.9999999747524270787835121154785e-07;
                                        if (_980 && _1039)
                                        {
                                            _1268 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_965 && _1039) && (_1038 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1268 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1049 = dot(_1035, _1035);
                                        float _1050 = dot(_1036, _1036);
                                        float _1051 = dot(_1035, _1036);
                                        float _1053 = _1049 * _1050;
                                        float _1106;
                                        float _1107;
                                        float3 _1108;
                                        float3 _1109;
                                        if ((abs(_1051) / sqrt(_1053)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1066 = _1049 + _1050;
                                            float _1071 = 2.0 * sqrt(((-_1051) * _1051) + _1053);
                                            float _1074 = 0.5 * sqrt(_1066 - _1071);
                                            float _1077 = 0.5 * sqrt(_1066 + _1071);
                                            float _1078 = _1074 + _1077;
                                            float _1079 = _1074 - _1077;
                                            float _1080 = _1078 * _1078;
                                            float _1081 = _1079 * _1079;
                                            float3 _1100;
                                            float3 _1101;
                                            if (_1049 > _1050)
                                            {
                                                float3 _1093 = _1035 * _1051;
                                                _1100 = _1093 + (_1036 * (_1081 - _1049));
                                                _1101 = _1093 + (_1036 * (_1080 - _1049));
                                            }
                                            else
                                            {
                                                float3 _1086 = _1036 * _1051;
                                                _1100 = _1086 + (_1035 * (_1081 - _1050));
                                                _1101 = _1086 + (_1035 * (_1080 - _1050));
                                            }
                                            _1106 = 1.0 / _1081;
                                            _1107 = 1.0 / _1080;
                                            _1108 = fast::normalize(_1100);
                                            _1109 = fast::normalize(_1101);
                                        }
                                        else
                                        {
                                            float _1060 = 1.0 / _1049;
                                            float _1061 = 1.0 / _1050;
                                            _1106 = _1061;
                                            _1107 = _1060;
                                            _1108 = _1036 * sqrt(_1061);
                                            _1109 = _1035 * sqrt(_1060);
                                        }
                                        float3 _1110 = cross(_1109, _1108);
                                        float3 _1116;
                                        if (dot(_1034, _1110) < 0.0)
                                        {
                                            _1116 = _1110 * (-1.0);
                                        }
                                        else
                                        {
                                            _1116 = _1110;
                                        }
                                        float _1117 = dot(_1116, _1034);
                                        float _1119 = dot(_1109, _1034) / _1117;
                                        float _1121 = dot(_1108, _1034) / _1117;
                                        float _1122 = _1117 * _1117;
                                        float _1123 = _1107 * _1122;
                                        float _1124 = _1106 * _1122;
                                        float _1125 = _1123 * _1124;
                                        float _1127 = 1.0 + (_1119 * _1119);
                                        float _1128 = _1121 * _1121;
                                        float4 _1138 = float4(_1125, ((_1125 * (_1127 + _1128)) - _1123) - _1124, (1.0 - (_1123 * _1127)) - (_1124 * (1.0 + _1128)), 1.0);
                                        float2 _1140 = _1138.yz * float2(0.3333333432674407958984375);
                                        float _1142 = _1140.y;
                                        float _1143 = _1140.x;
                                        float _1144 = -_1142;
                                        float _1146 = (_1144 * _1142) + _1143;
                                        float _1147 = -_1143;
                                        float _1149 = (_1147 * _1142) + _1125;
                                        float _1152 = dot(float2(_1142, _1147), float4(_1138.x, _1140.x, _1140.y, _1138.w).xy);
                                        float _1162 = sqrt(dot(float2(4.0 * _1146, -_1149), float3(_1146, _1149, _1152).zy));
                                        float _1165 = precise::atan2(_1162, -((((-2.0) * _1142) * _1146) + _1149)) * 0.3333333432674407958984375;
                                        float _1168 = 2.0 * sqrt(-_1146);
                                        float _1170 = _1168 * cos(_1165);
                                        float _1173 = _1168 * cos(_1165 + 2.0943334102630615234375);
                                        float _1178 = (((_1170 + _1173) > (2.0 * _1142)) ? _1170 : _1173) - _1142;
                                        float _1179 = -_1125;
                                        float _1181 = 2.0 * _1143;
                                        float _1187 = precise::atan2(_1125 * _1162, -((_1179 * _1149) + (_1181 * _1152))) * 0.3333333432674407958984375;
                                        float _1190 = 2.0 * sqrt(-_1152);
                                        float _1192 = _1190 * cos(_1187);
                                        float _1195 = _1190 * cos(_1187 + 2.0943334102630615234375);
                                        float _1199 = (((_1192 + _1195) < _1181) ? _1192 : _1195) + _1143;
                                        float _1202 = ((-_1178) * _1199) - _1179;
                                        float _1210 = _1179 / _1199;
                                        float _1211 = ((_1143 * _1202) - (_1142 * (_1178 * _1179))) / ((_1144 * _1202) + (_1143 * _1199));
                                        float3 _1212 = float3(_1210, _1211, _1178);
                                        float3 _1227;
                                        if ((_1210 < _1211) && (_1210 < _1178))
                                        {
                                            _1227 = _1212.yxz;
                                        }
                                        else
                                        {
                                            float3 _1225;
                                            if ((_1178 < _1210) && (_1178 < _1211))
                                            {
                                                _1225 = _1212.xzy;
                                            }
                                            else
                                            {
                                                _1225 = _1212;
                                            }
                                            _1227 = _1225;
                                        }
                                        float _1242 = -_1227.y;
                                        float _1244 = sqrt(_1242 / _1227.z);
                                        float _1246 = sqrt(_1242 / _1227.x);
                                        float _1254 = (_1244 * _1246) * rsqrt((1.0 + (_1244 * _1244)) * (1.0 + (_1246 * _1246)));
                                        _1268 = float3(_1254 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1123 * _1119) / (_1123 - _1227.y), (_1124 * _1121) / (_1124 - _1227.y), 1.0) * transpose(float3x3(_1109, _1108, _1116))).z * 0.5) + 0.5, _1254) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1505;
                                    do
                                    {
                                        float3 _1271 = _1029 * _1006;
                                        float3 _1272 = _1031 * _1006;
                                        float3 _1273 = _1033 * _1006;
                                        float _1275 = dot(cross(_1272, _1273), _1271);
                                        bool _1276 = _1275 < 9.9999999747524270787835121154785e-07;
                                        if (_980 && _1276)
                                        {
                                            _1505 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_965 && _1276) && (_1275 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1505 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1286 = dot(_1272, _1272);
                                        float _1287 = dot(_1273, _1273);
                                        float _1288 = dot(_1272, _1273);
                                        float _1290 = _1286 * _1287;
                                        float _1343;
                                        float _1344;
                                        float3 _1345;
                                        float3 _1346;
                                        if ((abs(_1288) / sqrt(_1290)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1303 = _1286 + _1287;
                                            float _1308 = 2.0 * sqrt(((-_1288) * _1288) + _1290);
                                            float _1311 = 0.5 * sqrt(_1303 - _1308);
                                            float _1314 = 0.5 * sqrt(_1303 + _1308);
                                            float _1315 = _1311 + _1314;
                                            float _1316 = _1311 - _1314;
                                            float _1317 = _1315 * _1315;
                                            float _1318 = _1316 * _1316;
                                            float3 _1337;
                                            float3 _1338;
                                            if (_1286 > _1287)
                                            {
                                                float3 _1330 = _1272 * _1288;
                                                _1337 = _1330 + (_1273 * (_1318 - _1286));
                                                _1338 = _1330 + (_1273 * (_1317 - _1286));
                                            }
                                            else
                                            {
                                                float3 _1323 = _1273 * _1288;
                                                _1337 = _1323 + (_1272 * (_1318 - _1287));
                                                _1338 = _1323 + (_1272 * (_1317 - _1287));
                                            }
                                            _1343 = 1.0 / _1318;
                                            _1344 = 1.0 / _1317;
                                            _1345 = fast::normalize(_1337);
                                            _1346 = fast::normalize(_1338);
                                        }
                                        else
                                        {
                                            float _1297 = 1.0 / _1286;
                                            float _1298 = 1.0 / _1287;
                                            _1343 = _1298;
                                            _1344 = _1297;
                                            _1345 = _1273 * sqrt(_1298);
                                            _1346 = _1272 * sqrt(_1297);
                                        }
                                        float3 _1347 = cross(_1346, _1345);
                                        float3 _1353;
                                        if (dot(_1271, _1347) < 0.0)
                                        {
                                            _1353 = _1347 * (-1.0);
                                        }
                                        else
                                        {
                                            _1353 = _1347;
                                        }
                                        float _1354 = dot(_1353, _1271);
                                        float _1356 = dot(_1346, _1271) / _1354;
                                        float _1358 = dot(_1345, _1271) / _1354;
                                        float _1359 = _1354 * _1354;
                                        float _1360 = _1344 * _1359;
                                        float _1361 = _1343 * _1359;
                                        float _1362 = _1360 * _1361;
                                        float _1364 = 1.0 + (_1356 * _1356);
                                        float _1365 = _1358 * _1358;
                                        float4 _1375 = float4(_1362, ((_1362 * (_1364 + _1365)) - _1360) - _1361, (1.0 - (_1360 * _1364)) - (_1361 * (1.0 + _1365)), 1.0);
                                        float2 _1377 = _1375.yz * float2(0.3333333432674407958984375);
                                        float _1379 = _1377.y;
                                        float _1380 = _1377.x;
                                        float _1381 = -_1379;
                                        float _1383 = (_1381 * _1379) + _1380;
                                        float _1384 = -_1380;
                                        float _1386 = (_1384 * _1379) + _1362;
                                        float _1389 = dot(float2(_1379, _1384), float4(_1375.x, _1377.x, _1377.y, _1375.w).xy);
                                        float _1399 = sqrt(dot(float2(4.0 * _1383, -_1386), float3(_1383, _1386, _1389).zy));
                                        float _1402 = precise::atan2(_1399, -((((-2.0) * _1379) * _1383) + _1386)) * 0.3333333432674407958984375;
                                        float _1405 = 2.0 * sqrt(-_1383);
                                        float _1407 = _1405 * cos(_1402);
                                        float _1410 = _1405 * cos(_1402 + 2.0943334102630615234375);
                                        float _1415 = (((_1407 + _1410) > (2.0 * _1379)) ? _1407 : _1410) - _1379;
                                        float _1416 = -_1362;
                                        float _1418 = 2.0 * _1380;
                                        float _1424 = precise::atan2(_1362 * _1399, -((_1416 * _1386) + (_1418 * _1389))) * 0.3333333432674407958984375;
                                        float _1427 = 2.0 * sqrt(-_1389);
                                        float _1429 = _1427 * cos(_1424);
                                        float _1432 = _1427 * cos(_1424 + 2.0943334102630615234375);
                                        float _1436 = (((_1429 + _1432) < _1418) ? _1429 : _1432) + _1380;
                                        float _1439 = ((-_1415) * _1436) - _1416;
                                        float _1447 = _1416 / _1436;
                                        float _1448 = ((_1380 * _1439) - (_1379 * (_1415 * _1416))) / ((_1381 * _1439) + (_1380 * _1436));
                                        float3 _1449 = float3(_1447, _1448, _1415);
                                        float3 _1464;
                                        if ((_1447 < _1448) && (_1447 < _1415))
                                        {
                                            _1464 = _1449.yxz;
                                        }
                                        else
                                        {
                                            float3 _1462;
                                            if ((_1415 < _1447) && (_1415 < _1448))
                                            {
                                                _1462 = _1449.xzy;
                                            }
                                            else
                                            {
                                                _1462 = _1449;
                                            }
                                            _1464 = _1462;
                                        }
                                        float _1479 = -_1464.y;
                                        float _1481 = sqrt(_1479 / _1464.z);
                                        float _1483 = sqrt(_1479 / _1464.x);
                                        float _1491 = (_1481 * _1483) * rsqrt((1.0 + (_1481 * _1481)) * (1.0 + (_1483 * _1483)));
                                        _1505 = float3(_1491 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1360 * _1356) / (_1360 - _1464.y), (_1361 * _1358) / (_1361 - _1464.y), 1.0) * transpose(float3x3(_1346, _1345, _1353))).z * 0.5) + 0.5, _1491) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1506 = _1268;
                                    _1507 = _1505;
                                }
                                else
                                {
                                    _1506 = float3(0.0);
                                    _1507 = float3(0.0);
                                }
                                _1818 = _1506;
                                _1819 = _1507;
                            }
                            _1828 = _1818;
                            _1829 = _1819 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _295), 0.0, 1.0)) * _999.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _999.y));
                            break;
                        } while(false);
                        _1830 = _1828;
                        _1831 = _1829;
                    }
                    else
                    {
                        float3 _892 = fast::normalize(_324 + _747);
                        float3 _895 = float3(_886);
                        float3 _896 = float3(fast::clamp(dot(_324, _892), 0.0, 1.0));
                        float3 _900 = _343 + (((_896 * 2.0) * _896) * _329);
                        float _901 = _900.x;
                        float3 _902 = float3(1.0) - _895;
                        float _903 = _902.x;
                        float3 _914;
                        _914.x = (_895 * ((mix(1.0, _901, (((_903 * _903) * _903) * _903) * _903) * mix(1.0, _901, _361)) * _342)).x;
                        float _916 = fast::clamp(dot(_295, _892), 0.0, 1.0);
                        float _920 = (((_916 * _370) - _916) * _916) + 1.0;
                        _1830 = _914;
                        _1831 = (mix(PER_MATERIAL.MatSpecColor.xyz, _399, float3(powr(1.0 - fast::clamp(dot(_747, _892), 0.0, 1.0), 5.0))) * ((_370 / (_920 * _920)) * (0.5 / ((_886 * _384) + (_336 * sqrt(((((-_886) * _370) + _886) * _886) + _370)))))) * _886;
                    }
                    _1837 = _656 + (_1831 * _879);
                    _1838 = _658 + (_879 * _1830.x);
                }
                else
                {
                    _1837 = _656;
                    _1838 = _658;
                }
                _657 = _1837;
                _659 = _1838;
            }
            else
            {
                _657 = _656;
                _659 = _658;
            }
            _654 = _653;
            _661 = _660;
            int _1841;
            uint _1843;
            uint _1844;
            int _1840 = _662;
            for (;;)
            {
                if (_661 < 8u)
                {
                    _1841 = int(spvFindLSB(_654 & uint((_1840 < 31) ? (~((1 << ((_1840 + 1) & 31)) - 1)) : 0)));
                    if (_1841 >= 0)
                    {
                        _663 = _1841;
                        break;
                    }
                    _1844 = _661 + 1u;
                    _1843 = Fwd_TileLightMask._m0[_1844 + _426];
                    _1840 = _1841;
                    _654 = _1843;
                    _661 = _1844;
                    continue;
                }
                else
                {
                    _663 = _1840;
                    break;
                }
            }
            _653 = _654;
            _656 = _657;
            _658 = _659;
            _660 = _661;
            _662 = _663;
            continue;
        }
        float3 _674 = ((_658 * ((_262 + (_262 * _282.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _656) + _214;
        float4 _675 = float4(_674.x, _674.y, _674.z, float4(0.0).w);
        _675.w = 1.0;
        float _715 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1867;
        if (abs(_715) > 0.00999999977648258209228515625)
        {
            _1867 = (exp(_715 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _715;
        }
        else
        {
            _1867 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1868 = length(in.in_var_TEXCOORD3.xyz);
        float _1878 = fast::clamp((_1868 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1888 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1867 * (_1868 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1878 * (2.0 - _1878)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1892 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_172, _172, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1917 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1892 * (2.0 - _1892)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1868 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_427, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1888).xyz, _675.xyz, float3(fast::clamp(_1888, 0.0, 1.0)));
        _1919 = float4(_1917.x, _1917.y, _1917.z, _675.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1919;
    return out;
}

