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
    char _m0_pad[464];
    float4 MatSpecColor;
    char _m1_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float2 _0BumpScale_1BackLightScale_2_3;
    float4 TintColor;
    float _0TintCloudiness_1_2_3;
    char _m5_pad[16];
    float4 _0_1_2_3BumpMapTile;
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

constant float3 _178 = {};

struct GlassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct GlassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment GlassPS_out GlassPS(GlassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> Fwd_SceneTarget [[texture(0)]], depth2d<float> Fwd_ShadowMap0 [[texture(1)]], depth2d<float> Fwd_ShadowPool [[texture(2)]], texture2d<float> LTCTex_2 [[texture(3)]], texture2d<float> tintTex [[texture(4)]], texture2d<float> Fwd_CloudShadowMap [[texture(5)]], depth2d<float> Fwd_ShadowMap1 [[texture(6)]], texture2d<float> normalsTex [[texture(7)]], texture2d<float> smoothnessTex [[texture(8)]], texture2d<float> Fwd_ShadowNoise [[texture(9)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(10)]], texture2d<float> LTCTex_1 [[texture(11)]], depth2d<float> Fwd_ShadowMap3 [[texture(12)]], texture2d<float> Fwd_SceneDepth [[texture(13)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(14)]], texture2d_array<float> Fwd_SpotTexArray [[texture(15)]], depth2d<float> Fwd_ShadowMap2 [[texture(16)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(17)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssPointWrap [[sampler(3)]], sampler ssMaterialBilinearClamp [[sampler(4)]], sampler ssFwdComparison [[sampler(5)]], sampler ssMaterialAnisoHigh [[sampler(6)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    GlassPS_out out = {};
    float2 _191 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
    float4 _199 = tintTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _200 = _199.xyz;
    float4 _204 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _206 = PER_MATERIAL.MatSpecColor.w * _204.x;
    float4 _222 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0_1_2_3BumpMapTile.w));
    float3 _223 = float3(_222.y, _222.x, _178.z);
    float2 _224 = _222.yx;
    _223.z = sqrt(fast::clamp(1.0 + dot(_224, -_224), 0.0, 1.0));
    float3 _232 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, (cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * (gl_FrontFacing ? 1.0 : (-1.0))) * _223);
    float3 _240 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _271 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _498;
    if (_271 != 0u)
    {
        float4 _281 = float4(_240, 1.0);
        float4 _283 = _281 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _289 = _283.xy / float2(_283.w);
        float _386;
        bool _387;
        do
        {
            float _294 = (_283.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _295 = _289.x;
            float _299 = _289.y;
            if (((((_295 >= 0.0) && (_295 <= 1.0)) && (_299 >= 0.0)) && (_299 <= 1.0)) && (_294 <= 1.0))
            {
                float _385;
                if (false || ((_271 & 16u) != 0u))
                {
                    _385 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _289.xy, _294, level(0.0));
                }
                else
                {
                    float2 _320 = Fwd_ShadowNoise.sample(ssPointWrap, ((_289 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)), level(0.0)).xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _322 = _320.y;
                    float4 _324 = float4(_320.x, -_322, _322, _320.x);
                    float _326;
                    _326 = 0.0;
                    for (int _329 = 0; float(_329) < 4.0; )
                    {
                        float4 _338 = _324.zwxy;
                        float4 _342 = _289.xyxy;
                        float4 _343 = _342 + ((_324 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_329].xxww) + (_338 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_329].yyzz));
                        float2 _356 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_343.xy, _294).xy, _294, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_343.zw, _294).xy, _294, level(0.0)));
                        int _357 = _329 + 1;
                        float4 _365 = _342 + ((_324 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_357].xxww) + (_338 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_357].yyzz));
                        float2 _378 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_365.xy, _294).xy, _294, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_365.zw, _294).xy, _294, level(0.0)));
                        _326 += dot(float4(_356.x, _356.y, _378.x, _378.y), float4(0.125));
                        _329 += 2;
                        continue;
                    }
                    _385 = powr(_326, 2.0);
                }
                _386 = _385;
                _387 = true;
                break;
            }
            _386 = 1.0;
            _387 = false;
            break;
        } while(false);
        float _497;
        if ((!_387) && ((_271 & 2u) != 0u))
        {
            float4 _395 = _281 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _422;
            bool _423;
            do
            {
                float2 _404 = _395.xy / float2(_395.w);
                float _405 = (_395.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _406 = _404.x;
                float _410 = _404.y;
                if (((((_406 >= 0.0) && (_406 <= 1.0)) && (_410 >= 0.0)) && (_410 <= 1.0)) && (_405 <= 1.0))
                {
                    _422 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _404.xy, _405, level(0.0));
                    _423 = true;
                    break;
                }
                _422 = 1.0;
                _423 = false;
                break;
            } while(false);
            float _496;
            if ((!_423) && ((_271 & 4u) != 0u))
            {
                float4 _431 = _281 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _458;
                bool _459;
                do
                {
                    float2 _440 = _431.xy / float2(_431.w);
                    float _441 = (_431.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _442 = _440.x;
                    float _446 = _440.y;
                    if (((((_442 >= 0.0) && (_442 <= 1.0)) && (_446 >= 0.0)) && (_446 <= 1.0)) && (_441 <= 1.0))
                    {
                        _458 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _440.xy, _441, level(0.0));
                        _459 = true;
                        break;
                    }
                    _458 = 1.0;
                    _459 = false;
                    break;
                } while(false);
                float _495;
                if ((!_459) && ((_271 & 8u) != 0u))
                {
                    float4 _467 = _281 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _494;
                    do
                    {
                        float2 _476 = _467.xy / float2(_467.w);
                        float _477 = (_467.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _478 = _476.x;
                        float _482 = _476.y;
                        if (((((_478 >= 0.0) && (_478 <= 1.0)) && (_482 >= 0.0)) && (_482 <= 1.0)) && (_477 <= 1.0))
                        {
                            _494 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _476.xy, _477, level(0.0));
                            break;
                        }
                        _494 = 1.0;
                        break;
                    } while(false);
                    _495 = _494;
                }
                else
                {
                    _495 = _458;
                }
                _496 = _495;
            }
            else
            {
                _496 = _422;
            }
            _497 = _496;
        }
        else
        {
            _497 = _386;
        }
        _498 = _497;
    }
    else
    {
        _498 = 1.0;
    }
    float _533;
    if (true && ((_271 & 32u) != 0u))
    {
        float _527 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_240.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_240.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _533 = _498 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _527) : _527);
    }
    else
    {
        _533 = _498;
    }
    float _541 = dot(_232, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _550 = fast::clamp((PER_MATERIAL._0BumpScale_1BackLightScale_2_3.y * 2.0) - 1.0, 0.0, 1.0);
    float _553 = fast::clamp(_541, 0.0, 1.0);
    float3 _555 = ((CBPerViewGlobal.CV_SunColor.xyz * _533) * _553) * ((fast::clamp(0.1500000059604644775390625 - _541, 0.0, 1.0) * _550) + fast::clamp(_541 + 0.1500000059604644775390625, 0.0, 1.0));
    float3 _556 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _557 = -_556;
    float _558 = 1.0 - _206;
    float _559 = _558 * _558;
    float _560 = precise::max(_559, 0.001000000047497451305389404296875);
    float _561 = _560 * _560;
    float3 _563 = fast::normalize(_557 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _565 = fast::clamp(dot(_232, _563), 0.0, 1.0);
    float _569 = (((_565 * _561) - _565) * _565) + 1.0;
    float _572 = dot(_232, _557);
    float _573 = abs(_572);
    float _574 = _573 + 9.9999997473787516355514526367188e-06;
    float _580 = sqrt((((((-9.9999997473787516355514526367188e-06) - _573) * _561) + _574) * _574) + _561);
    float3 _595 = float3(fast::clamp(dot(_200, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    uint2 _611 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _613 = _611.x;
    uint _624 = ((uint(_191.y * float(_611.y)) * _613) + uint(_191.x * float(_613))) * 8u;
    float _626 = 6.0 - (_206 * 6.0);
    float4 _632 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(fast::clamp(dot(_557, _232), 0.0, 1.0), _206), level(0.0));
    float3 _635 = mix(_632.xxx, _632.yyy, _200);
    float3 _639;
    float3 _642;
    _639 = (mix(_200, _595, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _563), 0.0, 1.0), 5.0))) * ((_561 / (_569 * _569)) * (0.5 / ((_553 * _580) + (_574 * sqrt(((((-_553) * _561) + _553) * _553) + _561)))))) * _555;
    _642 = _555;
    float3 _640;
    float3 _643;
    float _645;
    int _647;
    uint _649;
    uint _651;
    int _654;
    float _644 = 0.0;
    int _646 = -1;
    uint _648 = Fwd_TileLightMask._m0[_624];
    uint _650 = 0u;
    for (;;)
    {
        _654 = _646;
        _649 = _648;
        _651 = _650;
        int _655;
        uint _657;
        uint _658;
        for (;;)
        {
            if (_651 < 8u)
            {
                _655 = int(spvFindLSB(_649 & uint((_654 < 31) ? (~((1 << ((_654 + 1) & 31)) - 1)) : 0)));
                if (_655 >= 0)
                {
                    _647 = _655;
                    break;
                }
                _658 = _651 + 1u;
                _657 = Fwd_TileLightMask._m0[_658 + _624];
                _654 = _655;
                _649 = _657;
                _651 = _658;
                continue;
            }
            else
            {
                _647 = _654;
                break;
            }
        }
        uint _679 = uint(_647) + (_651 * 32u);
        int _682 = int(Fwd_TiledLightsShadeInfo._m0[_679].lightType);
        if ((_647 < 0) || (_682 > 4))
        {
            break;
        }
        if (((_682 == 1) && (_644 < 1.0)) && true)
        {
            float3 _697 = Fwd_TiledLightsShadeInfo._m0[_679].posRad.xyz - _240;
            float _701 = dot(Fwd_TiledLightsShadeInfo._m0[_679].projectorMatrix[0u].xyz, _697);
            float _705 = dot(Fwd_TiledLightsShadeInfo._m0[_679].projectorMatrix[1u].xyz, _697);
            float _709 = dot(Fwd_TiledLightsShadeInfo._m0[_679].projectorMatrix[2u].xyz, _697);
            float3 _710 = float3(_701, _705, _709);
            float3 _821;
            float3 _822;
            float _823;
            if (((abs(_701) < 1.0) && (abs(_705) < 1.0)) && (abs(_709) < 1.0))
            {
                float3 _721 = _710 * _710;
                float3 _722 = _721.yzx;
                float3 _723 = _721.zxy;
                float3 _736 = (_710 * sqrt((float3(1.0) - ((_722 + _723) * 0.5)) + ((_722 * _723) * 0.3333333432674407958984375))) * 1.0;
                float _742 = fast::clamp(fast::clamp(1.0 + dot(_736, -_736), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_679].attenuationParams)[1], 0.0, 1.0);
                float _758 = (1.0 - _644) * (((_742 * _742) * (3.0 - (2.0 * _742))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_679].attenuationParams)[0]);
                float _760 = float(Fwd_TiledLightsShadeInfo._m0[_679].resIndex & 65535u);
                float4 _764 = float4(_232, _760);
                float3 _774 = Fwd_TiledLightsShadeInfo._m0[_679].color.xyz * _758;
                float3 _785 = fast::normalize(reflect(_556, _232));
                float3 _791 = select((_697 + Fwd_TiledLightsShadeInfo._m0[_679].shadowMatrix[0u].xyz) / _785, (_697 + Fwd_TiledLightsShadeInfo._m0[_679].shadowMatrix[1u].xyz) / _785, _785 > float3(0.0));
                float4 _804 = float4((-_697) + (_785 * precise::min(precise::min(_791.x, _791.y), _791.z)), _760);
                float4 _808 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _804.xyz, uint(rint(_804.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_679].resIndex >> 24u) & 255u), _626)));
                _821 = _639 + ((((float3(_808.xyz) * _635).xyz * _774) * 1.0) * Fwd_TiledLightsShadeInfo._m0[_679].color.w);
                _822 = _642 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _764.xyz, uint(rint(_764.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_679].resIndex >> 16u) & 255u))).xyz).xyz * _774) * 1.0);
                _823 = _644 + _758;
            }
            else
            {
                _821 = _639;
                _822 = _642;
                _823 = _644;
            }
            _640 = _821;
            _643 = _822;
            _645 = _823;
        }
        else
        {
            _640 = _639;
            _643 = _642;
            _645 = _644;
        }
        _639 = _640;
        _642 = _643;
        _644 = _645;
        _646 = _647;
        _648 = _649;
        _650 = _651;
        continue;
    }
    float3 _827;
    float3 _829;
    _827 = _639;
    _829 = _642;
    uint _825;
    float3 _828;
    float3 _830;
    uint _832;
    int _834;
    uint _824 = _649;
    uint _831 = _651;
    int _833 = _647;
    for (;;)
    {
        if (_833 < 0)
        {
            break;
        }
        uint _933 = uint(_833) + (_831 * 32u);
        int _936 = int(Fwd_TiledLightsShadeInfo._m0[_933].lightType);
        float3 _940 = Fwd_TiledLightsShadeInfo._m0[_933].posRad.xyz - _240;
        float _943 = length(_940);
        if ((true && (_936 > 4)) && (_943 < Fwd_TiledLightsShadeInfo._m0[_933].posRad.w))
        {
            float3 _949 = fast::normalize(_940);
            float _958 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_933].posRad.w - _943) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_933].posRad.w), 0.0, 1.0);
            float _962 = 1.0 + (precise::max(_943 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_933].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_933].attenuationParams)[0]);
            float _965 = (_958 * _958) / (_962 * _962);
            float3 _966 = Fwd_TiledLightsShadeInfo._m0[_933].color.xyz * _965;
            float3 _1063;
            bool _1064;
            bool _1065;
            if (_936 == 6)
            {
                float3 _1060;
                bool _1061;
                bool _1062;
                if (_965 > 0.0)
                {
                    float4 _1024 = float4(_240, 1.0) * Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix;
                    float _1025 = _1024.w;
                    float2 _1028 = _1024.xy / float2(_1025);
                    float _1030 = _1028.x;
                    float _1031 = _1028.y;
                    bool _1037 = ((_1025 < 0.0) || (precise::min(_1030, _1031) < 0.0)) || (precise::max(_1030, _1031) > 1.0);
                    float3 _1054;
                    if (_1037)
                    {
                        _1054 = _966;
                    }
                    else
                    {
                        float3 _1048 = float3(_1030, _1031, float(Fwd_TiledLightsShadeInfo._m0[_933].resIndex & 65535u));
                        _1054 = _966 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _1048.xy, uint(rint(_1048.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_933].resIndex >> 16u) & 255u))).xxx;
                    }
                    _1060 = _1054;
                    _1061 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_933].shadowParams)[0] > 0.0) ? true : false;
                    _1062 = _1037 ? true : false;
                }
                else
                {
                    _1060 = _966;
                    _1061 = false;
                    _1062 = false;
                }
                _1063 = _1060;
                _1064 = _1061;
                _1065 = _1062;
            }
            else
            {
                bool _971 = _936 == 7;
                bool _1013;
                if (_971)
                {
                    float3 _974 = abs(_940);
                    float _975 = _974.x;
                    float _976 = _974.y;
                    float _978 = _974.z;
                    _1013 = Fwd_TiledLightsShadeInfo._m0[_933].resIndex != uint((((int(_975 > _976) * int(_975 > _978)) * int(_940.x == _975)) + ((int(_975 <= _976) * int(_976 > _978)) * (2 + int(_940.y == _976)))) + ((int(_975 <= _978) * int(_976 <= _978)) * (4 + int(_940.z == _978))));
                }
                else
                {
                    _1013 = false;
                }
                _1063 = _966;
                _1064 = _971 ? true : false;
                _1065 = _1013;
            }
            float3 _2031;
            float3 _2032;
            if (!_1065)
            {
                float _1090;
                if (_1064)
                {
                    float4 _1077 = float4(_240, 1.0) * Fwd_TiledLightsShadeInfo._m0[_933].shadowMatrix;
                    _1090 = Fwd_ShadowPool.sample_compare(ssFwdComparison, (_1077.xy / float2(_1077.w)).xy, _1077.z - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_933].shadowParams)[1], level(0.0));
                }
                else
                {
                    _1090 = 1.0;
                }
                float _1097 = dot(_232, _949);
                float _1104 = fast::clamp(_1097, 0.0, 1.0);
                float3 _2027;
                float3 _2028;
                if (_936 == 8)
                {
                    float _1140 = float(Fwd_TiledLightsShadeInfo._m0[_933].resIndex & 65535u);
                    float3 _2025;
                    float3 _2026;
                    do
                    {
                        float3 _1147 = float3(Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[0].z);
                        float3 _1151 = float3(Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[1].z);
                        float3 _1155 = float3(Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[2].z);
                        float3 _1159 = float3(Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[3].z);
                        uint _1161 = uint(Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[0].w);
                        bool _1163 = Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[1].w != 0.0;
                        bool _1165 = Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[2].w != 0.0;
                        float3 _1175 = _1147 - in.in_var_TEXCOORD3.xyz;
                        bool _1177 = dot(_1175, cross(_1151 - _1147, _1159 - _1147)) < 0.0;
                        bool _1178 = !_1163;
                        if (_1177 && _1178)
                        {
                            _2025 = float3(0.0);
                            _2026 = float3(0.0);
                            break;
                        }
                        float _1183 = fast::clamp(_572, 0.0, 1.0);
                        float2 _1188 = (float2(precise::max(_559, 0.0199999995529651641845703125), sqrt(1.0 - _1183)) * 0.984375) + float2(0.0078125);
                        float4 _1192 = LTCTex_1.sample(SampStateTrilinearClamp, _1188, level(0.0));
                        float4 _1196 = LTCTex_2.sample(SampStateTrilinearClamp, _1188, level(0.0));
                        float3x3 _1203 = float3x3(float3(_1192.x, 0.0, _1192.z), float3(0.0, 1.0, 0.0), float3(_1192.y, 0.0, _1192.w));
                        float3 _1206 = fast::normalize(_557 - (_232 * _1183));
                        float3 _1207 = cross(_232, _1206);
                        float3 _2015;
                        float3 _2016;
                        if (_1161 == 1u)
                        {
                            float3x3 _1705 = float3x3(_1206, _1207, _232);
                            float3x3 _1706 = _1705 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1707 = _1175 * _1706;
                            float3 _1708 = _1151 - in.in_var_TEXCOORD3.xyz;
                            float3 _1709 = _1708 * _1706;
                            float3 _1710 = _1155 - in.in_var_TEXCOORD3.xyz;
                            float3 _1712 = _1159 - in.in_var_TEXCOORD3.xyz;
                            float3 _1713 = _1712 * _1706;
                            float3 _1756;
                            if (_1165)
                            {
                                float3 _1716 = _1709 - _1707;
                                float3 _1717 = _1713 - _1707;
                                float3 _1718 = cross(_1716, _1717);
                                float _1719 = dot(_1718, _1718);
                                float _1720 = dot(_1718, _1707);
                                float3 _1724 = ((_1718 * _1720) / float3(_1719)) - _1707;
                                float _1725 = dot(_1716, _1717);
                                float _1727 = 1.0 / dot(_1716, _1716);
                                float3 _1730 = _1717 - ((_1716 * _1725) * _1727);
                                float _1733 = dot(_1730, _1724) / dot(_1730, _1730);
                                float3 _1748 = float3(float2(0.125) + (float2((dot(_1716, _1724) * _1727) - ((_1725 * _1727) * _1733), _1733) * 0.75), _1140);
                                _1756 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1748.xy, uint(rint(_1748.z)), level(log(2048.0 * (abs(_1720) / powr(_1719, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1756 = float3(1.0);
                            }
                            float3 _1757 = fast::normalize(_1707);
                            float3 _1758 = fast::normalize(_1709);
                            float3 _1759 = fast::normalize(_1710 * _1706);
                            float3 _1760 = fast::normalize(_1713);
                            float _1761 = dot(_1757, _1758);
                            float _1762 = abs(_1761);
                            float _1770 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1762)) * _1762)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1762) * _1762));
                            float _1781 = dot(_1758, _1759);
                            float _1782 = abs(_1781);
                            float _1790 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1782)) * _1782)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1782) * _1782));
                            float _1802 = dot(_1759, _1760);
                            float _1803 = abs(_1802);
                            float _1811 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1803)) * _1803)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1803) * _1803));
                            float _1823 = dot(_1760, _1757);
                            float _1824 = abs(_1823);
                            float _1832 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1824)) * _1824)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1824) * _1824));
                            float3 _1843 = (((cross(_1757, _1758) * ((_1761 > 0.0) ? _1770 : ((0.5 * rsqrt(precise::max(1.0 - (_1761 * _1761), 1.0000000116860974230803549289703e-07))) - _1770))) + (cross(_1758, _1759) * ((_1781 > 0.0) ? _1790 : ((0.5 * rsqrt(precise::max(1.0 - (_1781 * _1781), 1.0000000116860974230803549289703e-07))) - _1790)))) + (cross(_1759, _1760) * ((_1802 > 0.0) ? _1811 : ((0.5 * rsqrt(precise::max(1.0 - (_1802 * _1802), 1.0000000116860974230803549289703e-07))) - _1811)))) + (cross(_1760, _1757) * ((_1823 > 0.0) ? _1832 : ((0.5 * rsqrt(precise::max(1.0 - (_1823 * _1823), 1.0000000116860974230803549289703e-07))) - _1832)));
                            float _1844 = length(_1843);
                            float _1845 = _1843.z;
                            float3x3 _1862 = _1705 * _1203;
                            float3 _1863 = _1175 * _1862;
                            float3 _1864 = _1708 * _1862;
                            float3 _1866 = _1712 * _1862;
                            float3 _1909;
                            if (_1165)
                            {
                                float3 _1869 = _1864 - _1863;
                                float3 _1870 = _1866 - _1863;
                                float3 _1871 = cross(_1869, _1870);
                                float _1872 = dot(_1871, _1871);
                                float _1873 = dot(_1871, _1863);
                                float3 _1877 = ((_1871 * _1873) / float3(_1872)) - _1863;
                                float _1878 = dot(_1869, _1870);
                                float _1880 = 1.0 / dot(_1869, _1869);
                                float3 _1883 = _1870 - ((_1869 * _1878) * _1880);
                                float _1886 = dot(_1883, _1877) / dot(_1883, _1883);
                                float3 _1901 = float3(float2(0.125) + (float2((dot(_1869, _1877) * _1880) - ((_1878 * _1880) * _1886), _1886) * 0.75), _1140);
                                _1909 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1901.xy, uint(rint(_1901.z)), level(log(2048.0 * (abs(_1873) / powr(_1872, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1909 = float3(1.0);
                            }
                            float3 _1910 = fast::normalize(_1863);
                            float3 _1911 = fast::normalize(_1864);
                            float3 _1912 = fast::normalize(_1710 * _1862);
                            float3 _1913 = fast::normalize(_1866);
                            float _1914 = dot(_1910, _1911);
                            float _1915 = abs(_1914);
                            float _1923 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1915)) * _1915)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1915) * _1915));
                            float _1934 = dot(_1911, _1912);
                            float _1935 = abs(_1934);
                            float _1943 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1935)) * _1935)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1935) * _1935));
                            float _1955 = dot(_1912, _1913);
                            float _1956 = abs(_1955);
                            float _1964 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1956)) * _1956)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1956) * _1956));
                            float _1976 = dot(_1913, _1910);
                            float _1977 = abs(_1976);
                            float _1985 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1977)) * _1977)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1977) * _1977));
                            float3 _1996 = (((cross(_1910, _1911) * ((_1914 > 0.0) ? _1923 : ((0.5 * rsqrt(precise::max(1.0 - (_1914 * _1914), 1.0000000116860974230803549289703e-07))) - _1923))) + (cross(_1911, _1912) * ((_1934 > 0.0) ? _1943 : ((0.5 * rsqrt(precise::max(1.0 - (_1934 * _1934), 1.0000000116860974230803549289703e-07))) - _1943)))) + (cross(_1912, _1913) * ((_1955 > 0.0) ? _1964 : ((0.5 * rsqrt(precise::max(1.0 - (_1955 * _1955), 1.0000000116860974230803549289703e-07))) - _1964)))) + (cross(_1913, _1910) * ((_1976 > 0.0) ? _1985 : ((0.5 * rsqrt(precise::max(1.0 - (_1976 * _1976), 1.0000000116860974230803549289703e-07))) - _1985)));
                            float _1997 = length(_1996);
                            float _1998 = _1996.z;
                            _2015 = float3(_1844 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1177 ? (-_1845) : _1845) / _1844) * 0.5) + 0.5, _1844) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1756;
                            _2016 = float3(_1997 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1177 ? (-_1998) : _1998) / _1997) * 0.5) + 0.5, _1997) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1909;
                        }
                        else
                        {
                            float3 _1703;
                            float3 _1704;
                            if (_1161 == 2u)
                            {
                                float3 _1226;
                                float3 _1228;
                                float3 _1230;
                                float3 _1465;
                                do
                                {
                                    float3x3 _1219 = float3x3(_1206, _1207, _232);
                                    float3 _1220 = _1175 * _1219;
                                    float3 _1222 = (_1151 - in.in_var_TEXCOORD3.xyz) * _1219;
                                    float3 _1224 = (_1155 - in.in_var_TEXCOORD3.xyz) * _1219;
                                    _1226 = (_1220 + _1224) * 0.5;
                                    _1228 = (_1222 - _1224) * 0.5;
                                    _1230 = (_1222 - _1220) * 0.5;
                                    float3 _1231 = _1226 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1232 = _1228 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1233 = _1230 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _1235 = dot(cross(_1232, _1233), _1231);
                                    bool _1236 = _1235 < 9.9999999747524270787835121154785e-07;
                                    if (_1178 && _1236)
                                    {
                                        _1465 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1163 && _1236) && (_1235 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1465 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1246 = dot(_1232, _1232);
                                    float _1247 = dot(_1233, _1233);
                                    float _1248 = dot(_1232, _1233);
                                    float _1250 = _1246 * _1247;
                                    float _1303;
                                    float _1304;
                                    float3 _1305;
                                    float3 _1306;
                                    if ((abs(_1248) / sqrt(_1250)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1263 = _1246 + _1247;
                                        float _1268 = 2.0 * sqrt(((-_1248) * _1248) + _1250);
                                        float _1271 = 0.5 * sqrt(_1263 - _1268);
                                        float _1274 = 0.5 * sqrt(_1263 + _1268);
                                        float _1275 = _1271 + _1274;
                                        float _1276 = _1271 - _1274;
                                        float _1277 = _1275 * _1275;
                                        float _1278 = _1276 * _1276;
                                        float3 _1297;
                                        float3 _1298;
                                        if (_1246 > _1247)
                                        {
                                            float3 _1290 = _1232 * _1248;
                                            _1297 = _1290 + (_1233 * (_1278 - _1246));
                                            _1298 = _1290 + (_1233 * (_1277 - _1246));
                                        }
                                        else
                                        {
                                            float3 _1283 = _1233 * _1248;
                                            _1297 = _1283 + (_1232 * (_1278 - _1247));
                                            _1298 = _1283 + (_1232 * (_1277 - _1247));
                                        }
                                        _1303 = 1.0 / _1278;
                                        _1304 = 1.0 / _1277;
                                        _1305 = fast::normalize(_1297);
                                        _1306 = fast::normalize(_1298);
                                    }
                                    else
                                    {
                                        float _1257 = 1.0 / _1246;
                                        float _1258 = 1.0 / _1247;
                                        _1303 = _1258;
                                        _1304 = _1257;
                                        _1305 = _1233 * sqrt(_1258);
                                        _1306 = _1232 * sqrt(_1257);
                                    }
                                    float3 _1307 = cross(_1306, _1305);
                                    float3 _1313;
                                    if (dot(_1231, _1307) < 0.0)
                                    {
                                        _1313 = _1307 * (-1.0);
                                    }
                                    else
                                    {
                                        _1313 = _1307;
                                    }
                                    float _1314 = dot(_1313, _1231);
                                    float _1316 = dot(_1306, _1231) / _1314;
                                    float _1318 = dot(_1305, _1231) / _1314;
                                    float _1319 = _1314 * _1314;
                                    float _1320 = _1304 * _1319;
                                    float _1321 = _1303 * _1319;
                                    float _1322 = _1320 * _1321;
                                    float _1324 = 1.0 + (_1316 * _1316);
                                    float _1325 = _1318 * _1318;
                                    float4 _1335 = float4(_1322, ((_1322 * (_1324 + _1325)) - _1320) - _1321, (1.0 - (_1320 * _1324)) - (_1321 * (1.0 + _1325)), 1.0);
                                    float2 _1337 = _1335.yz * float2(0.3333333432674407958984375);
                                    float _1339 = _1337.y;
                                    float _1340 = _1337.x;
                                    float _1341 = -_1339;
                                    float _1343 = (_1341 * _1339) + _1340;
                                    float _1344 = -_1340;
                                    float _1346 = (_1344 * _1339) + _1322;
                                    float _1349 = dot(float2(_1339, _1344), float4(_1335.x, _1337.x, _1337.y, _1335.w).xy);
                                    float _1359 = sqrt(dot(float2(4.0 * _1343, -_1346), float3(_1343, _1346, _1349).zy));
                                    float _1362 = precise::atan2(_1359, -((((-2.0) * _1339) * _1343) + _1346)) * 0.3333333432674407958984375;
                                    float _1365 = 2.0 * sqrt(-_1343);
                                    float _1367 = _1365 * cos(_1362);
                                    float _1370 = _1365 * cos(_1362 + 2.0943334102630615234375);
                                    float _1375 = (((_1367 + _1370) > (2.0 * _1339)) ? _1367 : _1370) - _1339;
                                    float _1376 = -_1322;
                                    float _1378 = 2.0 * _1340;
                                    float _1384 = precise::atan2(_1322 * _1359, -((_1376 * _1346) + (_1378 * _1349))) * 0.3333333432674407958984375;
                                    float _1387 = 2.0 * sqrt(-_1349);
                                    float _1389 = _1387 * cos(_1384);
                                    float _1392 = _1387 * cos(_1384 + 2.0943334102630615234375);
                                    float _1396 = (((_1389 + _1392) < _1378) ? _1389 : _1392) + _1340;
                                    float _1399 = ((-_1375) * _1396) - _1376;
                                    float _1407 = _1376 / _1396;
                                    float _1408 = ((_1340 * _1399) - (_1339 * (_1375 * _1376))) / ((_1341 * _1399) + (_1340 * _1396));
                                    float3 _1409 = float3(_1407, _1408, _1375);
                                    float3 _1424;
                                    if ((_1407 < _1408) && (_1407 < _1375))
                                    {
                                        _1424 = _1409.yxz;
                                    }
                                    else
                                    {
                                        float3 _1422;
                                        if ((_1375 < _1407) && (_1375 < _1408))
                                        {
                                            _1422 = _1409.xzy;
                                        }
                                        else
                                        {
                                            _1422 = _1409;
                                        }
                                        _1424 = _1422;
                                    }
                                    float _1439 = -_1424.y;
                                    float _1441 = sqrt(_1439 / _1424.z);
                                    float _1443 = sqrt(_1439 / _1424.x);
                                    float _1451 = (_1441 * _1443) * rsqrt((1.0 + (_1441 * _1441)) * (1.0 + (_1443 * _1443)));
                                    _1465 = float3(_1451 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1320 * _1316) / (_1320 - _1424.y), (_1321 * _1318) / (_1321 - _1424.y), 1.0) * transpose(float3x3(_1306, _1305, _1313))).z * 0.5) + 0.5, _1451) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1702;
                                do
                                {
                                    float3 _1468 = _1226 * _1203;
                                    float3 _1469 = _1228 * _1203;
                                    float3 _1470 = _1230 * _1203;
                                    float _1472 = dot(cross(_1469, _1470), _1468);
                                    bool _1473 = _1472 < 9.9999999747524270787835121154785e-07;
                                    if (_1178 && _1473)
                                    {
                                        _1702 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1163 && _1473) && (_1472 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1702 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1483 = dot(_1469, _1469);
                                    float _1484 = dot(_1470, _1470);
                                    float _1485 = dot(_1469, _1470);
                                    float _1487 = _1483 * _1484;
                                    float _1540;
                                    float _1541;
                                    float3 _1542;
                                    float3 _1543;
                                    if ((abs(_1485) / sqrt(_1487)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1500 = _1483 + _1484;
                                        float _1505 = 2.0 * sqrt(((-_1485) * _1485) + _1487);
                                        float _1508 = 0.5 * sqrt(_1500 - _1505);
                                        float _1511 = 0.5 * sqrt(_1500 + _1505);
                                        float _1512 = _1508 + _1511;
                                        float _1513 = _1508 - _1511;
                                        float _1514 = _1512 * _1512;
                                        float _1515 = _1513 * _1513;
                                        float3 _1534;
                                        float3 _1535;
                                        if (_1483 > _1484)
                                        {
                                            float3 _1527 = _1469 * _1485;
                                            _1534 = _1527 + (_1470 * (_1515 - _1483));
                                            _1535 = _1527 + (_1470 * (_1514 - _1483));
                                        }
                                        else
                                        {
                                            float3 _1520 = _1470 * _1485;
                                            _1534 = _1520 + (_1469 * (_1515 - _1484));
                                            _1535 = _1520 + (_1469 * (_1514 - _1484));
                                        }
                                        _1540 = 1.0 / _1515;
                                        _1541 = 1.0 / _1514;
                                        _1542 = fast::normalize(_1534);
                                        _1543 = fast::normalize(_1535);
                                    }
                                    else
                                    {
                                        float _1494 = 1.0 / _1483;
                                        float _1495 = 1.0 / _1484;
                                        _1540 = _1495;
                                        _1541 = _1494;
                                        _1542 = _1470 * sqrt(_1495);
                                        _1543 = _1469 * sqrt(_1494);
                                    }
                                    float3 _1544 = cross(_1543, _1542);
                                    float3 _1550;
                                    if (dot(_1468, _1544) < 0.0)
                                    {
                                        _1550 = _1544 * (-1.0);
                                    }
                                    else
                                    {
                                        _1550 = _1544;
                                    }
                                    float _1551 = dot(_1550, _1468);
                                    float _1553 = dot(_1543, _1468) / _1551;
                                    float _1555 = dot(_1542, _1468) / _1551;
                                    float _1556 = _1551 * _1551;
                                    float _1557 = _1541 * _1556;
                                    float _1558 = _1540 * _1556;
                                    float _1559 = _1557 * _1558;
                                    float _1561 = 1.0 + (_1553 * _1553);
                                    float _1562 = _1555 * _1555;
                                    float4 _1572 = float4(_1559, ((_1559 * (_1561 + _1562)) - _1557) - _1558, (1.0 - (_1557 * _1561)) - (_1558 * (1.0 + _1562)), 1.0);
                                    float2 _1574 = _1572.yz * float2(0.3333333432674407958984375);
                                    float _1576 = _1574.y;
                                    float _1577 = _1574.x;
                                    float _1578 = -_1576;
                                    float _1580 = (_1578 * _1576) + _1577;
                                    float _1581 = -_1577;
                                    float _1583 = (_1581 * _1576) + _1559;
                                    float _1586 = dot(float2(_1576, _1581), float4(_1572.x, _1574.x, _1574.y, _1572.w).xy);
                                    float _1596 = sqrt(dot(float2(4.0 * _1580, -_1583), float3(_1580, _1583, _1586).zy));
                                    float _1599 = precise::atan2(_1596, -((((-2.0) * _1576) * _1580) + _1583)) * 0.3333333432674407958984375;
                                    float _1602 = 2.0 * sqrt(-_1580);
                                    float _1604 = _1602 * cos(_1599);
                                    float _1607 = _1602 * cos(_1599 + 2.0943334102630615234375);
                                    float _1612 = (((_1604 + _1607) > (2.0 * _1576)) ? _1604 : _1607) - _1576;
                                    float _1613 = -_1559;
                                    float _1615 = 2.0 * _1577;
                                    float _1621 = precise::atan2(_1559 * _1596, -((_1613 * _1583) + (_1615 * _1586))) * 0.3333333432674407958984375;
                                    float _1624 = 2.0 * sqrt(-_1586);
                                    float _1626 = _1624 * cos(_1621);
                                    float _1629 = _1624 * cos(_1621 + 2.0943334102630615234375);
                                    float _1633 = (((_1626 + _1629) < _1615) ? _1626 : _1629) + _1577;
                                    float _1636 = ((-_1612) * _1633) - _1613;
                                    float _1644 = _1613 / _1633;
                                    float _1645 = ((_1577 * _1636) - (_1576 * (_1612 * _1613))) / ((_1578 * _1636) + (_1577 * _1633));
                                    float3 _1646 = float3(_1644, _1645, _1612);
                                    float3 _1661;
                                    if ((_1644 < _1645) && (_1644 < _1612))
                                    {
                                        _1661 = _1646.yxz;
                                    }
                                    else
                                    {
                                        float3 _1659;
                                        if ((_1612 < _1644) && (_1612 < _1645))
                                        {
                                            _1659 = _1646.xzy;
                                        }
                                        else
                                        {
                                            _1659 = _1646;
                                        }
                                        _1661 = _1659;
                                    }
                                    float _1676 = -_1661.y;
                                    float _1678 = sqrt(_1676 / _1661.z);
                                    float _1680 = sqrt(_1676 / _1661.x);
                                    float _1688 = (_1678 * _1680) * rsqrt((1.0 + (_1678 * _1678)) * (1.0 + (_1680 * _1680)));
                                    _1702 = float3(_1688 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1557 * _1553) / (_1557 - _1661.y), (_1558 * _1555) / (_1558 - _1661.y), 1.0) * transpose(float3x3(_1543, _1542, _1550))).z * 0.5) + 0.5, _1688) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1703 = _1465;
                                _1704 = _1702;
                            }
                            else
                            {
                                _1703 = float3(0.0);
                                _1704 = float3(0.0);
                            }
                            _2015 = _1703;
                            _2016 = _1704;
                        }
                        _2025 = _2016 * (((_200 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_933].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _232), 0.0, 1.0)) * _1196.x) + ((float3(1.0) - _200) * _1196.y));
                        _2026 = _2015;
                        break;
                    } while(false);
                    _2027 = _2025;
                    _2028 = _2026;
                }
                else
                {
                    float3 _1110 = ((_1063 * _1090) * _1104) * ((fast::clamp(0.1500000059604644775390625 - _1097, 0.0, 1.0) * _550) + fast::clamp(_1097 + 0.1500000059604644775390625, 0.0, 1.0));
                    float3 _1112 = fast::normalize(_557 + _949);
                    float _1114 = fast::clamp(dot(_232, _1112), 0.0, 1.0);
                    float _1118 = (((_1114 * _561) - _1114) * _1114) + 1.0;
                    _2027 = (mix(_200, _595, float3(powr(1.0 - fast::clamp(dot(_949, _1112), 0.0, 1.0), 5.0))) * ((_561 / (_1118 * _1118)) * (0.5 / ((_1104 * _580) + (_574 * sqrt(((((-_1104) * _561) + _1104) * _1104) + _561)))))) * _1110;
                    _2028 = _1110;
                }
                _2031 = _827 + _2027;
                _2032 = _829 + _2028;
            }
            else
            {
                _2031 = _827;
                _2032 = _829;
            }
            _828 = _2031;
            _830 = _2032;
        }
        else
        {
            _828 = _827;
            _830 = _829;
        }
        _825 = _824;
        _832 = _831;
        int _2035;
        uint _2037;
        uint _2038;
        int _2034 = _833;
        for (;;)
        {
            if (_832 < 8u)
            {
                _2035 = int(spvFindLSB(_825 & uint((_2034 < 31) ? (~((1 << ((_2034 + 1) & 31)) - 1)) : 0)));
                if (_2035 >= 0)
                {
                    _834 = _2035;
                    break;
                }
                _2038 = _832 + 1u;
                _2037 = Fwd_TileLightMask._m0[_2038 + _624];
                _2034 = _2035;
                _825 = _2037;
                _832 = _2038;
                continue;
            }
            else
            {
                _834 = _2034;
                break;
            }
        }
        _824 = _825;
        _827 = _828;
        _829 = _830;
        _831 = _832;
        _833 = _834;
        continue;
    }
    float3 _872 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _886 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, (_191 + ((float2(_222.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _872, _872 * _829, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), _827, mix(_200, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_572, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _206)))));
    float4 _890 = float4(_886, 1.0);
    float _925 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _2061;
    if (abs(_925) > 0.00999999977648258209228515625)
    {
        _2061 = (exp(_925 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _925;
    }
    else
    {
        _2061 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _2062 = length(in.in_var_TEXCOORD3.xyz);
    float _2072 = fast::clamp((_2062 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _2082 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_2061 * (_2062 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_2072 * (2.0 - _2072)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _2086 = fast::clamp((_240.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _2111 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_2086 * (2.0 - _2086)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_2062 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_556, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _2082).xyz, _890.xyz, float3(fast::clamp(_2082, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_2111.x, _2111.y, _2111.z, _890.w);
    return out;
}

