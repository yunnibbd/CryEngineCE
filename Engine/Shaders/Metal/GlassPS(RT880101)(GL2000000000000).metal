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

fragment GlassPS_out GlassPS(GlassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> Fwd_SceneTarget [[texture(0)]], depth2d<float> Fwd_ShadowMap0 [[texture(1)]], depth2d<float> Fwd_ShadowPool [[texture(2)]], texture2d<float> LTCTex_2 [[texture(3)]], texture2d<float> tintTex [[texture(4)]], texture2d<float> Fwd_CloudShadowMap [[texture(5)]], depth2d<float> Fwd_ShadowMap1 [[texture(6)]], texture2d<float> normalsTex [[texture(7)]], texture2d<float> smoothnessTex [[texture(8)]], texture2d<float> Fwd_ShadowNoise [[texture(9)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(10)]], texture2d<float> LTCTex_1 [[texture(11)]], depth2d<float> Fwd_ShadowMap3 [[texture(12)]], texture2d<float> Fwd_SceneDepth [[texture(13)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(14)]], texture2d_array<float> Fwd_SpotTexArray [[texture(15)]], depth2d<float> Fwd_ShadowMap2 [[texture(16)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(17)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssPointWrap [[sampler(3)]], sampler ssMaterialBilinearClamp [[sampler(4)]], sampler ssFwdComparison [[sampler(5)]], sampler ssMaterialAnisoHigh [[sampler(6)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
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
                    float2 _322 = Fwd_ShadowNoise.sample(ssPointWrap, ((_291 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)), level(0.0)).xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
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
    float3 _641;
    float3 _644;
    _641 = (mix(_202, _597, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _565), 0.0, 1.0), 5.0))) * ((_563 / (_571 * _571)) * (0.5 / ((_555 * _582) + (_576 * sqrt(((((-_555) * _563) + _555) * _555) + _563)))))) * _557;
    _644 = _557;
    float3 _642;
    float3 _645;
    float _647;
    int _649;
    uint _651;
    uint _653;
    int _656;
    float _646 = 0.0;
    int _648 = -1;
    uint _650 = Fwd_TileLightMask._m0[_626];
    uint _652 = 0u;
    for (;;)
    {
        _656 = _648;
        _651 = _650;
        _653 = _652;
        int _657;
        uint _659;
        uint _660;
        for (;;)
        {
            if (_653 < 8u)
            {
                _657 = int(spvFindLSB(_651 & uint((_656 < 31) ? (~((1 << ((_656 + 1) & 31)) - 1)) : 0)));
                if (_657 >= 0)
                {
                    _649 = _657;
                    break;
                }
                _660 = _653 + 1u;
                _659 = Fwd_TileLightMask._m0[_660 + _626];
                _656 = _657;
                _651 = _659;
                _653 = _660;
                continue;
            }
            else
            {
                _649 = _656;
                break;
            }
        }
        uint _681 = uint(_649) + (_653 * 32u);
        int _684 = int(Fwd_TiledLightsShadeInfo._m0[_681].lightType);
        if ((_649 < 0) || (_684 > 4))
        {
            break;
        }
        if (((_684 == 1) && (_646 < 1.0)) && true)
        {
            float3 _699 = Fwd_TiledLightsShadeInfo._m0[_681].posRad.xyz - _242;
            float _703 = dot(Fwd_TiledLightsShadeInfo._m0[_681].projectorMatrix[0u].xyz, _699);
            float _707 = dot(Fwd_TiledLightsShadeInfo._m0[_681].projectorMatrix[1u].xyz, _699);
            float _711 = dot(Fwd_TiledLightsShadeInfo._m0[_681].projectorMatrix[2u].xyz, _699);
            float3 _712 = float3(_703, _707, _711);
            float3 _823;
            float3 _824;
            float _825;
            if (((abs(_703) < 1.0) && (abs(_707) < 1.0)) && (abs(_711) < 1.0))
            {
                float3 _723 = _712 * _712;
                float3 _724 = _723.yzx;
                float3 _725 = _723.zxy;
                float3 _738 = (_712 * sqrt((float3(1.0) - ((_724 + _725) * 0.5)) + ((_724 * _725) * 0.3333333432674407958984375))) * 1.0;
                float _744 = fast::clamp(fast::clamp(1.0 + dot(_738, -_738), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_681].attenuationParams)[1], 0.0, 1.0);
                float _760 = (1.0 - _646) * (((_744 * _744) * (3.0 - (2.0 * _744))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_681].attenuationParams)[0]);
                float _762 = float(Fwd_TiledLightsShadeInfo._m0[_681].resIndex & 65535u);
                float4 _766 = float4(_234, _762);
                float3 _776 = Fwd_TiledLightsShadeInfo._m0[_681].color.xyz * _760;
                float3 _787 = fast::normalize(reflect(_558, _234));
                float3 _793 = select((_699 + Fwd_TiledLightsShadeInfo._m0[_681].shadowMatrix[0u].xyz) / _787, (_699 + Fwd_TiledLightsShadeInfo._m0[_681].shadowMatrix[1u].xyz) / _787, _787 > float3(0.0));
                float4 _806 = float4((-_699) + (_787 * precise::min(precise::min(_793.x, _793.y), _793.z)), _762);
                float4 _810 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _806.xyz, uint(rint(_806.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_681].resIndex >> 24u) & 255u), _628)));
                _823 = _641 + ((((float3(_810.xyz) * _637).xyz * _776) * 1.0) * Fwd_TiledLightsShadeInfo._m0[_681].color.w);
                _824 = _644 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _766.xyz, uint(rint(_766.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_681].resIndex >> 16u) & 255u))).xyz).xyz * _776) * 1.0);
                _825 = _646 + _760;
            }
            else
            {
                _823 = _641;
                _824 = _644;
                _825 = _646;
            }
            _642 = _823;
            _645 = _824;
            _647 = _825;
        }
        else
        {
            _642 = _641;
            _645 = _644;
            _647 = _646;
        }
        _641 = _642;
        _644 = _645;
        _646 = _647;
        _648 = _649;
        _650 = _651;
        _652 = _653;
        continue;
    }
    float3 _829;
    float3 _831;
    _829 = _641;
    _831 = _644;
    uint _827;
    float3 _830;
    float3 _832;
    uint _834;
    int _836;
    uint _826 = _651;
    uint _833 = _653;
    int _835 = _649;
    for (;;)
    {
        if (_835 < 0)
        {
            break;
        }
        uint _935 = uint(_835) + (_833 * 32u);
        int _938 = int(Fwd_TiledLightsShadeInfo._m0[_935].lightType);
        float3 _942 = Fwd_TiledLightsShadeInfo._m0[_935].posRad.xyz - _242;
        float _945 = length(_942);
        if ((true && (_938 > 4)) && (_945 < Fwd_TiledLightsShadeInfo._m0[_935].posRad.w))
        {
            float3 _951 = fast::normalize(_942);
            float _960 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_935].posRad.w - _945) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_935].posRad.w), 0.0, 1.0);
            float _964 = 1.0 + (precise::max(_945 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_935].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_935].attenuationParams)[0]);
            float _967 = (_960 * _960) / (_964 * _964);
            float3 _968 = Fwd_TiledLightsShadeInfo._m0[_935].color.xyz * _967;
            float3 _1065;
            bool _1066;
            bool _1067;
            if (_938 == 6)
            {
                float3 _1062;
                bool _1063;
                bool _1064;
                if (_967 > 0.0)
                {
                    float4 _1026 = float4(_242, 1.0) * Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix;
                    float _1027 = _1026.w;
                    float2 _1030 = _1026.xy / float2(_1027);
                    float _1032 = _1030.x;
                    float _1033 = _1030.y;
                    bool _1039 = ((_1027 < 0.0) || (precise::min(_1032, _1033) < 0.0)) || (precise::max(_1032, _1033) > 1.0);
                    float3 _1056;
                    if (_1039)
                    {
                        _1056 = _968;
                    }
                    else
                    {
                        float3 _1050 = float3(_1032, _1033, float(Fwd_TiledLightsShadeInfo._m0[_935].resIndex & 65535u));
                        _1056 = _968 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _1050.xy, uint(rint(_1050.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_935].resIndex >> 16u) & 255u))).xxx;
                    }
                    _1062 = _1056;
                    _1063 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_935].shadowParams)[0] > 0.0) ? true : false;
                    _1064 = _1039 ? true : false;
                }
                else
                {
                    _1062 = _968;
                    _1063 = false;
                    _1064 = false;
                }
                _1065 = _1062;
                _1066 = _1063;
                _1067 = _1064;
            }
            else
            {
                bool _973 = _938 == 7;
                bool _1015;
                if (_973)
                {
                    float3 _976 = abs(_942);
                    float _977 = _976.x;
                    float _978 = _976.y;
                    float _980 = _976.z;
                    _1015 = Fwd_TiledLightsShadeInfo._m0[_935].resIndex != uint((((int(_977 > _978) * int(_977 > _980)) * int(_942.x == _977)) + ((int(_977 <= _978) * int(_978 > _980)) * (2 + int(_942.y == _978)))) + ((int(_977 <= _980) * int(_978 <= _980)) * (4 + int(_942.z == _980))));
                }
                else
                {
                    _1015 = false;
                }
                _1065 = _968;
                _1066 = _973 ? true : false;
                _1067 = _1015;
            }
            float3 _2033;
            float3 _2034;
            if (!_1067)
            {
                float _1092;
                if (_1066)
                {
                    float4 _1079 = float4(_242, 1.0) * Fwd_TiledLightsShadeInfo._m0[_935].shadowMatrix;
                    _1092 = Fwd_ShadowPool.sample_compare(ssFwdComparison, (_1079.xy / float2(_1079.w)).xy, _1079.z - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_935].shadowParams)[1], level(0.0));
                }
                else
                {
                    _1092 = 1.0;
                }
                float _1099 = dot(_234, _951);
                float _1106 = fast::clamp(_1099, 0.0, 1.0);
                float3 _2029;
                float3 _2030;
                if (_938 == 8)
                {
                    float _1142 = float(Fwd_TiledLightsShadeInfo._m0[_935].resIndex & 65535u);
                    float3 _2027;
                    float3 _2028;
                    do
                    {
                        float3 _1149 = float3(Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[0].z);
                        float3 _1153 = float3(Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[1].z);
                        float3 _1157 = float3(Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[2].z);
                        float3 _1161 = float3(Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[3].z);
                        uint _1163 = uint(Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[0].w);
                        bool _1165 = Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[1].w != 0.0;
                        bool _1167 = Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[2].w != 0.0;
                        float3 _1177 = _1149 - in.in_var_TEXCOORD3.xyz;
                        bool _1179 = dot(_1177, cross(_1153 - _1149, _1161 - _1149)) < 0.0;
                        bool _1180 = !_1165;
                        if (_1179 && _1180)
                        {
                            _2027 = float3(0.0);
                            _2028 = float3(0.0);
                            break;
                        }
                        float _1185 = fast::clamp(_574, 0.0, 1.0);
                        float2 _1190 = (float2(precise::max(_561, 0.0199999995529651641845703125), sqrt(1.0 - _1185)) * 0.984375) + float2(0.0078125);
                        float4 _1194 = LTCTex_1.sample(SampStateTrilinearClamp, _1190, level(0.0));
                        float4 _1198 = LTCTex_2.sample(SampStateTrilinearClamp, _1190, level(0.0));
                        float3x3 _1205 = float3x3(float3(_1194.x, 0.0, _1194.z), float3(0.0, 1.0, 0.0), float3(_1194.y, 0.0, _1194.w));
                        float3 _1208 = fast::normalize(_559 - (_234 * _1185));
                        float3 _1209 = cross(_234, _1208);
                        float3 _2017;
                        float3 _2018;
                        if (_1163 == 1u)
                        {
                            float3x3 _1707 = float3x3(_1208, _1209, _234);
                            float3x3 _1708 = _1707 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1709 = _1177 * _1708;
                            float3 _1710 = _1153 - in.in_var_TEXCOORD3.xyz;
                            float3 _1711 = _1710 * _1708;
                            float3 _1712 = _1157 - in.in_var_TEXCOORD3.xyz;
                            float3 _1714 = _1161 - in.in_var_TEXCOORD3.xyz;
                            float3 _1715 = _1714 * _1708;
                            float3 _1758;
                            if (_1167)
                            {
                                float3 _1718 = _1711 - _1709;
                                float3 _1719 = _1715 - _1709;
                                float3 _1720 = cross(_1718, _1719);
                                float _1721 = dot(_1720, _1720);
                                float _1722 = dot(_1720, _1709);
                                float3 _1726 = ((_1720 * _1722) / float3(_1721)) - _1709;
                                float _1727 = dot(_1718, _1719);
                                float _1729 = 1.0 / dot(_1718, _1718);
                                float3 _1732 = _1719 - ((_1718 * _1727) * _1729);
                                float _1735 = dot(_1732, _1726) / dot(_1732, _1732);
                                float3 _1750 = float3(float2(0.125) + (float2((dot(_1718, _1726) * _1729) - ((_1727 * _1729) * _1735), _1735) * 0.75), _1142);
                                _1758 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1750.xy, uint(rint(_1750.z)), level(log(2048.0 * (abs(_1722) / powr(_1721, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1758 = float3(1.0);
                            }
                            float3 _1759 = fast::normalize(_1709);
                            float3 _1760 = fast::normalize(_1711);
                            float3 _1761 = fast::normalize(_1712 * _1708);
                            float3 _1762 = fast::normalize(_1715);
                            float _1763 = dot(_1759, _1760);
                            float _1764 = abs(_1763);
                            float _1772 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1764)) * _1764)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1764) * _1764));
                            float _1783 = dot(_1760, _1761);
                            float _1784 = abs(_1783);
                            float _1792 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1784)) * _1784)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1784) * _1784));
                            float _1804 = dot(_1761, _1762);
                            float _1805 = abs(_1804);
                            float _1813 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1805)) * _1805)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1805) * _1805));
                            float _1825 = dot(_1762, _1759);
                            float _1826 = abs(_1825);
                            float _1834 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1826)) * _1826)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1826) * _1826));
                            float3 _1845 = (((cross(_1759, _1760) * ((_1763 > 0.0) ? _1772 : ((0.5 * rsqrt(precise::max(1.0 - (_1763 * _1763), 1.0000000116860974230803549289703e-07))) - _1772))) + (cross(_1760, _1761) * ((_1783 > 0.0) ? _1792 : ((0.5 * rsqrt(precise::max(1.0 - (_1783 * _1783), 1.0000000116860974230803549289703e-07))) - _1792)))) + (cross(_1761, _1762) * ((_1804 > 0.0) ? _1813 : ((0.5 * rsqrt(precise::max(1.0 - (_1804 * _1804), 1.0000000116860974230803549289703e-07))) - _1813)))) + (cross(_1762, _1759) * ((_1825 > 0.0) ? _1834 : ((0.5 * rsqrt(precise::max(1.0 - (_1825 * _1825), 1.0000000116860974230803549289703e-07))) - _1834)));
                            float _1846 = length(_1845);
                            float _1847 = _1845.z;
                            float3x3 _1864 = _1707 * _1205;
                            float3 _1865 = _1177 * _1864;
                            float3 _1866 = _1710 * _1864;
                            float3 _1868 = _1714 * _1864;
                            float3 _1911;
                            if (_1167)
                            {
                                float3 _1871 = _1866 - _1865;
                                float3 _1872 = _1868 - _1865;
                                float3 _1873 = cross(_1871, _1872);
                                float _1874 = dot(_1873, _1873);
                                float _1875 = dot(_1873, _1865);
                                float3 _1879 = ((_1873 * _1875) / float3(_1874)) - _1865;
                                float _1880 = dot(_1871, _1872);
                                float _1882 = 1.0 / dot(_1871, _1871);
                                float3 _1885 = _1872 - ((_1871 * _1880) * _1882);
                                float _1888 = dot(_1885, _1879) / dot(_1885, _1885);
                                float3 _1903 = float3(float2(0.125) + (float2((dot(_1871, _1879) * _1882) - ((_1880 * _1882) * _1888), _1888) * 0.75), _1142);
                                _1911 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1903.xy, uint(rint(_1903.z)), level(log(2048.0 * (abs(_1875) / powr(_1874, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1911 = float3(1.0);
                            }
                            float3 _1912 = fast::normalize(_1865);
                            float3 _1913 = fast::normalize(_1866);
                            float3 _1914 = fast::normalize(_1712 * _1864);
                            float3 _1915 = fast::normalize(_1868);
                            float _1916 = dot(_1912, _1913);
                            float _1917 = abs(_1916);
                            float _1925 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1917)) * _1917)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1917) * _1917));
                            float _1936 = dot(_1913, _1914);
                            float _1937 = abs(_1936);
                            float _1945 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1937)) * _1937)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1937) * _1937));
                            float _1957 = dot(_1914, _1915);
                            float _1958 = abs(_1957);
                            float _1966 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1958)) * _1958)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1958) * _1958));
                            float _1978 = dot(_1915, _1912);
                            float _1979 = abs(_1978);
                            float _1987 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1979)) * _1979)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1979) * _1979));
                            float3 _1998 = (((cross(_1912, _1913) * ((_1916 > 0.0) ? _1925 : ((0.5 * rsqrt(precise::max(1.0 - (_1916 * _1916), 1.0000000116860974230803549289703e-07))) - _1925))) + (cross(_1913, _1914) * ((_1936 > 0.0) ? _1945 : ((0.5 * rsqrt(precise::max(1.0 - (_1936 * _1936), 1.0000000116860974230803549289703e-07))) - _1945)))) + (cross(_1914, _1915) * ((_1957 > 0.0) ? _1966 : ((0.5 * rsqrt(precise::max(1.0 - (_1957 * _1957), 1.0000000116860974230803549289703e-07))) - _1966)))) + (cross(_1915, _1912) * ((_1978 > 0.0) ? _1987 : ((0.5 * rsqrt(precise::max(1.0 - (_1978 * _1978), 1.0000000116860974230803549289703e-07))) - _1987)));
                            float _1999 = length(_1998);
                            float _2000 = _1998.z;
                            _2017 = float3(_1846 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1179 ? (-_1847) : _1847) / _1846) * 0.5) + 0.5, _1846) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1758;
                            _2018 = float3(_1999 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1179 ? (-_2000) : _2000) / _1999) * 0.5) + 0.5, _1999) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1911;
                        }
                        else
                        {
                            float3 _1705;
                            float3 _1706;
                            if (_1163 == 2u)
                            {
                                float3 _1228;
                                float3 _1230;
                                float3 _1232;
                                float3 _1467;
                                do
                                {
                                    float3x3 _1221 = float3x3(_1208, _1209, _234);
                                    float3 _1222 = _1177 * _1221;
                                    float3 _1224 = (_1153 - in.in_var_TEXCOORD3.xyz) * _1221;
                                    float3 _1226 = (_1157 - in.in_var_TEXCOORD3.xyz) * _1221;
                                    _1228 = (_1222 + _1226) * 0.5;
                                    _1230 = (_1224 - _1226) * 0.5;
                                    _1232 = (_1224 - _1222) * 0.5;
                                    float3 _1233 = _1228 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1234 = _1230 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1235 = _1232 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _1237 = dot(cross(_1234, _1235), _1233);
                                    bool _1238 = _1237 < 9.9999999747524270787835121154785e-07;
                                    if (_1180 && _1238)
                                    {
                                        _1467 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1165 && _1238) && (_1237 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1467 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1248 = dot(_1234, _1234);
                                    float _1249 = dot(_1235, _1235);
                                    float _1250 = dot(_1234, _1235);
                                    float _1252 = _1248 * _1249;
                                    float _1305;
                                    float _1306;
                                    float3 _1307;
                                    float3 _1308;
                                    if ((abs(_1250) / sqrt(_1252)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1265 = _1248 + _1249;
                                        float _1270 = 2.0 * sqrt(((-_1250) * _1250) + _1252);
                                        float _1273 = 0.5 * sqrt(_1265 - _1270);
                                        float _1276 = 0.5 * sqrt(_1265 + _1270);
                                        float _1277 = _1273 + _1276;
                                        float _1278 = _1273 - _1276;
                                        float _1279 = _1277 * _1277;
                                        float _1280 = _1278 * _1278;
                                        float3 _1299;
                                        float3 _1300;
                                        if (_1248 > _1249)
                                        {
                                            float3 _1292 = _1234 * _1250;
                                            _1299 = _1292 + (_1235 * (_1280 - _1248));
                                            _1300 = _1292 + (_1235 * (_1279 - _1248));
                                        }
                                        else
                                        {
                                            float3 _1285 = _1235 * _1250;
                                            _1299 = _1285 + (_1234 * (_1280 - _1249));
                                            _1300 = _1285 + (_1234 * (_1279 - _1249));
                                        }
                                        _1305 = 1.0 / _1280;
                                        _1306 = 1.0 / _1279;
                                        _1307 = fast::normalize(_1299);
                                        _1308 = fast::normalize(_1300);
                                    }
                                    else
                                    {
                                        float _1259 = 1.0 / _1248;
                                        float _1260 = 1.0 / _1249;
                                        _1305 = _1260;
                                        _1306 = _1259;
                                        _1307 = _1235 * sqrt(_1260);
                                        _1308 = _1234 * sqrt(_1259);
                                    }
                                    float3 _1309 = cross(_1308, _1307);
                                    float3 _1315;
                                    if (dot(_1233, _1309) < 0.0)
                                    {
                                        _1315 = _1309 * (-1.0);
                                    }
                                    else
                                    {
                                        _1315 = _1309;
                                    }
                                    float _1316 = dot(_1315, _1233);
                                    float _1318 = dot(_1308, _1233) / _1316;
                                    float _1320 = dot(_1307, _1233) / _1316;
                                    float _1321 = _1316 * _1316;
                                    float _1322 = _1306 * _1321;
                                    float _1323 = _1305 * _1321;
                                    float _1324 = _1322 * _1323;
                                    float _1326 = 1.0 + (_1318 * _1318);
                                    float _1327 = _1320 * _1320;
                                    float4 _1337 = float4(_1324, ((_1324 * (_1326 + _1327)) - _1322) - _1323, (1.0 - (_1322 * _1326)) - (_1323 * (1.0 + _1327)), 1.0);
                                    float2 _1339 = _1337.yz * float2(0.3333333432674407958984375);
                                    float _1341 = _1339.y;
                                    float _1342 = _1339.x;
                                    float _1343 = -_1341;
                                    float _1345 = (_1343 * _1341) + _1342;
                                    float _1346 = -_1342;
                                    float _1348 = (_1346 * _1341) + _1324;
                                    float _1351 = dot(float2(_1341, _1346), float4(_1337.x, _1339.x, _1339.y, _1337.w).xy);
                                    float _1361 = sqrt(dot(float2(4.0 * _1345, -_1348), float3(_1345, _1348, _1351).zy));
                                    float _1364 = precise::atan2(_1361, -((((-2.0) * _1341) * _1345) + _1348)) * 0.3333333432674407958984375;
                                    float _1367 = 2.0 * sqrt(-_1345);
                                    float _1369 = _1367 * cos(_1364);
                                    float _1372 = _1367 * cos(_1364 + 2.0943334102630615234375);
                                    float _1377 = (((_1369 + _1372) > (2.0 * _1341)) ? _1369 : _1372) - _1341;
                                    float _1378 = -_1324;
                                    float _1380 = 2.0 * _1342;
                                    float _1386 = precise::atan2(_1324 * _1361, -((_1378 * _1348) + (_1380 * _1351))) * 0.3333333432674407958984375;
                                    float _1389 = 2.0 * sqrt(-_1351);
                                    float _1391 = _1389 * cos(_1386);
                                    float _1394 = _1389 * cos(_1386 + 2.0943334102630615234375);
                                    float _1398 = (((_1391 + _1394) < _1380) ? _1391 : _1394) + _1342;
                                    float _1401 = ((-_1377) * _1398) - _1378;
                                    float _1409 = _1378 / _1398;
                                    float _1410 = ((_1342 * _1401) - (_1341 * (_1377 * _1378))) / ((_1343 * _1401) + (_1342 * _1398));
                                    float3 _1411 = float3(_1409, _1410, _1377);
                                    float3 _1426;
                                    if ((_1409 < _1410) && (_1409 < _1377))
                                    {
                                        _1426 = _1411.yxz;
                                    }
                                    else
                                    {
                                        float3 _1424;
                                        if ((_1377 < _1409) && (_1377 < _1410))
                                        {
                                            _1424 = _1411.xzy;
                                        }
                                        else
                                        {
                                            _1424 = _1411;
                                        }
                                        _1426 = _1424;
                                    }
                                    float _1441 = -_1426.y;
                                    float _1443 = sqrt(_1441 / _1426.z);
                                    float _1445 = sqrt(_1441 / _1426.x);
                                    float _1453 = (_1443 * _1445) * rsqrt((1.0 + (_1443 * _1443)) * (1.0 + (_1445 * _1445)));
                                    _1467 = float3(_1453 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1322 * _1318) / (_1322 - _1426.y), (_1323 * _1320) / (_1323 - _1426.y), 1.0) * transpose(float3x3(_1308, _1307, _1315))).z * 0.5) + 0.5, _1453) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1704;
                                do
                                {
                                    float3 _1470 = _1228 * _1205;
                                    float3 _1471 = _1230 * _1205;
                                    float3 _1472 = _1232 * _1205;
                                    float _1474 = dot(cross(_1471, _1472), _1470);
                                    bool _1475 = _1474 < 9.9999999747524270787835121154785e-07;
                                    if (_1180 && _1475)
                                    {
                                        _1704 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1165 && _1475) && (_1474 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1704 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1485 = dot(_1471, _1471);
                                    float _1486 = dot(_1472, _1472);
                                    float _1487 = dot(_1471, _1472);
                                    float _1489 = _1485 * _1486;
                                    float _1542;
                                    float _1543;
                                    float3 _1544;
                                    float3 _1545;
                                    if ((abs(_1487) / sqrt(_1489)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1502 = _1485 + _1486;
                                        float _1507 = 2.0 * sqrt(((-_1487) * _1487) + _1489);
                                        float _1510 = 0.5 * sqrt(_1502 - _1507);
                                        float _1513 = 0.5 * sqrt(_1502 + _1507);
                                        float _1514 = _1510 + _1513;
                                        float _1515 = _1510 - _1513;
                                        float _1516 = _1514 * _1514;
                                        float _1517 = _1515 * _1515;
                                        float3 _1536;
                                        float3 _1537;
                                        if (_1485 > _1486)
                                        {
                                            float3 _1529 = _1471 * _1487;
                                            _1536 = _1529 + (_1472 * (_1517 - _1485));
                                            _1537 = _1529 + (_1472 * (_1516 - _1485));
                                        }
                                        else
                                        {
                                            float3 _1522 = _1472 * _1487;
                                            _1536 = _1522 + (_1471 * (_1517 - _1486));
                                            _1537 = _1522 + (_1471 * (_1516 - _1486));
                                        }
                                        _1542 = 1.0 / _1517;
                                        _1543 = 1.0 / _1516;
                                        _1544 = fast::normalize(_1536);
                                        _1545 = fast::normalize(_1537);
                                    }
                                    else
                                    {
                                        float _1496 = 1.0 / _1485;
                                        float _1497 = 1.0 / _1486;
                                        _1542 = _1497;
                                        _1543 = _1496;
                                        _1544 = _1472 * sqrt(_1497);
                                        _1545 = _1471 * sqrt(_1496);
                                    }
                                    float3 _1546 = cross(_1545, _1544);
                                    float3 _1552;
                                    if (dot(_1470, _1546) < 0.0)
                                    {
                                        _1552 = _1546 * (-1.0);
                                    }
                                    else
                                    {
                                        _1552 = _1546;
                                    }
                                    float _1553 = dot(_1552, _1470);
                                    float _1555 = dot(_1545, _1470) / _1553;
                                    float _1557 = dot(_1544, _1470) / _1553;
                                    float _1558 = _1553 * _1553;
                                    float _1559 = _1543 * _1558;
                                    float _1560 = _1542 * _1558;
                                    float _1561 = _1559 * _1560;
                                    float _1563 = 1.0 + (_1555 * _1555);
                                    float _1564 = _1557 * _1557;
                                    float4 _1574 = float4(_1561, ((_1561 * (_1563 + _1564)) - _1559) - _1560, (1.0 - (_1559 * _1563)) - (_1560 * (1.0 + _1564)), 1.0);
                                    float2 _1576 = _1574.yz * float2(0.3333333432674407958984375);
                                    float _1578 = _1576.y;
                                    float _1579 = _1576.x;
                                    float _1580 = -_1578;
                                    float _1582 = (_1580 * _1578) + _1579;
                                    float _1583 = -_1579;
                                    float _1585 = (_1583 * _1578) + _1561;
                                    float _1588 = dot(float2(_1578, _1583), float4(_1574.x, _1576.x, _1576.y, _1574.w).xy);
                                    float _1598 = sqrt(dot(float2(4.0 * _1582, -_1585), float3(_1582, _1585, _1588).zy));
                                    float _1601 = precise::atan2(_1598, -((((-2.0) * _1578) * _1582) + _1585)) * 0.3333333432674407958984375;
                                    float _1604 = 2.0 * sqrt(-_1582);
                                    float _1606 = _1604 * cos(_1601);
                                    float _1609 = _1604 * cos(_1601 + 2.0943334102630615234375);
                                    float _1614 = (((_1606 + _1609) > (2.0 * _1578)) ? _1606 : _1609) - _1578;
                                    float _1615 = -_1561;
                                    float _1617 = 2.0 * _1579;
                                    float _1623 = precise::atan2(_1561 * _1598, -((_1615 * _1585) + (_1617 * _1588))) * 0.3333333432674407958984375;
                                    float _1626 = 2.0 * sqrt(-_1588);
                                    float _1628 = _1626 * cos(_1623);
                                    float _1631 = _1626 * cos(_1623 + 2.0943334102630615234375);
                                    float _1635 = (((_1628 + _1631) < _1617) ? _1628 : _1631) + _1579;
                                    float _1638 = ((-_1614) * _1635) - _1615;
                                    float _1646 = _1615 / _1635;
                                    float _1647 = ((_1579 * _1638) - (_1578 * (_1614 * _1615))) / ((_1580 * _1638) + (_1579 * _1635));
                                    float3 _1648 = float3(_1646, _1647, _1614);
                                    float3 _1663;
                                    if ((_1646 < _1647) && (_1646 < _1614))
                                    {
                                        _1663 = _1648.yxz;
                                    }
                                    else
                                    {
                                        float3 _1661;
                                        if ((_1614 < _1646) && (_1614 < _1647))
                                        {
                                            _1661 = _1648.xzy;
                                        }
                                        else
                                        {
                                            _1661 = _1648;
                                        }
                                        _1663 = _1661;
                                    }
                                    float _1678 = -_1663.y;
                                    float _1680 = sqrt(_1678 / _1663.z);
                                    float _1682 = sqrt(_1678 / _1663.x);
                                    float _1690 = (_1680 * _1682) * rsqrt((1.0 + (_1680 * _1680)) * (1.0 + (_1682 * _1682)));
                                    _1704 = float3(_1690 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1559 * _1555) / (_1559 - _1663.y), (_1560 * _1557) / (_1560 - _1663.y), 1.0) * transpose(float3x3(_1545, _1544, _1552))).z * 0.5) + 0.5, _1690) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1705 = _1467;
                                _1706 = _1704;
                            }
                            else
                            {
                                _1705 = float3(0.0);
                                _1706 = float3(0.0);
                            }
                            _2017 = _1705;
                            _2018 = _1706;
                        }
                        _2027 = _2018 * (((_202 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_935].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _234), 0.0, 1.0)) * _1198.x) + ((float3(1.0) - _202) * _1198.y));
                        _2028 = _2017;
                        break;
                    } while(false);
                    _2029 = _2027;
                    _2030 = _2028;
                }
                else
                {
                    float3 _1112 = ((_1065 * _1092) * _1106) * ((fast::clamp(0.1500000059604644775390625 - _1099, 0.0, 1.0) * _552) + fast::clamp(_1099 + 0.1500000059604644775390625, 0.0, 1.0));
                    float3 _1114 = fast::normalize(_559 + _951);
                    float _1116 = fast::clamp(dot(_234, _1114), 0.0, 1.0);
                    float _1120 = (((_1116 * _563) - _1116) * _1116) + 1.0;
                    _2029 = (mix(_202, _597, float3(powr(1.0 - fast::clamp(dot(_951, _1114), 0.0, 1.0), 5.0))) * ((_563 / (_1120 * _1120)) * (0.5 / ((_1106 * _582) + (_576 * sqrt(((((-_1106) * _563) + _1106) * _1106) + _563)))))) * _1112;
                    _2030 = _1112;
                }
                _2033 = _829 + _2029;
                _2034 = _831 + _2030;
            }
            else
            {
                _2033 = _829;
                _2034 = _831;
            }
            _830 = _2033;
            _832 = _2034;
        }
        else
        {
            _830 = _829;
            _832 = _831;
        }
        _827 = _826;
        _834 = _833;
        int _2037;
        uint _2039;
        uint _2040;
        int _2036 = _835;
        for (;;)
        {
            if (_834 < 8u)
            {
                _2037 = int(spvFindLSB(_827 & uint((_2036 < 31) ? (~((1 << ((_2036 + 1) & 31)) - 1)) : 0)));
                if (_2037 >= 0)
                {
                    _836 = _2037;
                    break;
                }
                _2040 = _834 + 1u;
                _2039 = Fwd_TileLightMask._m0[_2040 + _626];
                _2036 = _2037;
                _827 = _2039;
                _834 = _2040;
                continue;
            }
            else
            {
                _836 = _2036;
                break;
            }
        }
        _826 = _827;
        _829 = _830;
        _831 = _832;
        _833 = _834;
        _835 = _836;
        continue;
    }
    float3 _874 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _888 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, (_193 + ((float2(_224.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _874, _874 * _831, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), _829, mix(_202, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_574, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _208)))));
    float4 _892 = float4(_888, 1.0);
    float _927 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _2063;
    if (abs(_927) > 0.00999999977648258209228515625)
    {
        _2063 = (exp(_927 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _927;
    }
    else
    {
        _2063 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _2064 = length(in.in_var_TEXCOORD3.xyz);
    float _2074 = fast::clamp((_2064 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _2084 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_2063 * (_2064 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_2074 * (2.0 - _2074)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _2088 = fast::clamp((_242.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _2113 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_2088 * (2.0 - _2088)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_2064 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_558, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _2084).xyz, _892.xyz, float3(fast::clamp(_2084, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_2113.x, _2113.y, _2113.z, _892.w);
    return out;
}

