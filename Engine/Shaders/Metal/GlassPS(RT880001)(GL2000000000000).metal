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

constant float3 _180 = {};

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

fragment GlassPS_out GlassPS(GlassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> Fwd_SceneTarget [[texture(0)]], depth2d<float> Fwd_ShadowMap0 [[texture(1)]], depth2d<float> Fwd_ShadowPool [[texture(2)]], texture2d<float> LTCTex_2 [[texture(3)]], texture2d<float> tintTex [[texture(4)]], texture2d<float> Fwd_CloudShadowMap [[texture(5)]], depth2d<float> Fwd_ShadowMap1 [[texture(6)]], texture2d<float> normalsTex [[texture(7)]], texture2d<float> smoothnessTex [[texture(8)]], texture2d<float> Fwd_ShadowNoise [[texture(9)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(10)]], texture2d<float> LTCTex_1 [[texture(11)]], depth2d<float> Fwd_ShadowMap3 [[texture(12)]], texture2d<float> Fwd_SceneDepth [[texture(13)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(14)]], texture2d_array<float> Fwd_SpotTexArray [[texture(15)]], depth2d<float> Fwd_ShadowMap2 [[texture(16)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(17)]], texture_buffer<uint> Fwd_TileLightMask [[texture(18)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssPointWrap [[sampler(3)]], sampler ssMaterialBilinearClamp [[sampler(4)]], sampler ssFwdComparison [[sampler(5)]], sampler ssMaterialAnisoHigh [[sampler(6)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    GlassPS_out out = {};
    float2 _193 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
    float4 _201 = tintTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _202 = _201.xyz;
    float4 _206 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _208 = PER_MATERIAL.MatSpecColor.w * _206.x;
    float4 _224 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0_1_2_3BumpMapTile.w));
    float3 _225 = float3(_224.y, _224.x, _180.z);
    float2 _226 = _224.yx;
    _225.z = sqrt(fast::clamp(1.0 + dot(_226, -_226), 0.0, 1.0));
    float3 _234 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, (cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * (gl_FrontFacing ? 1.0 : (-1.0))) * _225);
    float3 _242 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _273 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _500;
    if (_273 != 0u)
    {
        float4 _283 = float4(_242, 1.0);
        float4 _285 = _283 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _291 = _285.xy / float2(_285.w);
        float _388;
        bool _389;
        do
        {
            float _296 = (_285.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _297 = _291.x;
            float _301 = _291.y;
            if (((((_297 >= 0.0) && (_297 <= 1.0)) && (_301 >= 0.0)) && (_301 <= 1.0)) && (_296 <= 1.0))
            {
                float _387;
                if (false || ((_273 & 16u) != 0u))
                {
                    _387 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _291.xy, _296, level(0.0));
                }
                else
                {
                    float4 _320 = Fwd_ShadowNoise.sample(ssPointWrap, ((_291 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)));
                    float2 _322 = _320.xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _324 = _322.y;
                    float4 _326 = float4(_322.x, -_324, _324, _322.x);
                    float _328;
                    _328 = 0.0;
                    for (int _331 = 0; float(_331) < 8.0; )
                    {
                        float4 _340 = _326.zwxy;
                        float4 _344 = _291.xyxy;
                        float4 _345 = _344 + ((_326 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_331].xxww) + (_340 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_331].yyzz));
                        float2 _358 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_345.xy, _296).xy, _296, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_345.zw, _296).xy, _296, level(0.0)));
                        int _359 = _331 + 1;
                        float4 _367 = _344 + ((_326 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_359].xxww) + (_340 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_359].yyzz));
                        float2 _380 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_367.xy, _296).xy, _296, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_367.zw, _296).xy, _296, level(0.0)));
                        _328 += dot(float4(_358.x, _358.y, _380.x, _380.y), float4(0.0625));
                        _331 += 2;
                        continue;
                    }
                    _387 = powr(_328, 2.0);
                }
                _388 = _387;
                _389 = true;
                break;
            }
            _388 = 1.0;
            _389 = false;
            break;
        } while(false);
        float _499;
        if ((!_389) && ((_273 & 2u) != 0u))
        {
            float4 _397 = _283 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _424;
            bool _425;
            do
            {
                float2 _406 = _397.xy / float2(_397.w);
                float _407 = (_397.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _408 = _406.x;
                float _412 = _406.y;
                if (((((_408 >= 0.0) && (_408 <= 1.0)) && (_412 >= 0.0)) && (_412 <= 1.0)) && (_407 <= 1.0))
                {
                    _424 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _406.xy, _407, level(0.0));
                    _425 = true;
                    break;
                }
                _424 = 1.0;
                _425 = false;
                break;
            } while(false);
            float _498;
            if ((!_425) && ((_273 & 4u) != 0u))
            {
                float4 _433 = _283 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _460;
                bool _461;
                do
                {
                    float2 _442 = _433.xy / float2(_433.w);
                    float _443 = (_433.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _444 = _442.x;
                    float _448 = _442.y;
                    if (((((_444 >= 0.0) && (_444 <= 1.0)) && (_448 >= 0.0)) && (_448 <= 1.0)) && (_443 <= 1.0))
                    {
                        _460 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _442.xy, _443, level(0.0));
                        _461 = true;
                        break;
                    }
                    _460 = 1.0;
                    _461 = false;
                    break;
                } while(false);
                float _497;
                if ((!_461) && ((_273 & 8u) != 0u))
                {
                    float4 _469 = _283 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _496;
                    do
                    {
                        float2 _478 = _469.xy / float2(_469.w);
                        float _479 = (_469.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _480 = _478.x;
                        float _484 = _478.y;
                        if (((((_480 >= 0.0) && (_480 <= 1.0)) && (_484 >= 0.0)) && (_484 <= 1.0)) && (_479 <= 1.0))
                        {
                            _496 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _478.xy, _479, level(0.0));
                            break;
                        }
                        _496 = 1.0;
                        break;
                    } while(false);
                    _497 = _496;
                }
                else
                {
                    _497 = _460;
                }
                _498 = _497;
            }
            else
            {
                _498 = _424;
            }
            _499 = _498;
        }
        else
        {
            _499 = _388;
        }
        _500 = _499;
    }
    else
    {
        _500 = 1.0;
    }
    float _535;
    if (true && ((_273 & 32u) != 0u))
    {
        float _529 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_242.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_242.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _535 = _500 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _529) : _529);
    }
    else
    {
        _535 = _500;
    }
    float _543 = dot(_234, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _552 = fast::clamp((PER_MATERIAL._0BumpScale_1BackLightScale_2_3.y * 2.0) - 1.0, 0.0, 1.0);
    float _555 = fast::clamp(_543, 0.0, 1.0);
    float3 _557 = ((CBPerViewGlobal.CV_SunColor.xyz * _535) * _555) * ((fast::clamp(0.1500000059604644775390625 - _543, 0.0, 1.0) * _552) + fast::clamp(_543 + 0.1500000059604644775390625, 0.0, 1.0));
    float3 _558 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _559 = -_558;
    float _560 = 1.0 - _208;
    float _561 = _560 * _560;
    float _562 = precise::max(_561, 0.001000000047497451305389404296875);
    float _563 = _562 * _562;
    float3 _565 = fast::normalize(_559 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _567 = fast::clamp(dot(_234, _565), 0.0, 1.0);
    float _571 = (((_567 * _563) - _567) * _567) + 1.0;
    float _574 = dot(_234, _559);
    float _575 = abs(_574);
    float _576 = _575 + 9.9999997473787516355514526367188e-06;
    float _582 = sqrt((((((-9.9999997473787516355514526367188e-06) - _575) * _563) + _576) * _576) + _563);
    float3 _597 = float3(fast::clamp(dot(_202, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    uint2 _613 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _615 = _613.x;
    uint _626 = ((uint(_193.y * float(_613.y)) * _615) + uint(_193.x * float(_615))) * 8u;
    float _628 = 6.0 - (_208 * 6.0);
    float4 _634 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(fast::clamp(dot(_559, _234), 0.0, 1.0), _208), level(0.0));
    float3 _637 = mix(_634.xxx, _634.yyy, _202);
    uint4 _639 = Fwd_TileLightMask.read(uint(_626));
    uint _640 = _639.x;
    float3 _642;
    float3 _645;
    _642 = (mix(_202, _597, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _565), 0.0, 1.0), 5.0))) * ((_563 / (_571 * _571)) * (0.5 / ((_555 * _582) + (_576 * sqrt(((((-_555) * _563) + _555) * _555) + _563)))))) * _557;
    _645 = _557;
    float3 _643;
    float3 _646;
    float _648;
    int _650;
    uint _652;
    uint _654;
    int _657;
    float _647 = 0.0;
    int _649 = -1;
    uint _651 = _640;
    uint _653 = 0u;
    for (;;)
    {
        _657 = _649;
        _652 = _651;
        _654 = _653;
        int _658;
        uint _660;
        uint _661;
        for (;;)
        {
            if (_654 < 8u)
            {
                _658 = int(spvFindLSB(_652 & uint((_657 < 31) ? (~((1 << ((_657 + 1) & 31)) - 1)) : 0)));
                if (_658 >= 0)
                {
                    _650 = _658;
                    break;
                }
                _661 = _654 + 1u;
                _660 = Fwd_TileLightMask.read(uint((_661 + _626))).x;
                _657 = _658;
                _652 = _660;
                _654 = _661;
                continue;
            }
            else
            {
                _650 = _657;
                break;
            }
        }
        uint _683 = uint(_650) + (_654 * 32u);
        int _686 = int(Fwd_TiledLightsShadeInfo._m0[_683].lightType);
        if ((_650 < 0) || (_686 > 4))
        {
            break;
        }
        if (((_686 == 1) && (_647 < 1.0)) && true)
        {
            float3 _701 = Fwd_TiledLightsShadeInfo._m0[_683].posRad.xyz - _242;
            float _705 = dot(Fwd_TiledLightsShadeInfo._m0[_683].projectorMatrix[0u].xyz, _701);
            float _709 = dot(Fwd_TiledLightsShadeInfo._m0[_683].projectorMatrix[1u].xyz, _701);
            float _713 = dot(Fwd_TiledLightsShadeInfo._m0[_683].projectorMatrix[2u].xyz, _701);
            float3 _714 = float3(_705, _709, _713);
            float3 _825;
            float3 _826;
            float _827;
            if (((abs(_705) < 1.0) && (abs(_709) < 1.0)) && (abs(_713) < 1.0))
            {
                float3 _725 = _714 * _714;
                float3 _726 = _725.yzx;
                float3 _727 = _725.zxy;
                float3 _740 = (_714 * sqrt((float3(1.0) - ((_726 + _727) * 0.5)) + ((_726 * _727) * 0.3333333432674407958984375))) * 1.0;
                float _746 = fast::clamp(fast::clamp(1.0 + dot(_740, -_740), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_683].attenuationParams)[1], 0.0, 1.0);
                float _762 = (1.0 - _647) * (((_746 * _746) * (3.0 - (2.0 * _746))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_683].attenuationParams)[0]);
                float _764 = float(Fwd_TiledLightsShadeInfo._m0[_683].resIndex & 65535u);
                float4 _768 = float4(_234, _764);
                float3 _778 = Fwd_TiledLightsShadeInfo._m0[_683].color.xyz * _762;
                float3 _789 = fast::normalize(reflect(_558, _234));
                float3 _795 = select((_701 + Fwd_TiledLightsShadeInfo._m0[_683].shadowMatrix[0u].xyz) / _789, (_701 + Fwd_TiledLightsShadeInfo._m0[_683].shadowMatrix[1u].xyz) / _789, _789 > float3(0.0));
                float4 _808 = float4((-_701) + (_789 * precise::min(precise::min(_795.x, _795.y), _795.z)), _764);
                float4 _812 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _808.xyz, uint(rint(_808.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_683].resIndex >> 24u) & 255u), _628)));
                _825 = _642 + ((((float3(_812.xyz) * _637).xyz * _778) * 1.0) * Fwd_TiledLightsShadeInfo._m0[_683].color.w);
                _826 = _645 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _768.xyz, uint(rint(_768.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_683].resIndex >> 16u) & 255u))).xyz).xyz * _778) * 1.0);
                _827 = _647 + _762;
            }
            else
            {
                _825 = _642;
                _826 = _645;
                _827 = _647;
            }
            _643 = _825;
            _646 = _826;
            _648 = _827;
        }
        else
        {
            _643 = _642;
            _646 = _645;
            _648 = _647;
        }
        _642 = _643;
        _645 = _646;
        _647 = _648;
        _649 = _650;
        _651 = _652;
        _653 = _654;
        continue;
    }
    float3 _831;
    float3 _833;
    _831 = _642;
    _833 = _645;
    uint _829;
    float3 _832;
    float3 _834;
    uint _836;
    int _838;
    uint _828 = _652;
    uint _835 = _654;
    int _837 = _650;
    for (;;)
    {
        if (_837 < 0)
        {
            break;
        }
        uint _937 = uint(_837) + (_835 * 32u);
        int _940 = int(Fwd_TiledLightsShadeInfo._m0[_937].lightType);
        float3 _944 = Fwd_TiledLightsShadeInfo._m0[_937].posRad.xyz - _242;
        float _947 = length(_944);
        if ((true && (_940 > 4)) && (_947 < Fwd_TiledLightsShadeInfo._m0[_937].posRad.w))
        {
            float3 _953 = fast::normalize(_944);
            float _962 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_937].posRad.w - _947) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_937].posRad.w), 0.0, 1.0);
            float _966 = 1.0 + (precise::max(_947 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_937].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_937].attenuationParams)[0]);
            float _969 = (_962 * _962) / (_966 * _966);
            float3 _970 = Fwd_TiledLightsShadeInfo._m0[_937].color.xyz * _969;
            float3 _1067;
            bool _1068;
            bool _1069;
            if (_940 == 6)
            {
                float3 _1064;
                bool _1065;
                bool _1066;
                if (_969 > 0.0)
                {
                    float4 _1028 = float4(_242, 1.0) * Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix;
                    float _1029 = _1028.w;
                    float2 _1032 = _1028.xy / float2(_1029);
                    float _1034 = _1032.x;
                    float _1035 = _1032.y;
                    bool _1041 = ((_1029 < 0.0) || (precise::min(_1034, _1035) < 0.0)) || (precise::max(_1034, _1035) > 1.0);
                    float3 _1058;
                    if (_1041)
                    {
                        _1058 = _970;
                    }
                    else
                    {
                        float3 _1052 = float3(_1034, _1035, float(Fwd_TiledLightsShadeInfo._m0[_937].resIndex & 65535u));
                        _1058 = _970 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _1052.xy, uint(rint(_1052.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_937].resIndex >> 16u) & 255u))).xxx;
                    }
                    _1064 = _1058;
                    _1065 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_937].shadowParams)[0] > 0.0) ? true : false;
                    _1066 = _1041 ? true : false;
                }
                else
                {
                    _1064 = _970;
                    _1065 = false;
                    _1066 = false;
                }
                _1067 = _1064;
                _1068 = _1065;
                _1069 = _1066;
            }
            else
            {
                bool _975 = _940 == 7;
                bool _1017;
                if (_975)
                {
                    float3 _978 = abs(_944);
                    float _979 = _978.x;
                    float _980 = _978.y;
                    float _982 = _978.z;
                    _1017 = Fwd_TiledLightsShadeInfo._m0[_937].resIndex != uint((((int(_979 > _980) * int(_979 > _982)) * int(_944.x == _979)) + ((int(_979 <= _980) * int(_980 > _982)) * (2 + int(_944.y == _980)))) + ((int(_979 <= _982) * int(_980 <= _982)) * (4 + int(_944.z == _982))));
                }
                else
                {
                    _1017 = false;
                }
                _1067 = _970;
                _1068 = _975 ? true : false;
                _1069 = _1017;
            }
            float3 _2035;
            float3 _2036;
            if (!_1069)
            {
                float _1094;
                if (_1068)
                {
                    float4 _1081 = float4(_242, 1.0) * Fwd_TiledLightsShadeInfo._m0[_937].shadowMatrix;
                    _1094 = Fwd_ShadowPool.sample_compare(ssFwdComparison, (_1081.xy / float2(_1081.w)).xy, _1081.z - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_937].shadowParams)[1], level(0.0));
                }
                else
                {
                    _1094 = 1.0;
                }
                float _1101 = dot(_234, _953);
                float _1108 = fast::clamp(_1101, 0.0, 1.0);
                float3 _2031;
                float3 _2032;
                if (_940 == 8)
                {
                    float _1144 = float(Fwd_TiledLightsShadeInfo._m0[_937].resIndex & 65535u);
                    float3 _2029;
                    float3 _2030;
                    do
                    {
                        float3 _1151 = float3(Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[0].z);
                        float3 _1155 = float3(Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[1].z);
                        float3 _1159 = float3(Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[2].z);
                        float3 _1163 = float3(Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[3].z);
                        uint _1165 = uint(Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[0].w);
                        bool _1167 = Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[1].w != 0.0;
                        bool _1169 = Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[2].w != 0.0;
                        float3 _1179 = _1151 - in.in_var_TEXCOORD3.xyz;
                        bool _1181 = dot(_1179, cross(_1155 - _1151, _1163 - _1151)) < 0.0;
                        bool _1182 = !_1167;
                        if (_1181 && _1182)
                        {
                            _2029 = float3(0.0);
                            _2030 = float3(0.0);
                            break;
                        }
                        float _1187 = fast::clamp(_574, 0.0, 1.0);
                        float2 _1192 = (float2(precise::max(_561, 0.0199999995529651641845703125), sqrt(1.0 - _1187)) * 0.984375) + float2(0.0078125);
                        float4 _1196 = LTCTex_1.sample(SampStateTrilinearClamp, _1192, level(0.0));
                        float4 _1200 = LTCTex_2.sample(SampStateTrilinearClamp, _1192, level(0.0));
                        float3x3 _1207 = float3x3(float3(_1196.x, 0.0, _1196.z), float3(0.0, 1.0, 0.0), float3(_1196.y, 0.0, _1196.w));
                        float3 _1210 = fast::normalize(_559 - (_234 * _1187));
                        float3 _1211 = cross(_234, _1210);
                        float3 _2019;
                        float3 _2020;
                        if (_1165 == 1u)
                        {
                            float3x3 _1709 = float3x3(_1210, _1211, _234);
                            float3x3 _1710 = _1709 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1711 = _1179 * _1710;
                            float3 _1712 = _1155 - in.in_var_TEXCOORD3.xyz;
                            float3 _1713 = _1712 * _1710;
                            float3 _1714 = _1159 - in.in_var_TEXCOORD3.xyz;
                            float3 _1716 = _1163 - in.in_var_TEXCOORD3.xyz;
                            float3 _1717 = _1716 * _1710;
                            float3 _1760;
                            if (_1169)
                            {
                                float3 _1720 = _1713 - _1711;
                                float3 _1721 = _1717 - _1711;
                                float3 _1722 = cross(_1720, _1721);
                                float _1723 = dot(_1722, _1722);
                                float _1724 = dot(_1722, _1711);
                                float3 _1728 = ((_1722 * _1724) / float3(_1723)) - _1711;
                                float _1729 = dot(_1720, _1721);
                                float _1731 = 1.0 / dot(_1720, _1720);
                                float3 _1734 = _1721 - ((_1720 * _1729) * _1731);
                                float _1737 = dot(_1734, _1728) / dot(_1734, _1734);
                                float3 _1752 = float3(float2(0.125) + (float2((dot(_1720, _1728) * _1731) - ((_1729 * _1731) * _1737), _1737) * 0.75), _1144);
                                _1760 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1752.xy, uint(rint(_1752.z)), level(log(2048.0 * (abs(_1724) / powr(_1723, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1760 = float3(1.0);
                            }
                            float3 _1761 = fast::normalize(_1711);
                            float3 _1762 = fast::normalize(_1713);
                            float3 _1763 = fast::normalize(_1714 * _1710);
                            float3 _1764 = fast::normalize(_1717);
                            float _1765 = dot(_1761, _1762);
                            float _1766 = abs(_1765);
                            float _1774 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1766)) * _1766)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1766) * _1766));
                            float _1785 = dot(_1762, _1763);
                            float _1786 = abs(_1785);
                            float _1794 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1786)) * _1786)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1786) * _1786));
                            float _1806 = dot(_1763, _1764);
                            float _1807 = abs(_1806);
                            float _1815 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1807)) * _1807)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1807) * _1807));
                            float _1827 = dot(_1764, _1761);
                            float _1828 = abs(_1827);
                            float _1836 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1828)) * _1828)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1828) * _1828));
                            float3 _1847 = (((cross(_1761, _1762) * ((_1765 > 0.0) ? _1774 : ((0.5 * rsqrt(precise::max(1.0 - (_1765 * _1765), 1.0000000116860974230803549289703e-07))) - _1774))) + (cross(_1762, _1763) * ((_1785 > 0.0) ? _1794 : ((0.5 * rsqrt(precise::max(1.0 - (_1785 * _1785), 1.0000000116860974230803549289703e-07))) - _1794)))) + (cross(_1763, _1764) * ((_1806 > 0.0) ? _1815 : ((0.5 * rsqrt(precise::max(1.0 - (_1806 * _1806), 1.0000000116860974230803549289703e-07))) - _1815)))) + (cross(_1764, _1761) * ((_1827 > 0.0) ? _1836 : ((0.5 * rsqrt(precise::max(1.0 - (_1827 * _1827), 1.0000000116860974230803549289703e-07))) - _1836)));
                            float _1848 = length(_1847);
                            float _1849 = _1847.z;
                            float3x3 _1866 = _1709 * _1207;
                            float3 _1867 = _1179 * _1866;
                            float3 _1868 = _1712 * _1866;
                            float3 _1870 = _1716 * _1866;
                            float3 _1913;
                            if (_1169)
                            {
                                float3 _1873 = _1868 - _1867;
                                float3 _1874 = _1870 - _1867;
                                float3 _1875 = cross(_1873, _1874);
                                float _1876 = dot(_1875, _1875);
                                float _1877 = dot(_1875, _1867);
                                float3 _1881 = ((_1875 * _1877) / float3(_1876)) - _1867;
                                float _1882 = dot(_1873, _1874);
                                float _1884 = 1.0 / dot(_1873, _1873);
                                float3 _1887 = _1874 - ((_1873 * _1882) * _1884);
                                float _1890 = dot(_1887, _1881) / dot(_1887, _1887);
                                float3 _1905 = float3(float2(0.125) + (float2((dot(_1873, _1881) * _1884) - ((_1882 * _1884) * _1890), _1890) * 0.75), _1144);
                                _1913 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1905.xy, uint(rint(_1905.z)), level(log(2048.0 * (abs(_1877) / powr(_1876, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1913 = float3(1.0);
                            }
                            float3 _1914 = fast::normalize(_1867);
                            float3 _1915 = fast::normalize(_1868);
                            float3 _1916 = fast::normalize(_1714 * _1866);
                            float3 _1917 = fast::normalize(_1870);
                            float _1918 = dot(_1914, _1915);
                            float _1919 = abs(_1918);
                            float _1927 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1919)) * _1919)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1919) * _1919));
                            float _1938 = dot(_1915, _1916);
                            float _1939 = abs(_1938);
                            float _1947 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1939)) * _1939)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1939) * _1939));
                            float _1959 = dot(_1916, _1917);
                            float _1960 = abs(_1959);
                            float _1968 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1960)) * _1960)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1960) * _1960));
                            float _1980 = dot(_1917, _1914);
                            float _1981 = abs(_1980);
                            float _1989 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1981)) * _1981)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1981) * _1981));
                            float3 _2000 = (((cross(_1914, _1915) * ((_1918 > 0.0) ? _1927 : ((0.5 * rsqrt(precise::max(1.0 - (_1918 * _1918), 1.0000000116860974230803549289703e-07))) - _1927))) + (cross(_1915, _1916) * ((_1938 > 0.0) ? _1947 : ((0.5 * rsqrt(precise::max(1.0 - (_1938 * _1938), 1.0000000116860974230803549289703e-07))) - _1947)))) + (cross(_1916, _1917) * ((_1959 > 0.0) ? _1968 : ((0.5 * rsqrt(precise::max(1.0 - (_1959 * _1959), 1.0000000116860974230803549289703e-07))) - _1968)))) + (cross(_1917, _1914) * ((_1980 > 0.0) ? _1989 : ((0.5 * rsqrt(precise::max(1.0 - (_1980 * _1980), 1.0000000116860974230803549289703e-07))) - _1989)));
                            float _2001 = length(_2000);
                            float _2002 = _2000.z;
                            _2019 = float3(_1848 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1181 ? (-_1849) : _1849) / _1848) * 0.5) + 0.5, _1848) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1760;
                            _2020 = float3(_2001 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1181 ? (-_2002) : _2002) / _2001) * 0.5) + 0.5, _2001) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1913;
                        }
                        else
                        {
                            float3 _1707;
                            float3 _1708;
                            if (_1165 == 2u)
                            {
                                float3 _1230;
                                float3 _1232;
                                float3 _1234;
                                float3 _1469;
                                do
                                {
                                    float3x3 _1223 = float3x3(_1210, _1211, _234);
                                    float3 _1224 = _1179 * _1223;
                                    float3 _1226 = (_1155 - in.in_var_TEXCOORD3.xyz) * _1223;
                                    float3 _1228 = (_1159 - in.in_var_TEXCOORD3.xyz) * _1223;
                                    _1230 = (_1224 + _1228) * 0.5;
                                    _1232 = (_1226 - _1228) * 0.5;
                                    _1234 = (_1226 - _1224) * 0.5;
                                    float3 _1235 = _1230 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1236 = _1232 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1237 = _1234 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _1239 = dot(cross(_1236, _1237), _1235);
                                    bool _1240 = _1239 < 9.9999999747524270787835121154785e-07;
                                    if (_1182 && _1240)
                                    {
                                        _1469 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1167 && _1240) && (_1239 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1469 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1250 = dot(_1236, _1236);
                                    float _1251 = dot(_1237, _1237);
                                    float _1252 = dot(_1236, _1237);
                                    float _1254 = _1250 * _1251;
                                    float _1307;
                                    float _1308;
                                    float3 _1309;
                                    float3 _1310;
                                    if ((abs(_1252) / sqrt(_1254)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1267 = _1250 + _1251;
                                        float _1272 = 2.0 * sqrt(((-_1252) * _1252) + _1254);
                                        float _1275 = 0.5 * sqrt(_1267 - _1272);
                                        float _1278 = 0.5 * sqrt(_1267 + _1272);
                                        float _1279 = _1275 + _1278;
                                        float _1280 = _1275 - _1278;
                                        float _1281 = _1279 * _1279;
                                        float _1282 = _1280 * _1280;
                                        float3 _1301;
                                        float3 _1302;
                                        if (_1250 > _1251)
                                        {
                                            float3 _1294 = _1236 * _1252;
                                            _1301 = _1294 + (_1237 * (_1282 - _1250));
                                            _1302 = _1294 + (_1237 * (_1281 - _1250));
                                        }
                                        else
                                        {
                                            float3 _1287 = _1237 * _1252;
                                            _1301 = _1287 + (_1236 * (_1282 - _1251));
                                            _1302 = _1287 + (_1236 * (_1281 - _1251));
                                        }
                                        _1307 = 1.0 / _1282;
                                        _1308 = 1.0 / _1281;
                                        _1309 = fast::normalize(_1301);
                                        _1310 = fast::normalize(_1302);
                                    }
                                    else
                                    {
                                        float _1261 = 1.0 / _1250;
                                        float _1262 = 1.0 / _1251;
                                        _1307 = _1262;
                                        _1308 = _1261;
                                        _1309 = _1237 * sqrt(_1262);
                                        _1310 = _1236 * sqrt(_1261);
                                    }
                                    float3 _1311 = cross(_1310, _1309);
                                    float3 _1317;
                                    if (dot(_1235, _1311) < 0.0)
                                    {
                                        _1317 = _1311 * (-1.0);
                                    }
                                    else
                                    {
                                        _1317 = _1311;
                                    }
                                    float _1318 = dot(_1317, _1235);
                                    float _1320 = dot(_1310, _1235) / _1318;
                                    float _1322 = dot(_1309, _1235) / _1318;
                                    float _1323 = _1318 * _1318;
                                    float _1324 = _1308 * _1323;
                                    float _1325 = _1307 * _1323;
                                    float _1326 = _1324 * _1325;
                                    float _1328 = 1.0 + (_1320 * _1320);
                                    float _1329 = _1322 * _1322;
                                    float4 _1339 = float4(_1326, ((_1326 * (_1328 + _1329)) - _1324) - _1325, (1.0 - (_1324 * _1328)) - (_1325 * (1.0 + _1329)), 1.0);
                                    float2 _1341 = _1339.yz * float2(0.3333333432674407958984375);
                                    float _1343 = _1341.y;
                                    float _1344 = _1341.x;
                                    float _1345 = -_1343;
                                    float _1347 = (_1345 * _1343) + _1344;
                                    float _1348 = -_1344;
                                    float _1350 = (_1348 * _1343) + _1326;
                                    float _1353 = dot(float2(_1343, _1348), float4(_1339.x, _1341.x, _1341.y, _1339.w).xy);
                                    float _1363 = sqrt(dot(float2(4.0 * _1347, -_1350), float3(_1347, _1350, _1353).zy));
                                    float _1366 = precise::atan2(_1363, -((((-2.0) * _1343) * _1347) + _1350)) * 0.3333333432674407958984375;
                                    float _1369 = 2.0 * sqrt(-_1347);
                                    float _1371 = _1369 * cos(_1366);
                                    float _1374 = _1369 * cos(_1366 + 2.0943334102630615234375);
                                    float _1379 = (((_1371 + _1374) > (2.0 * _1343)) ? _1371 : _1374) - _1343;
                                    float _1380 = -_1326;
                                    float _1382 = 2.0 * _1344;
                                    float _1388 = precise::atan2(_1326 * _1363, -((_1380 * _1350) + (_1382 * _1353))) * 0.3333333432674407958984375;
                                    float _1391 = 2.0 * sqrt(-_1353);
                                    float _1393 = _1391 * cos(_1388);
                                    float _1396 = _1391 * cos(_1388 + 2.0943334102630615234375);
                                    float _1400 = (((_1393 + _1396) < _1382) ? _1393 : _1396) + _1344;
                                    float _1403 = ((-_1379) * _1400) - _1380;
                                    float _1411 = _1380 / _1400;
                                    float _1412 = ((_1344 * _1403) - (_1343 * (_1379 * _1380))) / ((_1345 * _1403) + (_1344 * _1400));
                                    float3 _1413 = float3(_1411, _1412, _1379);
                                    float3 _1428;
                                    if ((_1411 < _1412) && (_1411 < _1379))
                                    {
                                        _1428 = _1413.yxz;
                                    }
                                    else
                                    {
                                        float3 _1426;
                                        if ((_1379 < _1411) && (_1379 < _1412))
                                        {
                                            _1426 = _1413.xzy;
                                        }
                                        else
                                        {
                                            _1426 = _1413;
                                        }
                                        _1428 = _1426;
                                    }
                                    float _1443 = -_1428.y;
                                    float _1445 = sqrt(_1443 / _1428.z);
                                    float _1447 = sqrt(_1443 / _1428.x);
                                    float _1455 = (_1445 * _1447) * rsqrt((1.0 + (_1445 * _1445)) * (1.0 + (_1447 * _1447)));
                                    _1469 = float3(_1455 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1324 * _1320) / (_1324 - _1428.y), (_1325 * _1322) / (_1325 - _1428.y), 1.0) * transpose(float3x3(_1310, _1309, _1317))).z * 0.5) + 0.5, _1455) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1706;
                                do
                                {
                                    float3 _1472 = _1230 * _1207;
                                    float3 _1473 = _1232 * _1207;
                                    float3 _1474 = _1234 * _1207;
                                    float _1476 = dot(cross(_1473, _1474), _1472);
                                    bool _1477 = _1476 < 9.9999999747524270787835121154785e-07;
                                    if (_1182 && _1477)
                                    {
                                        _1706 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1167 && _1477) && (_1476 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1706 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1487 = dot(_1473, _1473);
                                    float _1488 = dot(_1474, _1474);
                                    float _1489 = dot(_1473, _1474);
                                    float _1491 = _1487 * _1488;
                                    float _1544;
                                    float _1545;
                                    float3 _1546;
                                    float3 _1547;
                                    if ((abs(_1489) / sqrt(_1491)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1504 = _1487 + _1488;
                                        float _1509 = 2.0 * sqrt(((-_1489) * _1489) + _1491);
                                        float _1512 = 0.5 * sqrt(_1504 - _1509);
                                        float _1515 = 0.5 * sqrt(_1504 + _1509);
                                        float _1516 = _1512 + _1515;
                                        float _1517 = _1512 - _1515;
                                        float _1518 = _1516 * _1516;
                                        float _1519 = _1517 * _1517;
                                        float3 _1538;
                                        float3 _1539;
                                        if (_1487 > _1488)
                                        {
                                            float3 _1531 = _1473 * _1489;
                                            _1538 = _1531 + (_1474 * (_1519 - _1487));
                                            _1539 = _1531 + (_1474 * (_1518 - _1487));
                                        }
                                        else
                                        {
                                            float3 _1524 = _1474 * _1489;
                                            _1538 = _1524 + (_1473 * (_1519 - _1488));
                                            _1539 = _1524 + (_1473 * (_1518 - _1488));
                                        }
                                        _1544 = 1.0 / _1519;
                                        _1545 = 1.0 / _1518;
                                        _1546 = fast::normalize(_1538);
                                        _1547 = fast::normalize(_1539);
                                    }
                                    else
                                    {
                                        float _1498 = 1.0 / _1487;
                                        float _1499 = 1.0 / _1488;
                                        _1544 = _1499;
                                        _1545 = _1498;
                                        _1546 = _1474 * sqrt(_1499);
                                        _1547 = _1473 * sqrt(_1498);
                                    }
                                    float3 _1548 = cross(_1547, _1546);
                                    float3 _1554;
                                    if (dot(_1472, _1548) < 0.0)
                                    {
                                        _1554 = _1548 * (-1.0);
                                    }
                                    else
                                    {
                                        _1554 = _1548;
                                    }
                                    float _1555 = dot(_1554, _1472);
                                    float _1557 = dot(_1547, _1472) / _1555;
                                    float _1559 = dot(_1546, _1472) / _1555;
                                    float _1560 = _1555 * _1555;
                                    float _1561 = _1545 * _1560;
                                    float _1562 = _1544 * _1560;
                                    float _1563 = _1561 * _1562;
                                    float _1565 = 1.0 + (_1557 * _1557);
                                    float _1566 = _1559 * _1559;
                                    float4 _1576 = float4(_1563, ((_1563 * (_1565 + _1566)) - _1561) - _1562, (1.0 - (_1561 * _1565)) - (_1562 * (1.0 + _1566)), 1.0);
                                    float2 _1578 = _1576.yz * float2(0.3333333432674407958984375);
                                    float _1580 = _1578.y;
                                    float _1581 = _1578.x;
                                    float _1582 = -_1580;
                                    float _1584 = (_1582 * _1580) + _1581;
                                    float _1585 = -_1581;
                                    float _1587 = (_1585 * _1580) + _1563;
                                    float _1590 = dot(float2(_1580, _1585), float4(_1576.x, _1578.x, _1578.y, _1576.w).xy);
                                    float _1600 = sqrt(dot(float2(4.0 * _1584, -_1587), float3(_1584, _1587, _1590).zy));
                                    float _1603 = precise::atan2(_1600, -((((-2.0) * _1580) * _1584) + _1587)) * 0.3333333432674407958984375;
                                    float _1606 = 2.0 * sqrt(-_1584);
                                    float _1608 = _1606 * cos(_1603);
                                    float _1611 = _1606 * cos(_1603 + 2.0943334102630615234375);
                                    float _1616 = (((_1608 + _1611) > (2.0 * _1580)) ? _1608 : _1611) - _1580;
                                    float _1617 = -_1563;
                                    float _1619 = 2.0 * _1581;
                                    float _1625 = precise::atan2(_1563 * _1600, -((_1617 * _1587) + (_1619 * _1590))) * 0.3333333432674407958984375;
                                    float _1628 = 2.0 * sqrt(-_1590);
                                    float _1630 = _1628 * cos(_1625);
                                    float _1633 = _1628 * cos(_1625 + 2.0943334102630615234375);
                                    float _1637 = (((_1630 + _1633) < _1619) ? _1630 : _1633) + _1581;
                                    float _1640 = ((-_1616) * _1637) - _1617;
                                    float _1648 = _1617 / _1637;
                                    float _1649 = ((_1581 * _1640) - (_1580 * (_1616 * _1617))) / ((_1582 * _1640) + (_1581 * _1637));
                                    float3 _1650 = float3(_1648, _1649, _1616);
                                    float3 _1665;
                                    if ((_1648 < _1649) && (_1648 < _1616))
                                    {
                                        _1665 = _1650.yxz;
                                    }
                                    else
                                    {
                                        float3 _1663;
                                        if ((_1616 < _1648) && (_1616 < _1649))
                                        {
                                            _1663 = _1650.xzy;
                                        }
                                        else
                                        {
                                            _1663 = _1650;
                                        }
                                        _1665 = _1663;
                                    }
                                    float _1680 = -_1665.y;
                                    float _1682 = sqrt(_1680 / _1665.z);
                                    float _1684 = sqrt(_1680 / _1665.x);
                                    float _1692 = (_1682 * _1684) * rsqrt((1.0 + (_1682 * _1682)) * (1.0 + (_1684 * _1684)));
                                    _1706 = float3(_1692 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1561 * _1557) / (_1561 - _1665.y), (_1562 * _1559) / (_1562 - _1665.y), 1.0) * transpose(float3x3(_1547, _1546, _1554))).z * 0.5) + 0.5, _1692) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1707 = _1469;
                                _1708 = _1706;
                            }
                            else
                            {
                                _1707 = float3(0.0);
                                _1708 = float3(0.0);
                            }
                            _2019 = _1707;
                            _2020 = _1708;
                        }
                        _2029 = _2020 * (((_202 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_937].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _234), 0.0, 1.0)) * _1200.x) + ((float3(1.0) - _202) * _1200.y));
                        _2030 = _2019;
                        break;
                    } while(false);
                    _2031 = _2029;
                    _2032 = _2030;
                }
                else
                {
                    float3 _1114 = ((_1067 * _1094) * _1108) * ((fast::clamp(0.1500000059604644775390625 - _1101, 0.0, 1.0) * _552) + fast::clamp(_1101 + 0.1500000059604644775390625, 0.0, 1.0));
                    float3 _1116 = fast::normalize(_559 + _953);
                    float _1118 = fast::clamp(dot(_234, _1116), 0.0, 1.0);
                    float _1122 = (((_1118 * _563) - _1118) * _1118) + 1.0;
                    _2031 = (mix(_202, _597, float3(powr(1.0 - fast::clamp(dot(_953, _1116), 0.0, 1.0), 5.0))) * ((_563 / (_1122 * _1122)) * (0.5 / ((_1108 * _582) + (_576 * sqrt(((((-_1108) * _563) + _1108) * _1108) + _563)))))) * _1114;
                    _2032 = _1114;
                }
                _2035 = _831 + _2031;
                _2036 = _833 + _2032;
            }
            else
            {
                _2035 = _831;
                _2036 = _833;
            }
            _832 = _2035;
            _834 = _2036;
        }
        else
        {
            _832 = _831;
            _834 = _833;
        }
        _829 = _828;
        _836 = _835;
        int _2039;
        uint _2041;
        uint _2042;
        int _2038 = _837;
        for (;;)
        {
            if (_836 < 8u)
            {
                _2039 = int(spvFindLSB(_829 & uint((_2038 < 31) ? (~((1 << ((_2038 + 1) & 31)) - 1)) : 0)));
                if (_2039 >= 0)
                {
                    _838 = _2039;
                    break;
                }
                _2042 = _836 + 1u;
                _2041 = Fwd_TileLightMask.read(uint((_2042 + _626))).x;
                _2038 = _2039;
                _829 = _2041;
                _836 = _2042;
                continue;
            }
            else
            {
                _838 = _2038;
                break;
            }
        }
        _828 = _829;
        _831 = _832;
        _833 = _834;
        _835 = _836;
        _837 = _838;
        continue;
    }
    float3 _876 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _890 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, (_193 + ((float2(_224.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _876, _876 * _833, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), _831, mix(_202, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_574, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _208)))));
    float4 _894 = float4(_890, 1.0);
    float _929 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _2066;
    if (abs(_929) > 0.00999999977648258209228515625)
    {
        _2066 = (exp(_929 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _929;
    }
    else
    {
        _2066 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _2067 = length(in.in_var_TEXCOORD3.xyz);
    float _2077 = fast::clamp((_2067 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _2087 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_2066 * (_2067 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_2077 * (2.0 - _2077)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _2091 = fast::clamp((_242.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _2116 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_2091 * (2.0 - _2091)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_2067 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_558, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _2087).xyz, _894.xyz, float3(fast::clamp(_2087, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_2116.x, _2116.y, _2116.z, _894.w);
    return out;
}

