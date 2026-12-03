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

constant float3 _141 = {};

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

fragment HairPS_out HairPS(HairPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], depth2d<float> Fwd_ShadowMap0 [[texture(0)]], depth2d<float> Fwd_ShadowPool [[texture(1)]], texture2d<float> specularTex [[texture(2)]], texture2d<float> Fwd_CloudShadowMap [[texture(3)]], depth2d<float> Fwd_ShadowMap1 [[texture(4)]], texture2d<float> normalsTex [[texture(5)]], texture2d<float> Fwd_ShadowNoise [[texture(6)]], depth2d<float> Fwd_ShadowMap3 [[texture(7)]], texture2d<float> Fwd_SceneDepth [[texture(8)]], texture2d_array<float> Fwd_SpotTexArray [[texture(9)]], depth2d<float> Fwd_ShadowMap2 [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssPointWrap [[sampler(1)]], sampler ssFwdComparison [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]], float4 gl_FragCoord [[position]])
{
    HairPS_out out = {};
    float4 _152 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _157 = fast::clamp(_152.w * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.y, 0.0, 1.0);
    float3 _163 = cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w;
    float2 _168 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
    float3 _174 = _152.xyz * PER_MATERIAL.MatDifColor.xyz;
    float4 _178 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _189 = fast::clamp(PER_MATERIAL.MatSpecColor.w, 0.5, 0.89999997615814208984375);
    float4 _193 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _194 = float3(_193.y, _193.x, _141.z);
    float2 _195 = _193.yx;
    _194.z = sqrt(fast::clamp(1.0 + dot(_195, -_195), 0.0, 1.0));
    float3 _204 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, _163) * _194);
    float3 _205 = fast::normalize(in.in_var_TEXCOORD2.xyz);
    float3 _211 = fast::normalize(in.in_var_TEXCOORD2.xyz + ((_204 * in.in_var_TEXCOORD1.w) * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.w));
    float _243;
    if (PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x > 0.0)
    {
        float2 _223 = precise::max(precise::min(_168 * CBPerViewGlobal.CV_ScreenSize.xy, CBPerViewGlobal.CV_ScreenSize.xy - float2(1.0)), float2(0.0));
        _243 = _157 * fast::clamp(mix(1.0, fast::clamp(abs(in.in_var_TEXCOORD4.w - (Fwd_SceneDepth.read(uint2(int3(int(_223.x), int(_223.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y)) * 100.0, 0.0, 1.0), PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x), 0.0, 1.0);
    }
    else
    {
        _243 = _157;
    }
    float3 _251 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _282 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _509;
    if (_282 != 0u)
    {
        float4 _292 = float4(_251, 1.0);
        float4 _294 = _292 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _300 = _294.xy / float2(_294.w);
        float _397;
        bool _398;
        do
        {
            float _305 = (_294.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _306 = _300.x;
            float _310 = _300.y;
            if (((((_306 >= 0.0) && (_306 <= 1.0)) && (_310 >= 0.0)) && (_310 <= 1.0)) && (_305 <= 1.0))
            {
                float _396;
                if (false || ((_282 & 16u) != 0u))
                {
                    _396 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _300.xy, _305, level(0.0));
                }
                else
                {
                    float2 _331 = Fwd_ShadowNoise.sample(ssPointWrap, ((_300 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)), level(0.0)).xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _333 = _331.y;
                    float4 _335 = float4(_331.x, -_333, _333, _331.x);
                    float _337;
                    _337 = 0.0;
                    for (int _340 = 0; float(_340) < 8.0; )
                    {
                        float4 _349 = _335.zwxy;
                        float4 _353 = _300.xyxy;
                        float4 _354 = _353 + ((_335 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_340].xxww) + (_349 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_340].yyzz));
                        float2 _367 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_354.xy, _305).xy, _305, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_354.zw, _305).xy, _305, level(0.0)));
                        int _368 = _340 + 1;
                        float4 _376 = _353 + ((_335 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_368].xxww) + (_349 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_368].yyzz));
                        float2 _389 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_376.xy, _305).xy, _305, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_376.zw, _305).xy, _305, level(0.0)));
                        _337 += dot(float4(_367.x, _367.y, _389.x, _389.y), float4(0.0625));
                        _340 += 2;
                        continue;
                    }
                    _396 = powr(_337, 2.0);
                }
                _397 = _396;
                _398 = true;
                break;
            }
            _397 = 1.0;
            _398 = false;
            break;
        } while(false);
        float _508;
        if ((!_398) && ((_282 & 2u) != 0u))
        {
            float4 _406 = _292 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _433;
            bool _434;
            do
            {
                float2 _415 = _406.xy / float2(_406.w);
                float _416 = (_406.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _417 = _415.x;
                float _421 = _415.y;
                if (((((_417 >= 0.0) && (_417 <= 1.0)) && (_421 >= 0.0)) && (_421 <= 1.0)) && (_416 <= 1.0))
                {
                    _433 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _415.xy, _416, level(0.0));
                    _434 = true;
                    break;
                }
                _433 = 1.0;
                _434 = false;
                break;
            } while(false);
            float _507;
            if ((!_434) && ((_282 & 4u) != 0u))
            {
                float4 _442 = _292 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _469;
                bool _470;
                do
                {
                    float2 _451 = _442.xy / float2(_442.w);
                    float _452 = (_442.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _453 = _451.x;
                    float _457 = _451.y;
                    if (((((_453 >= 0.0) && (_453 <= 1.0)) && (_457 >= 0.0)) && (_457 <= 1.0)) && (_452 <= 1.0))
                    {
                        _469 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _451.xy, _452, level(0.0));
                        _470 = true;
                        break;
                    }
                    _469 = 1.0;
                    _470 = false;
                    break;
                } while(false);
                float _506;
                if ((!_470) && ((_282 & 8u) != 0u))
                {
                    float4 _478 = _292 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _505;
                    do
                    {
                        float2 _487 = _478.xy / float2(_478.w);
                        float _488 = (_478.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _489 = _487.x;
                        float _493 = _487.y;
                        if (((((_489 >= 0.0) && (_489 <= 1.0)) && (_493 >= 0.0)) && (_493 <= 1.0)) && (_488 <= 1.0))
                        {
                            _505 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _487.xy, _488, level(0.0));
                            break;
                        }
                        _505 = 1.0;
                        break;
                    } while(false);
                    _506 = _505;
                }
                else
                {
                    _506 = _469;
                }
                _507 = _506;
            }
            else
            {
                _507 = _433;
            }
            _508 = _507;
        }
        else
        {
            _508 = _397;
        }
        _509 = _508;
    }
    else
    {
        _509 = 1.0;
    }
    float _544;
    if (true && ((_282 & 32u) != 0u))
    {
        float _538 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_251.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_251.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _544 = _509 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _538) : _538);
    }
    else
    {
        _544 = _509;
    }
    float3 _551 = CBPerViewGlobal.CV_SunColor.xyz * _544;
    float3 _552 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _553 = -_552;
    float3 _555 = fast::normalize(_553 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _556 = dot(_204, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _560 = 1.0 + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold.y;
    float _564 = _560 * _560;
    float3 _568 = precise::min(float3(_178.xyz) * PER_MATERIAL.MatSpecColor.xyz, float3(0.04500000178813934326171875));
    float _571 = exp2((10.0 * _189) + 1.0);
    float _572 = dot(_205, _555);
    float _588 = exp2((10.0 * precise::max(_189 / PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.z, 0.4000000059604644775390625)) + 1.0);
    float _589 = dot(_211, _555);
    uint2 _609 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _611 = _609.x;
    uint _622 = ((uint(_168.y * float(_609.y)) * _611) + uint(_168.x * float(_611))) * 8u;
    float3 _626;
    _626 = float3(fast::clamp((((_556 + dot(_163, CBPerViewGlobal.CV_SunLightDir.xyz)) * 0.5) + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold.y) / _564, 0.0, 1.0)) * _551;
    float3 _627;
    float _630;
    int _632;
    uint _634;
    uint _636;
    int _639;
    float _629 = 0.0;
    int _631 = -1;
    uint _633 = Fwd_TileLightMask._m0[_622];
    uint _635 = 0u;
    for (;;)
    {
        _639 = _631;
        _634 = _633;
        _636 = _635;
        int _640;
        uint _642;
        uint _643;
        for (;;)
        {
            if (_636 < 8u)
            {
                _640 = int(spvFindLSB(_634 & uint((_639 < 31) ? (~((1 << ((_639 + 1) & 31)) - 1)) : 0)));
                if (_640 >= 0)
                {
                    _632 = _640;
                    break;
                }
                _643 = _636 + 1u;
                _642 = Fwd_TileLightMask._m0[_643 + _622];
                _639 = _640;
                _634 = _642;
                _636 = _643;
                continue;
            }
            else
            {
                _632 = _639;
                break;
            }
        }
        uint _664 = uint(_632) + (_636 * 32u);
        int _667 = int(Fwd_TiledLightsShadeInfo._m0[_664].lightType);
        if ((_632 < 0) || (_667 > 4))
        {
            break;
        }
        if (((_667 == 1) && (_629 < 1.0)) && true)
        {
            float3 _682 = Fwd_TiledLightsShadeInfo._m0[_664].posRad.xyz - _251;
            float _686 = dot(Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[0u].xyz, _682);
            float _690 = dot(Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[1u].xyz, _682);
            float _694 = dot(Fwd_TiledLightsShadeInfo._m0[_664].projectorMatrix[2u].xyz, _682);
            float3 _695 = float3(_686, _690, _694);
            float3 _762;
            float _763;
            if (((abs(_686) < 1.0) && (abs(_690) < 1.0)) && (abs(_694) < 1.0))
            {
                float3 _706 = _695 * _695;
                float3 _707 = _706.yzx;
                float3 _708 = _706.zxy;
                float3 _721 = (_695 * sqrt((float3(1.0) - ((_707 + _708) * 0.5)) + ((_707 * _708) * 0.3333333432674407958984375))) * 1.0;
                float _727 = fast::clamp(fast::clamp(1.0 + dot(_721, -_721), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_664].attenuationParams)[1], 0.0, 1.0);
                float _741 = (1.0 - _629) * (((_727 * _727) * (3.0 - (2.0 * _727))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_664].attenuationParams)[0]);
                float4 _747 = float4(_204, float(Fwd_TiledLightsShadeInfo._m0[_664].resIndex & 65535u));
                _762 = _626 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _747.xyz, uint(rint(_747.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_664].resIndex >> 16u) & 255u))).xyz).xyz * (Fwd_TiledLightsShadeInfo._m0[_664].color.xyz * _741)) * 1.0);
                _763 = _629 + _741;
            }
            else
            {
                _762 = _626;
                _763 = _629;
            }
            _627 = _762;
            _630 = _763;
        }
        else
        {
            _627 = _626;
            _630 = _629;
        }
        _626 = _627;
        _629 = _630;
        _631 = _632;
        _633 = _634;
        _635 = _636;
        continue;
    }
    float3 _767;
    float3 _769;
    _767 = (((_568 * powr(sqrt(precise::max(1.0 - (_572 * _572), 0.00999999977648258209228515625)), _571)) + ((PER_MATERIAL.SecondaryHighlightColor.xyz * powr(sqrt(precise::max(1.0 - (_589 * _589), 0.00999999977648258209228515625)), _588)) * _174)) * fast::clamp(_556, 0.0, 1.0)) * _551;
    _769 = _626;
    uint _765;
    float3 _768;
    float3 _770;
    uint _772;
    int _774;
    uint _764 = _634;
    uint _771 = _636;
    int _773 = _632;
    for (;;)
    {
        if (_773 < 0)
        {
            break;
        }
        uint _827 = uint(_773) + (_771 * 32u);
        int _830 = int(Fwd_TiledLightsShadeInfo._m0[_827].lightType);
        float3 _834 = Fwd_TiledLightsShadeInfo._m0[_827].posRad.xyz - _251;
        float _837 = length(_834);
        if ((true && (_830 > 4)) && (_837 < Fwd_TiledLightsShadeInfo._m0[_827].posRad.w))
        {
            float3 _843 = fast::normalize(_834);
            float _852 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_827].posRad.w - _837) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_827].posRad.w), 0.0, 1.0);
            float _856 = 1.0 + (precise::max(_837 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_827].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_827].attenuationParams)[0]);
            float _859 = (_852 * _852) / (_856 * _856);
            float3 _860 = Fwd_TiledLightsShadeInfo._m0[_827].color.xyz * _859;
            float3 _957;
            bool _958;
            bool _959;
            if (_830 == 6)
            {
                float3 _954;
                bool _955;
                bool _956;
                if (_859 > 0.0)
                {
                    float4 _918 = float4(_251, 1.0) * Fwd_TiledLightsShadeInfo._m0[_827].projectorMatrix;
                    float _919 = _918.w;
                    float2 _922 = _918.xy / float2(_919);
                    float _924 = _922.x;
                    float _925 = _922.y;
                    bool _931 = ((_919 < 0.0) || (precise::min(_924, _925) < 0.0)) || (precise::max(_924, _925) > 1.0);
                    float3 _948;
                    if (_931)
                    {
                        _948 = _860;
                    }
                    else
                    {
                        float3 _942 = float3(_924, _925, float(Fwd_TiledLightsShadeInfo._m0[_827].resIndex & 65535u));
                        _948 = _860 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _942.xy, uint(rint(_942.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_827].resIndex >> 16u) & 255u))).xxx;
                    }
                    _954 = _948;
                    _955 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_827].shadowParams)[0] > 0.0) ? true : false;
                    _956 = _931 ? true : false;
                }
                else
                {
                    _954 = _860;
                    _955 = false;
                    _956 = false;
                }
                _957 = _954;
                _958 = _955;
                _959 = _956;
            }
            else
            {
                bool _865 = _830 == 7;
                bool _907;
                if (_865)
                {
                    float3 _868 = abs(_834);
                    float _869 = _868.x;
                    float _870 = _868.y;
                    float _872 = _868.z;
                    _907 = Fwd_TiledLightsShadeInfo._m0[_827].resIndex != uint((((int(_869 > _870) * int(_869 > _872)) * int(_834.x == _869)) + ((int(_869 <= _870) * int(_870 > _872)) * (2 + int(_834.y == _870)))) + ((int(_869 <= _872) * int(_870 <= _872)) * (4 + int(_834.z == _872))));
                }
                else
                {
                    _907 = false;
                }
                _957 = _860;
                _958 = _865 ? true : false;
                _959 = _907;
            }
            float3 _1018;
            float3 _1019;
            if (!_959)
            {
                float _984;
                if (_958)
                {
                    float4 _971 = float4(_251, 1.0) * Fwd_TiledLightsShadeInfo._m0[_827].shadowMatrix;
                    _984 = Fwd_ShadowPool.sample_compare(ssFwdComparison, (_971.xy / float2(_971.w)).xy, _971.z - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_827].shadowParams)[1], level(0.0));
                }
                else
                {
                    _984 = 1.0;
                }
                float3 _985 = _957 * _984;
                float3 _987 = fast::normalize(_553 + _843);
                float _988 = dot(_204, _843);
                float _996 = dot(_205, _987);
                float _1003 = dot(_211, _987);
                _1018 = _767 + ((((_568 * powr(sqrt(precise::max(1.0 - (_996 * _996), 0.00999999977648258209228515625)), _571)) + ((PER_MATERIAL.SecondaryHighlightColor.xyz * powr(sqrt(precise::max(1.0 - (_1003 * _1003), 0.00999999977648258209228515625)), _588)) * _174)) * fast::clamp(_988, 0.0, 1.0)) * _985);
                _1019 = _769 + (float3(fast::clamp((((_988 + dot(_163, _843)) * 0.5) + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold.y) / _564, 0.0, 1.0)) * _985);
            }
            else
            {
                _1018 = _767;
                _1019 = _769;
            }
            _768 = _1018;
            _770 = _1019;
        }
        else
        {
            _768 = _767;
            _770 = _769;
        }
        _765 = _764;
        _772 = _771;
        int _1022;
        uint _1024;
        uint _1025;
        int _1021 = _773;
        for (;;)
        {
            if (_772 < 8u)
            {
                _1022 = int(spvFindLSB(_765 & uint((_1021 < 31) ? (~((1 << ((_1021 + 1) & 31)) - 1)) : 0)));
                if (_1022 >= 0)
                {
                    _774 = _1022;
                    break;
                }
                _1025 = _772 + 1u;
                _1024 = Fwd_TileLightMask._m0[_1025 + _622];
                _1021 = _1022;
                _765 = _1024;
                _772 = _1025;
                continue;
            }
            else
            {
                _774 = _1021;
                break;
            }
        }
        _764 = _765;
        _767 = _768;
        _769 = _770;
        _771 = _772;
        _773 = _774;
        continue;
    }
    float4 _784 = float4((_769 * _174) + _767, _243);
    float _819 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _1048;
    if (abs(_819) > 0.00999999977648258209228515625)
    {
        _1048 = (exp(_819 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _819;
    }
    else
    {
        _1048 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _1049 = length(in.in_var_TEXCOORD3.xyz);
    float _1059 = fast::clamp((_1049 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _1069 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1048 * (_1049 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1059 * (2.0 - _1059)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _1073 = fast::clamp((_251.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _1098 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1073 * (2.0 - _1073)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1049 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_552, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1069).xyz, _784.xyz, float3(fast::clamp(_1069, 0.0, 1.0)));
    float4 _1099 = float4(_1098.x, _1098.y, _1098.z, _784.w);
    float4 _1100 = float4(0.0);
    _1100.w = _243;
    _1099.w = (_243 > PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold.w) ? (-(gl_FragCoord.w * CBPerViewGlobal.CV_NearFarClipDist.w)) : 1.0;
    out.out_var_SV_Target0 = _1099;
    out.out_var_SV_Target1 = _1100;
    return out;
}

