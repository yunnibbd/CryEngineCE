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

constant float3 _135 = {};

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
    float4 _147 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _152 = fast::clamp(_147.w * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.y, 0.0, 1.0);
    float3 _158 = cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w;
    float2 _163 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
    float3 _169 = _147.xyz * PER_MATERIAL.MatDifColor.xyz;
    float4 _173 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _184 = fast::clamp(PER_MATERIAL.MatSpecColor.w, 0.5, 0.89999997615814208984375);
    float4 _188 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _189 = float3(_188.y, _188.x, _135.z);
    float2 _190 = _188.yx;
    _189.z = sqrt(fast::clamp(1.0 + dot(_190, -_190), 0.0, 1.0));
    float3 _199 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, _158) * _189);
    float _238;
    if (PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x > 0.0)
    {
        float2 _218 = precise::max(precise::min(_163 * CBPerViewGlobal.CV_ScreenSize.xy, CBPerViewGlobal.CV_ScreenSize.xy - float2(1.0)), float2(0.0));
        _238 = _152 * fast::clamp(mix(1.0, fast::clamp(abs(in.in_var_TEXCOORD4.w - (Fwd_SceneDepth.read(uint2(int3(int(_218.x), int(_218.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y)) * 100.0, 0.0, 1.0), PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x), 0.0, 1.0);
    }
    else
    {
        _238 = _152;
    }
    float3 _246 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _277 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _501;
    if (_277 != 0u)
    {
        float4 _287 = float4(_246, 1.0);
        float4 _289 = _287 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _295 = _289.xy / float2(_289.w);
        float _389;
        bool _390;
        do
        {
            float _300 = (_289.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _301 = _295.x;
            float _305 = _295.y;
            if (((((_301 >= 0.0) && (_301 <= 1.0)) && (_305 >= 0.0)) && (_305 <= 1.0)) && (_300 <= 1.0))
            {
                float _388;
                if (false || ((_277 & 16u) != 0u))
                {
                    _388 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _295.xy, _300, level(0.0));
                }
                else
                {
                    float2 _323 = Fwd_ShadowNoise.sample(ssPointWrap, ((_295 * 1000.0) * 16.5), level(0.0)).xy * (float2(1.10000002384185791015625) * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _325 = _323.y;
                    float4 _327 = float4(_323.x, -_325, _325, _323.x);
                    float _329;
                    _329 = 0.0;
                    for (int _332 = 0; float(_332) < 2.0; )
                    {
                        float4 _341 = _327.zwxy;
                        float4 _345 = _295.xyxy;
                        float4 _346 = _345 + ((_327 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_332].xxww) + (_341 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_332].yyzz));
                        float2 _359 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_346.xy, _300).xy, _300, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_346.zw, _300).xy, _300, level(0.0)));
                        int _360 = _332 + 1;
                        float4 _368 = _345 + ((_327 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_360].xxww) + (_341 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_360].yyzz));
                        float2 _381 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_368.xy, _300).xy, _300, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_368.zw, _300).xy, _300, level(0.0)));
                        _329 += dot(float4(_359.x, _359.y, _381.x, _381.y), float4(0.25));
                        _332 += 2;
                        continue;
                    }
                    _388 = powr(_329, 2.0);
                }
                _389 = _388;
                _390 = true;
                break;
            }
            _389 = 1.0;
            _390 = false;
            break;
        } while(false);
        float _500;
        if ((!_390) && ((_277 & 2u) != 0u))
        {
            float4 _398 = _287 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _425;
            bool _426;
            do
            {
                float2 _407 = _398.xy / float2(_398.w);
                float _408 = (_398.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _409 = _407.x;
                float _413 = _407.y;
                if (((((_409 >= 0.0) && (_409 <= 1.0)) && (_413 >= 0.0)) && (_413 <= 1.0)) && (_408 <= 1.0))
                {
                    _425 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _407.xy, _408, level(0.0));
                    _426 = true;
                    break;
                }
                _425 = 1.0;
                _426 = false;
                break;
            } while(false);
            float _499;
            if ((!_426) && ((_277 & 4u) != 0u))
            {
                float4 _434 = _287 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _461;
                bool _462;
                do
                {
                    float2 _443 = _434.xy / float2(_434.w);
                    float _444 = (_434.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _445 = _443.x;
                    float _449 = _443.y;
                    if (((((_445 >= 0.0) && (_445 <= 1.0)) && (_449 >= 0.0)) && (_449 <= 1.0)) && (_444 <= 1.0))
                    {
                        _461 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _443.xy, _444, level(0.0));
                        _462 = true;
                        break;
                    }
                    _461 = 1.0;
                    _462 = false;
                    break;
                } while(false);
                float _498;
                if ((!_462) && ((_277 & 8u) != 0u))
                {
                    float4 _470 = _287 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _497;
                    do
                    {
                        float2 _479 = _470.xy / float2(_470.w);
                        float _480 = (_470.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _481 = _479.x;
                        float _485 = _479.y;
                        if (((((_481 >= 0.0) && (_481 <= 1.0)) && (_485 >= 0.0)) && (_485 <= 1.0)) && (_480 <= 1.0))
                        {
                            _497 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _479.xy, _480, level(0.0));
                            break;
                        }
                        _497 = 1.0;
                        break;
                    } while(false);
                    _498 = _497;
                }
                else
                {
                    _498 = _461;
                }
                _499 = _498;
            }
            else
            {
                _499 = _425;
            }
            _500 = _499;
        }
        else
        {
            _500 = _389;
        }
        _501 = _500;
    }
    else
    {
        _501 = 1.0;
    }
    float _536;
    if (true && ((_277 & 32u) != 0u))
    {
        float _530 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_246.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_246.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _536 = _501 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _530) : _530);
    }
    else
    {
        _536 = _501;
    }
    float3 _543 = CBPerViewGlobal.CV_SunColor.xyz * _536;
    float3 _544 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _547 = fast::normalize((-_544) + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _548 = dot(_199, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _552 = 1.0 + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold.y;
    float _564 = dot(fast::normalize(in.in_var_TEXCOORD2.xyz), _547);
    float _581 = dot(fast::normalize(in.in_var_TEXCOORD2.xyz + ((_199 * in.in_var_TEXCOORD1.w) * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.w)), _547);
    uint2 _600 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _602 = _600.x;
    uint _613 = ((uint(_163.y * float(_600.y)) * _602) + uint(_163.x * float(_602))) * 8u;
    float3 _617;
    _617 = float3(fast::clamp((((_548 + dot(_158, CBPerViewGlobal.CV_SunLightDir.xyz)) * 0.5) + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold.y) / (_552 * _552), 0.0, 1.0)) * _543;
    float3 _618;
    float _621;
    int _623;
    uint _625;
    uint _627;
    int _630;
    float _620 = 0.0;
    int _622 = -1;
    uint _624 = Fwd_TileLightMask._m0[_613];
    uint _626 = 0u;
    for (;;)
    {
        _630 = _622;
        _625 = _624;
        _627 = _626;
        int _631;
        uint _633;
        uint _634;
        for (;;)
        {
            if (_627 < 8u)
            {
                _631 = int(spvFindLSB(_625 & uint((_630 < 31) ? (~((1 << ((_630 + 1) & 31)) - 1)) : 0)));
                if (_631 >= 0)
                {
                    _623 = _631;
                    break;
                }
                _634 = _627 + 1u;
                _633 = Fwd_TileLightMask._m0[_634 + _613];
                _630 = _631;
                _625 = _633;
                _627 = _634;
                continue;
            }
            else
            {
                _623 = _630;
                break;
            }
        }
        uint _655 = uint(_623) + (_627 * 32u);
        int _658 = int(Fwd_TiledLightsShadeInfo._m0[_655].lightType);
        if ((_623 < 0) || (_658 > 4))
        {
            break;
        }
        if (((_658 == 1) && (_620 < 1.0)) && true)
        {
            float3 _718 = Fwd_TiledLightsShadeInfo._m0[_655].posRad.xyz - _246;
            float _722 = dot(Fwd_TiledLightsShadeInfo._m0[_655].projectorMatrix[0u].xyz, _718);
            float _726 = dot(Fwd_TiledLightsShadeInfo._m0[_655].projectorMatrix[1u].xyz, _718);
            float _730 = dot(Fwd_TiledLightsShadeInfo._m0[_655].projectorMatrix[2u].xyz, _718);
            float3 _731 = float3(_722, _726, _730);
            float3 _798;
            float _799;
            if (((abs(_722) < 1.0) && (abs(_726) < 1.0)) && (abs(_730) < 1.0))
            {
                float3 _742 = _731 * _731;
                float3 _743 = _742.yzx;
                float3 _744 = _742.zxy;
                float3 _757 = (_731 * sqrt((float3(1.0) - ((_743 + _744) * 0.5)) + ((_743 * _744) * 0.3333333432674407958984375))) * 1.0;
                float _763 = fast::clamp(fast::clamp(1.0 + dot(_757, -_757), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_655].attenuationParams)[1], 0.0, 1.0);
                float _777 = (1.0 - _620) * (((_763 * _763) * (3.0 - (2.0 * _763))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_655].attenuationParams)[0]);
                float4 _783 = float4(_199, float(Fwd_TiledLightsShadeInfo._m0[_655].resIndex & 65535u));
                _798 = _617 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _783.xyz, uint(rint(_783.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_655].resIndex >> 16u) & 255u))).xyz).xyz * (Fwd_TiledLightsShadeInfo._m0[_655].color.xyz * _777)) * 1.0);
                _799 = _620 + _777;
            }
            else
            {
                _798 = _617;
                _799 = _620;
            }
            _618 = _798;
            _621 = _799;
        }
        else
        {
            _618 = _617;
            _621 = _620;
        }
        _617 = _618;
        _620 = _621;
        _622 = _623;
        _624 = _625;
        _626 = _627;
        continue;
    }
    float4 _668 = float4((_617 * _169) + ((((precise::min(float3(_173.xyz) * PER_MATERIAL.MatSpecColor.xyz, float3(0.04500000178813934326171875)) * powr(sqrt(precise::max(1.0 - (_564 * _564), 0.00999999977648258209228515625)), exp2((10.0 * _184) + 1.0))) + ((PER_MATERIAL.SecondaryHighlightColor.xyz * powr(sqrt(precise::max(1.0 - (_581 * _581), 0.00999999977648258209228515625)), exp2((10.0 * precise::max(_184 / PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.z, 0.4000000059604644775390625)) + 1.0))) * _169)) * fast::clamp(_548, 0.0, 1.0)) * _543), _238);
    float _703 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _804;
    if (abs(_703) > 0.00999999977648258209228515625)
    {
        _804 = (exp(_703 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _703;
    }
    else
    {
        _804 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _805 = length(in.in_var_TEXCOORD3.xyz);
    float _815 = fast::clamp((_805 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _825 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_804 * (_805 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_815 * (2.0 - _815)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _829 = fast::clamp((_246.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _854 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_829 * (2.0 - _829)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_805 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_544, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _825).xyz, _668.xyz, float3(fast::clamp(_825, 0.0, 1.0)));
    float4 _855 = float4(_854.x, _854.y, _854.z, _668.w);
    float4 _856 = float4(0.0);
    _856.w = _238;
    _855.w = (_238 > PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold.w) ? (-(gl_FragCoord.w * CBPerViewGlobal.CV_NearFarClipDist.w)) : 1.0;
    out.out_var_SV_Target0 = _855;
    out.out_var_SV_Target1 = _856;
    return out;
}

