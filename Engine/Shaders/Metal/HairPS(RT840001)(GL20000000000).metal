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
    float4 _0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount;
    float4 SecondaryHighlightColor;
    float4 _0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold;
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

constant float3 _134 = {};

struct HairPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
};

struct HairPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment HairPS_out HairPS(HairPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], depth2d<float> Fwd_ShadowMap0 [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> Fwd_CloudShadowMap [[texture(2)]], depth2d<float> Fwd_ShadowMap1 [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> Fwd_ShadowNoise [[texture(5)]], depth2d<float> Fwd_ShadowMap3 [[texture(6)]], texture2d<float> Fwd_SceneDepth [[texture(7)]], depth2d<float> Fwd_ShadowMap2 [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(10)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssPointWrap [[sampler(1)]], sampler ssFwdComparison [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]], float4 gl_FragCoord [[position]])
{
    HairPS_out out = {};
    float4 _145 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _150 = fast::clamp(_145.w * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.y, 0.0, 1.0);
    float3 _156 = cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w;
    float2 _161 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
    float3 _167 = _145.xyz * PER_MATERIAL.MatDifColor.xyz;
    float4 _171 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _182 = fast::clamp(PER_MATERIAL.MatSpecColor.w, 0.5, 0.89999997615814208984375);
    float4 _186 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _187 = float3(_186.y, _186.x, _134.z);
    float2 _188 = _186.yx;
    _187.z = sqrt(fast::clamp(1.0 + dot(_188, -_188), 0.0, 1.0));
    float3 _197 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, _156) * _187);
    float _236;
    if (PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x > 0.0)
    {
        float2 _216 = precise::max(precise::min(_161 * CBPerViewGlobal.CV_ScreenSize.xy, CBPerViewGlobal.CV_ScreenSize.xy - float2(1.0)), float2(0.0));
        _236 = _150 * fast::clamp(mix(1.0, fast::clamp(abs(in.in_var_TEXCOORD4.w - (Fwd_SceneDepth.read(uint2(int3(int(_216.x), int(_216.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y)) * 100.0, 0.0, 1.0), PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x), 0.0, 1.0);
    }
    else
    {
        _236 = _150;
    }
    float3 _244 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _275 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _502;
    if (_275 != 0u)
    {
        float4 _285 = float4(_244, 1.0);
        float4 _287 = _285 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _293 = _287.xy / float2(_287.w);
        float _390;
        bool _391;
        do
        {
            float _298 = (_287.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _299 = _293.x;
            float _303 = _293.y;
            if (((((_299 >= 0.0) && (_299 <= 1.0)) && (_303 >= 0.0)) && (_303 <= 1.0)) && (_298 <= 1.0))
            {
                float _389;
                if (false || ((_275 & 16u) != 0u))
                {
                    _389 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _293.xy, _298, level(0.0));
                }
                else
                {
                    float2 _324 = Fwd_ShadowNoise.sample(ssPointWrap, ((_293 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)), level(0.0)).xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _326 = _324.y;
                    float4 _328 = float4(_324.x, -_326, _326, _324.x);
                    float _330;
                    _330 = 0.0;
                    for (int _333 = 0; float(_333) < 4.0; )
                    {
                        float4 _342 = _328.zwxy;
                        float4 _346 = _293.xyxy;
                        float4 _347 = _346 + ((_328 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_333].xxww) + (_342 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_333].yyzz));
                        float2 _360 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_347.xy, _298).xy, _298, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_347.zw, _298).xy, _298, level(0.0)));
                        int _361 = _333 + 1;
                        float4 _369 = _346 + ((_328 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_361].xxww) + (_342 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_361].yyzz));
                        float2 _382 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_369.xy, _298).xy, _298, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_369.zw, _298).xy, _298, level(0.0)));
                        _330 += dot(float4(_360.x, _360.y, _382.x, _382.y), float4(0.125));
                        _333 += 2;
                        continue;
                    }
                    _389 = powr(_330, 2.0);
                }
                _390 = _389;
                _391 = true;
                break;
            }
            _390 = 1.0;
            _391 = false;
            break;
        } while(false);
        float _501;
        if ((!_391) && ((_275 & 2u) != 0u))
        {
            float4 _399 = _285 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _426;
            bool _427;
            do
            {
                float2 _408 = _399.xy / float2(_399.w);
                float _409 = (_399.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _410 = _408.x;
                float _414 = _408.y;
                if (((((_410 >= 0.0) && (_410 <= 1.0)) && (_414 >= 0.0)) && (_414 <= 1.0)) && (_409 <= 1.0))
                {
                    _426 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _408.xy, _409, level(0.0));
                    _427 = true;
                    break;
                }
                _426 = 1.0;
                _427 = false;
                break;
            } while(false);
            float _500;
            if ((!_427) && ((_275 & 4u) != 0u))
            {
                float4 _435 = _285 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _462;
                bool _463;
                do
                {
                    float2 _444 = _435.xy / float2(_435.w);
                    float _445 = (_435.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _446 = _444.x;
                    float _450 = _444.y;
                    if (((((_446 >= 0.0) && (_446 <= 1.0)) && (_450 >= 0.0)) && (_450 <= 1.0)) && (_445 <= 1.0))
                    {
                        _462 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _444.xy, _445, level(0.0));
                        _463 = true;
                        break;
                    }
                    _462 = 1.0;
                    _463 = false;
                    break;
                } while(false);
                float _499;
                if ((!_463) && ((_275 & 8u) != 0u))
                {
                    float4 _471 = _285 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _498;
                    do
                    {
                        float2 _480 = _471.xy / float2(_471.w);
                        float _481 = (_471.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _482 = _480.x;
                        float _486 = _480.y;
                        if (((((_482 >= 0.0) && (_482 <= 1.0)) && (_486 >= 0.0)) && (_486 <= 1.0)) && (_481 <= 1.0))
                        {
                            _498 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _480.xy, _481, level(0.0));
                            break;
                        }
                        _498 = 1.0;
                        break;
                    } while(false);
                    _499 = _498;
                }
                else
                {
                    _499 = _462;
                }
                _500 = _499;
            }
            else
            {
                _500 = _426;
            }
            _501 = _500;
        }
        else
        {
            _501 = _390;
        }
        _502 = _501;
    }
    else
    {
        _502 = 1.0;
    }
    float _537;
    if (true && ((_275 & 32u) != 0u))
    {
        float _531 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_244.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_244.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _537 = _502 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _531) : _531);
    }
    else
    {
        _537 = _502;
    }
    float3 _544 = CBPerViewGlobal.CV_SunColor.xyz * _537;
    float3 _545 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _548 = fast::normalize((-_545) + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _549 = dot(_197, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _553 = 1.0 + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold.y;
    float _565 = dot(fast::normalize(in.in_var_TEXCOORD2.xyz), _548);
    float _582 = dot(fast::normalize(in.in_var_TEXCOORD2.xyz + ((_197 * in.in_var_TEXCOORD1.w) * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.w)), _548);
    uint2 _601 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _603 = _601.x;
    uint _614 = ((uint(_161.y * float(_601.y)) * _603) + uint(_161.x * float(_603))) * 8u;
    float3 _618;
    _618 = float3(fast::clamp((((_549 + dot(_156, CBPerViewGlobal.CV_SunLightDir.xyz)) * 0.5) + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold.y) / (_553 * _553), 0.0, 1.0)) * _544;
    float3 _619;
    float _622;
    int _624;
    uint _626;
    uint _628;
    int _631;
    float _621 = 0.0;
    int _623 = -1;
    uint _625 = Fwd_TileLightMask._m0[_614];
    uint _627 = 0u;
    for (;;)
    {
        _631 = _623;
        _626 = _625;
        _628 = _627;
        int _632;
        uint _634;
        uint _635;
        for (;;)
        {
            if (_628 < 8u)
            {
                _632 = int(spvFindLSB(_626 & uint((_631 < 31) ? (~((1 << ((_631 + 1) & 31)) - 1)) : 0)));
                if (_632 >= 0)
                {
                    _624 = _632;
                    break;
                }
                _635 = _628 + 1u;
                _634 = Fwd_TileLightMask._m0[_635 + _614];
                _631 = _632;
                _626 = _634;
                _628 = _635;
                continue;
            }
            else
            {
                _624 = _631;
                break;
            }
        }
        uint _656 = uint(_624) + (_628 * 32u);
        int _659 = int(Fwd_TiledLightsShadeInfo._m0[_656].lightType);
        if ((_624 < 0) || (_659 > 4))
        {
            break;
        }
        if (((_659 == 1) && (_621 < 1.0)) && true)
        {
            float3 _719 = Fwd_TiledLightsShadeInfo._m0[_656].posRad.xyz - _244;
            float _723 = dot(Fwd_TiledLightsShadeInfo._m0[_656].projectorMatrix[0u].xyz, _719);
            float _727 = dot(Fwd_TiledLightsShadeInfo._m0[_656].projectorMatrix[1u].xyz, _719);
            float _731 = dot(Fwd_TiledLightsShadeInfo._m0[_656].projectorMatrix[2u].xyz, _719);
            float3 _732 = float3(_723, _727, _731);
            float3 _799;
            float _800;
            if (((abs(_723) < 1.0) && (abs(_727) < 1.0)) && (abs(_731) < 1.0))
            {
                float3 _743 = _732 * _732;
                float3 _744 = _743.yzx;
                float3 _745 = _743.zxy;
                float3 _758 = (_732 * sqrt((float3(1.0) - ((_744 + _745) * 0.5)) + ((_744 * _745) * 0.3333333432674407958984375))) * 1.0;
                float _764 = fast::clamp(fast::clamp(1.0 + dot(_758, -_758), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_656].attenuationParams)[1], 0.0, 1.0);
                float _778 = (1.0 - _621) * (((_764 * _764) * (3.0 - (2.0 * _764))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_656].attenuationParams)[0]);
                float4 _784 = float4(_197, float(Fwd_TiledLightsShadeInfo._m0[_656].resIndex & 65535u));
                _799 = _618 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _784.xyz, uint(rint(_784.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_656].resIndex >> 16u) & 255u))).xyz).xyz * (Fwd_TiledLightsShadeInfo._m0[_656].color.xyz * _778)) * 1.0);
                _800 = _621 + _778;
            }
            else
            {
                _799 = _618;
                _800 = _621;
            }
            _619 = _799;
            _622 = _800;
        }
        else
        {
            _619 = _618;
            _622 = _621;
        }
        _618 = _619;
        _621 = _622;
        _623 = _624;
        _625 = _626;
        _627 = _628;
        continue;
    }
    float4 _669 = float4((_618 * _167) + ((((precise::min(float3(_171.xyz) * PER_MATERIAL.MatSpecColor.xyz, float3(0.04500000178813934326171875)) * powr(sqrt(precise::max(1.0 - (_565 * _565), 0.00999999977648258209228515625)), exp2((10.0 * _182) + 1.0))) + ((PER_MATERIAL.SecondaryHighlightColor.xyz * powr(sqrt(precise::max(1.0 - (_582 * _582), 0.00999999977648258209228515625)), exp2((10.0 * precise::max(_182 / PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.z, 0.4000000059604644775390625)) + 1.0))) * _167)) * fast::clamp(_549, 0.0, 1.0)) * _544), _236);
    float _704 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _805;
    if (abs(_704) > 0.00999999977648258209228515625)
    {
        _805 = (exp(_704 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _704;
    }
    else
    {
        _805 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _806 = length(in.in_var_TEXCOORD3.xyz);
    float _816 = fast::clamp((_806 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _826 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_805 * (_806 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_816 * (2.0 - _816)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _830 = fast::clamp((_244.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _855 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_830 * (2.0 - _830)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_806 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_545, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _826).xyz, _669.xyz, float3(fast::clamp(_826, 0.0, 1.0)));
    float4 _856 = float4(_855.x, _855.y, _855.z, _669.w);
    float4 _857 = float4(0.0);
    _857.w = _236;
    _856.w = (_236 > PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold.w) ? (-(gl_FragCoord.w * CBPerViewGlobal.CV_NearFarClipDist.w)) : 1.0;
    out.out_var_SV_Target0 = _856;
    out.out_var_SV_Target1 = _857;
    return out;
}

