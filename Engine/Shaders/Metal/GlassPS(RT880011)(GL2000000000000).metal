#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
};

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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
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

constant float3 _204 = {};

constant spvUnsafeArray<float, 4> _184 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _185 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _186 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _187 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _188 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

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

fragment GlassPS_out GlassPS(GlassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> Fwd_SceneTarget [[texture(0)]], depth2d<float> Fwd_ShadowMap0 [[texture(1)]], depth2d<float> Fwd_ShadowPool [[texture(2)]], texture2d<float> LTCTex_2 [[texture(3)]], texture2d<float> tintTex [[texture(4)]], texture2d<float> Fwd_CloudShadowMap [[texture(5)]], depth2d<float> Fwd_ShadowMap1 [[texture(6)]], texture2d<float> normalsTex [[texture(7)]], texture2d<float> smoothnessTex [[texture(8)]], texture2d<float> Fwd_ShadowNoise [[texture(9)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(10)]], texture2d<float> LTCTex_1 [[texture(11)]], depth2d<float> Fwd_ShadowMap3 [[texture(12)]], texture2d<float> Fwd_SceneDepth [[texture(13)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(14)]], texture2d_array<float> Fwd_SpotTexArray [[texture(15)]], depth2d<float> Fwd_ShadowMap2 [[texture(16)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(17)]], texture_buffer<uint> Fwd_TileLightMask [[texture(18)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssPointWrap [[sampler(3)]], sampler ssMaterialBilinearClamp [[sampler(4)]], sampler ssFwdComparison [[sampler(5)]], sampler ssMaterialAnisoHigh [[sampler(6)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    GlassPS_out out = {};
    float2 _218 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
    int2 _225 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_188[_225.y & 3][_225.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _245 = tintTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _246 = _245.xyz;
    float4 _250 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _252 = PER_MATERIAL.MatSpecColor.w * _250.x;
    float4 _268 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0_1_2_3BumpMapTile.w));
    float3 _269 = float3(_268.y, _268.x, _204.z);
    float2 _270 = _268.yx;
    _269.z = sqrt(fast::clamp(1.0 + dot(_270, -_270), 0.0, 1.0));
    float3 _278 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, (cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * (gl_FrontFacing ? 1.0 : (-1.0))) * _269);
    float3 _286 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _317 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _544;
    if (_317 != 0u)
    {
        float4 _327 = float4(_286, 1.0);
        float4 _329 = _327 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _335 = _329.xy / float2(_329.w);
        float _432;
        bool _433;
        do
        {
            float _340 = (_329.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _341 = _335.x;
            float _345 = _335.y;
            if (((((_341 >= 0.0) && (_341 <= 1.0)) && (_345 >= 0.0)) && (_345 <= 1.0)) && (_340 <= 1.0))
            {
                float _431;
                if (false || ((_317 & 16u) != 0u))
                {
                    _431 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _335.xy, _340, level(0.0));
                }
                else
                {
                    float4 _364 = Fwd_ShadowNoise.sample(ssPointWrap, ((_335 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)));
                    float2 _366 = _364.xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _368 = _366.y;
                    float4 _370 = float4(_366.x, -_368, _368, _366.x);
                    float _372;
                    _372 = 0.0;
                    for (int _375 = 0; float(_375) < 8.0; )
                    {
                        float4 _384 = _370.zwxy;
                        float4 _388 = _335.xyxy;
                        float4 _389 = _388 + ((_370 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_375].xxww) + (_384 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_375].yyzz));
                        float2 _402 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_389.xy, _340).xy, _340, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_389.zw, _340).xy, _340, level(0.0)));
                        int _403 = _375 + 1;
                        float4 _411 = _388 + ((_370 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_403].xxww) + (_384 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_403].yyzz));
                        float2 _424 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_411.xy, _340).xy, _340, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_411.zw, _340).xy, _340, level(0.0)));
                        _372 += dot(float4(_402.x, _402.y, _424.x, _424.y), float4(0.0625));
                        _375 += 2;
                        continue;
                    }
                    _431 = powr(_372, 2.0);
                }
                _432 = _431;
                _433 = true;
                break;
            }
            _432 = 1.0;
            _433 = false;
            break;
        } while(false);
        float _543;
        if ((!_433) && ((_317 & 2u) != 0u))
        {
            float4 _441 = _327 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _468;
            bool _469;
            do
            {
                float2 _450 = _441.xy / float2(_441.w);
                float _451 = (_441.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _452 = _450.x;
                float _456 = _450.y;
                if (((((_452 >= 0.0) && (_452 <= 1.0)) && (_456 >= 0.0)) && (_456 <= 1.0)) && (_451 <= 1.0))
                {
                    _468 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _450.xy, _451, level(0.0));
                    _469 = true;
                    break;
                }
                _468 = 1.0;
                _469 = false;
                break;
            } while(false);
            float _542;
            if ((!_469) && ((_317 & 4u) != 0u))
            {
                float4 _477 = _327 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _504;
                bool _505;
                do
                {
                    float2 _486 = _477.xy / float2(_477.w);
                    float _487 = (_477.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _488 = _486.x;
                    float _492 = _486.y;
                    if (((((_488 >= 0.0) && (_488 <= 1.0)) && (_492 >= 0.0)) && (_492 <= 1.0)) && (_487 <= 1.0))
                    {
                        _504 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _486.xy, _487, level(0.0));
                        _505 = true;
                        break;
                    }
                    _504 = 1.0;
                    _505 = false;
                    break;
                } while(false);
                float _541;
                if ((!_505) && ((_317 & 8u) != 0u))
                {
                    float4 _513 = _327 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _540;
                    do
                    {
                        float2 _522 = _513.xy / float2(_513.w);
                        float _523 = (_513.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _524 = _522.x;
                        float _528 = _522.y;
                        if (((((_524 >= 0.0) && (_524 <= 1.0)) && (_528 >= 0.0)) && (_528 <= 1.0)) && (_523 <= 1.0))
                        {
                            _540 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _522.xy, _523, level(0.0));
                            break;
                        }
                        _540 = 1.0;
                        break;
                    } while(false);
                    _541 = _540;
                }
                else
                {
                    _541 = _504;
                }
                _542 = _541;
            }
            else
            {
                _542 = _468;
            }
            _543 = _542;
        }
        else
        {
            _543 = _432;
        }
        _544 = _543;
    }
    else
    {
        _544 = 1.0;
    }
    float _579;
    if (true && ((_317 & 32u) != 0u))
    {
        float _573 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_286.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_286.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _579 = _544 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _573) : _573);
    }
    else
    {
        _579 = _544;
    }
    float _587 = dot(_278, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _596 = fast::clamp((PER_MATERIAL._0BumpScale_1BackLightScale_2_3.y * 2.0) - 1.0, 0.0, 1.0);
    float _599 = fast::clamp(_587, 0.0, 1.0);
    float3 _601 = ((CBPerViewGlobal.CV_SunColor.xyz * _579) * _599) * ((fast::clamp(0.1500000059604644775390625 - _587, 0.0, 1.0) * _596) + fast::clamp(_587 + 0.1500000059604644775390625, 0.0, 1.0));
    float3 _602 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _603 = -_602;
    float _604 = 1.0 - _252;
    float _605 = _604 * _604;
    float _606 = precise::max(_605, 0.001000000047497451305389404296875);
    float _607 = _606 * _606;
    float3 _609 = fast::normalize(_603 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _611 = fast::clamp(dot(_278, _609), 0.0, 1.0);
    float _615 = (((_611 * _607) - _611) * _611) + 1.0;
    float _618 = dot(_278, _603);
    float _619 = abs(_618);
    float _620 = _619 + 9.9999997473787516355514526367188e-06;
    float _626 = sqrt((((((-9.9999997473787516355514526367188e-06) - _619) * _607) + _620) * _620) + _607);
    float3 _641 = float3(fast::clamp(dot(_246, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    uint2 _657 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _659 = _657.x;
    uint _670 = ((uint(_218.y * float(_657.y)) * _659) + uint(_218.x * float(_659))) * 8u;
    float _672 = 6.0 - (_252 * 6.0);
    float4 _678 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(fast::clamp(dot(_603, _278), 0.0, 1.0), _252), level(0.0));
    float3 _681 = mix(_678.xxx, _678.yyy, _246);
    uint4 _683 = Fwd_TileLightMask.read(uint(_670));
    uint _684 = _683.x;
    float3 _686;
    float3 _689;
    _686 = (mix(_246, _641, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _609), 0.0, 1.0), 5.0))) * ((_607 / (_615 * _615)) * (0.5 / ((_599 * _626) + (_620 * sqrt(((((-_599) * _607) + _599) * _599) + _607)))))) * _601;
    _689 = _601;
    float3 _687;
    float3 _690;
    float _692;
    int _694;
    uint _696;
    uint _698;
    int _701;
    float _691 = 0.0;
    int _693 = -1;
    uint _695 = _684;
    uint _697 = 0u;
    for (;;)
    {
        _701 = _693;
        _696 = _695;
        _698 = _697;
        int _702;
        uint _704;
        uint _705;
        for (;;)
        {
            if (_698 < 8u)
            {
                _702 = int(spvFindLSB(_696 & uint((_701 < 31) ? (~((1 << ((_701 + 1) & 31)) - 1)) : 0)));
                if (_702 >= 0)
                {
                    _694 = _702;
                    break;
                }
                _705 = _698 + 1u;
                _704 = Fwd_TileLightMask.read(uint((_705 + _670))).x;
                _701 = _702;
                _696 = _704;
                _698 = _705;
                continue;
            }
            else
            {
                _694 = _701;
                break;
            }
        }
        uint _727 = uint(_694) + (_698 * 32u);
        int _730 = int(Fwd_TiledLightsShadeInfo._m0[_727].lightType);
        if ((_694 < 0) || (_730 > 4))
        {
            break;
        }
        if (((_730 == 1) && (_691 < 1.0)) && true)
        {
            float3 _745 = Fwd_TiledLightsShadeInfo._m0[_727].posRad.xyz - _286;
            float _749 = dot(Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[0u].xyz, _745);
            float _753 = dot(Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[1u].xyz, _745);
            float _757 = dot(Fwd_TiledLightsShadeInfo._m0[_727].projectorMatrix[2u].xyz, _745);
            float3 _758 = float3(_749, _753, _757);
            float3 _869;
            float3 _870;
            float _871;
            if (((abs(_749) < 1.0) && (abs(_753) < 1.0)) && (abs(_757) < 1.0))
            {
                float3 _769 = _758 * _758;
                float3 _770 = _769.yzx;
                float3 _771 = _769.zxy;
                float3 _784 = (_758 * sqrt((float3(1.0) - ((_770 + _771) * 0.5)) + ((_770 * _771) * 0.3333333432674407958984375))) * 1.0;
                float _790 = fast::clamp(fast::clamp(1.0 + dot(_784, -_784), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_727].attenuationParams)[1], 0.0, 1.0);
                float _806 = (1.0 - _691) * (((_790 * _790) * (3.0 - (2.0 * _790))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_727].attenuationParams)[0]);
                float _808 = float(Fwd_TiledLightsShadeInfo._m0[_727].resIndex & 65535u);
                float4 _812 = float4(_278, _808);
                float3 _822 = Fwd_TiledLightsShadeInfo._m0[_727].color.xyz * _806;
                float3 _833 = fast::normalize(reflect(_602, _278));
                float3 _839 = select((_745 + Fwd_TiledLightsShadeInfo._m0[_727].shadowMatrix[0u].xyz) / _833, (_745 + Fwd_TiledLightsShadeInfo._m0[_727].shadowMatrix[1u].xyz) / _833, _833 > float3(0.0));
                float4 _852 = float4((-_745) + (_833 * precise::min(precise::min(_839.x, _839.y), _839.z)), _808);
                float4 _856 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _852.xyz, uint(rint(_852.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_727].resIndex >> 24u) & 255u), _672)));
                _869 = _686 + ((((float3(_856.xyz) * _681).xyz * _822) * 1.0) * Fwd_TiledLightsShadeInfo._m0[_727].color.w);
                _870 = _689 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _812.xyz, uint(rint(_812.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_727].resIndex >> 16u) & 255u))).xyz).xyz * _822) * 1.0);
                _871 = _691 + _806;
            }
            else
            {
                _869 = _686;
                _870 = _689;
                _871 = _691;
            }
            _687 = _869;
            _690 = _870;
            _692 = _871;
        }
        else
        {
            _687 = _686;
            _690 = _689;
            _692 = _691;
        }
        _686 = _687;
        _689 = _690;
        _691 = _692;
        _693 = _694;
        _695 = _696;
        _697 = _698;
        continue;
    }
    float3 _875;
    float3 _877;
    _875 = _686;
    _877 = _689;
    uint _873;
    float3 _876;
    float3 _878;
    uint _880;
    int _882;
    uint _872 = _696;
    uint _879 = _698;
    int _881 = _694;
    for (;;)
    {
        if (_881 < 0)
        {
            break;
        }
        uint _980 = uint(_881) + (_879 * 32u);
        int _983 = int(Fwd_TiledLightsShadeInfo._m0[_980].lightType);
        float3 _987 = Fwd_TiledLightsShadeInfo._m0[_980].posRad.xyz - _286;
        float _990 = length(_987);
        if ((true && (_983 > 4)) && (_990 < Fwd_TiledLightsShadeInfo._m0[_980].posRad.w))
        {
            float3 _996 = fast::normalize(_987);
            float _1005 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_980].posRad.w - _990) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_980].posRad.w), 0.0, 1.0);
            float _1009 = 1.0 + (precise::max(_990 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_980].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_980].attenuationParams)[0]);
            float _1012 = (_1005 * _1005) / (_1009 * _1009);
            float3 _1013 = Fwd_TiledLightsShadeInfo._m0[_980].color.xyz * _1012;
            float3 _1110;
            bool _1111;
            bool _1112;
            if (_983 == 6)
            {
                float3 _1107;
                bool _1108;
                bool _1109;
                if (_1012 > 0.0)
                {
                    float4 _1071 = float4(_286, 1.0) * Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix;
                    float _1072 = _1071.w;
                    float2 _1075 = _1071.xy / float2(_1072);
                    float _1077 = _1075.x;
                    float _1078 = _1075.y;
                    bool _1084 = ((_1072 < 0.0) || (precise::min(_1077, _1078) < 0.0)) || (precise::max(_1077, _1078) > 1.0);
                    float3 _1101;
                    if (_1084)
                    {
                        _1101 = _1013;
                    }
                    else
                    {
                        float3 _1095 = float3(_1077, _1078, float(Fwd_TiledLightsShadeInfo._m0[_980].resIndex & 65535u));
                        _1101 = _1013 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _1095.xy, uint(rint(_1095.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_980].resIndex >> 16u) & 255u))).xxx;
                    }
                    _1107 = _1101;
                    _1108 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_980].shadowParams)[0] > 0.0) ? true : false;
                    _1109 = _1084 ? true : false;
                }
                else
                {
                    _1107 = _1013;
                    _1108 = false;
                    _1109 = false;
                }
                _1110 = _1107;
                _1111 = _1108;
                _1112 = _1109;
            }
            else
            {
                bool _1018 = _983 == 7;
                bool _1060;
                if (_1018)
                {
                    float3 _1021 = abs(_987);
                    float _1022 = _1021.x;
                    float _1023 = _1021.y;
                    float _1025 = _1021.z;
                    _1060 = Fwd_TiledLightsShadeInfo._m0[_980].resIndex != uint((((int(_1022 > _1023) * int(_1022 > _1025)) * int(_987.x == _1022)) + ((int(_1022 <= _1023) * int(_1023 > _1025)) * (2 + int(_987.y == _1023)))) + ((int(_1022 <= _1025) * int(_1023 <= _1025)) * (4 + int(_987.z == _1025))));
                }
                else
                {
                    _1060 = false;
                }
                _1110 = _1013;
                _1111 = _1018 ? true : false;
                _1112 = _1060;
            }
            float3 _2078;
            float3 _2079;
            if (!_1112)
            {
                float _1137;
                if (_1111)
                {
                    float4 _1124 = float4(_286, 1.0) * Fwd_TiledLightsShadeInfo._m0[_980].shadowMatrix;
                    _1137 = Fwd_ShadowPool.sample_compare(ssFwdComparison, (_1124.xy / float2(_1124.w)).xy, _1124.z - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_980].shadowParams)[1], level(0.0));
                }
                else
                {
                    _1137 = 1.0;
                }
                float _1144 = dot(_278, _996);
                float _1151 = fast::clamp(_1144, 0.0, 1.0);
                float3 _2074;
                float3 _2075;
                if (_983 == 8)
                {
                    float _1187 = float(Fwd_TiledLightsShadeInfo._m0[_980].resIndex & 65535u);
                    float3 _2072;
                    float3 _2073;
                    do
                    {
                        float3 _1194 = float3(Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[0].z);
                        float3 _1198 = float3(Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[1].z);
                        float3 _1202 = float3(Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[2].z);
                        float3 _1206 = float3(Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[3].z);
                        uint _1208 = uint(Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[0].w);
                        bool _1210 = Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[1].w != 0.0;
                        bool _1212 = Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[2].w != 0.0;
                        float3 _1222 = _1194 - in.in_var_TEXCOORD3.xyz;
                        bool _1224 = dot(_1222, cross(_1198 - _1194, _1206 - _1194)) < 0.0;
                        bool _1225 = !_1210;
                        if (_1224 && _1225)
                        {
                            _2072 = float3(0.0);
                            _2073 = float3(0.0);
                            break;
                        }
                        float _1230 = fast::clamp(_618, 0.0, 1.0);
                        float2 _1235 = (float2(precise::max(_605, 0.0199999995529651641845703125), sqrt(1.0 - _1230)) * 0.984375) + float2(0.0078125);
                        float4 _1239 = LTCTex_1.sample(SampStateTrilinearClamp, _1235, level(0.0));
                        float4 _1243 = LTCTex_2.sample(SampStateTrilinearClamp, _1235, level(0.0));
                        float3x3 _1250 = float3x3(float3(_1239.x, 0.0, _1239.z), float3(0.0, 1.0, 0.0), float3(_1239.y, 0.0, _1239.w));
                        float3 _1253 = fast::normalize(_603 - (_278 * _1230));
                        float3 _1254 = cross(_278, _1253);
                        float3 _2062;
                        float3 _2063;
                        if (_1208 == 1u)
                        {
                            float3x3 _1752 = float3x3(_1253, _1254, _278);
                            float3x3 _1753 = _1752 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1754 = _1222 * _1753;
                            float3 _1755 = _1198 - in.in_var_TEXCOORD3.xyz;
                            float3 _1756 = _1755 * _1753;
                            float3 _1757 = _1202 - in.in_var_TEXCOORD3.xyz;
                            float3 _1759 = _1206 - in.in_var_TEXCOORD3.xyz;
                            float3 _1760 = _1759 * _1753;
                            float3 _1803;
                            if (_1212)
                            {
                                float3 _1763 = _1756 - _1754;
                                float3 _1764 = _1760 - _1754;
                                float3 _1765 = cross(_1763, _1764);
                                float _1766 = dot(_1765, _1765);
                                float _1767 = dot(_1765, _1754);
                                float3 _1771 = ((_1765 * _1767) / float3(_1766)) - _1754;
                                float _1772 = dot(_1763, _1764);
                                float _1774 = 1.0 / dot(_1763, _1763);
                                float3 _1777 = _1764 - ((_1763 * _1772) * _1774);
                                float _1780 = dot(_1777, _1771) / dot(_1777, _1777);
                                float3 _1795 = float3(float2(0.125) + (float2((dot(_1763, _1771) * _1774) - ((_1772 * _1774) * _1780), _1780) * 0.75), _1187);
                                _1803 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1795.xy, uint(rint(_1795.z)), level(log(2048.0 * (abs(_1767) / powr(_1766, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1803 = float3(1.0);
                            }
                            float3 _1804 = fast::normalize(_1754);
                            float3 _1805 = fast::normalize(_1756);
                            float3 _1806 = fast::normalize(_1757 * _1753);
                            float3 _1807 = fast::normalize(_1760);
                            float _1808 = dot(_1804, _1805);
                            float _1809 = abs(_1808);
                            float _1817 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1809)) * _1809)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1809) * _1809));
                            float _1828 = dot(_1805, _1806);
                            float _1829 = abs(_1828);
                            float _1837 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1829)) * _1829)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1829) * _1829));
                            float _1849 = dot(_1806, _1807);
                            float _1850 = abs(_1849);
                            float _1858 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1850)) * _1850)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1850) * _1850));
                            float _1870 = dot(_1807, _1804);
                            float _1871 = abs(_1870);
                            float _1879 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1871)) * _1871)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1871) * _1871));
                            float3 _1890 = (((cross(_1804, _1805) * ((_1808 > 0.0) ? _1817 : ((0.5 * rsqrt(precise::max(1.0 - (_1808 * _1808), 1.0000000116860974230803549289703e-07))) - _1817))) + (cross(_1805, _1806) * ((_1828 > 0.0) ? _1837 : ((0.5 * rsqrt(precise::max(1.0 - (_1828 * _1828), 1.0000000116860974230803549289703e-07))) - _1837)))) + (cross(_1806, _1807) * ((_1849 > 0.0) ? _1858 : ((0.5 * rsqrt(precise::max(1.0 - (_1849 * _1849), 1.0000000116860974230803549289703e-07))) - _1858)))) + (cross(_1807, _1804) * ((_1870 > 0.0) ? _1879 : ((0.5 * rsqrt(precise::max(1.0 - (_1870 * _1870), 1.0000000116860974230803549289703e-07))) - _1879)));
                            float _1891 = length(_1890);
                            float _1892 = _1890.z;
                            float3x3 _1909 = _1752 * _1250;
                            float3 _1910 = _1222 * _1909;
                            float3 _1911 = _1755 * _1909;
                            float3 _1913 = _1759 * _1909;
                            float3 _1956;
                            if (_1212)
                            {
                                float3 _1916 = _1911 - _1910;
                                float3 _1917 = _1913 - _1910;
                                float3 _1918 = cross(_1916, _1917);
                                float _1919 = dot(_1918, _1918);
                                float _1920 = dot(_1918, _1910);
                                float3 _1924 = ((_1918 * _1920) / float3(_1919)) - _1910;
                                float _1925 = dot(_1916, _1917);
                                float _1927 = 1.0 / dot(_1916, _1916);
                                float3 _1930 = _1917 - ((_1916 * _1925) * _1927);
                                float _1933 = dot(_1930, _1924) / dot(_1930, _1930);
                                float3 _1948 = float3(float2(0.125) + (float2((dot(_1916, _1924) * _1927) - ((_1925 * _1927) * _1933), _1933) * 0.75), _1187);
                                _1956 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1948.xy, uint(rint(_1948.z)), level(log(2048.0 * (abs(_1920) / powr(_1919, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1956 = float3(1.0);
                            }
                            float3 _1957 = fast::normalize(_1910);
                            float3 _1958 = fast::normalize(_1911);
                            float3 _1959 = fast::normalize(_1757 * _1909);
                            float3 _1960 = fast::normalize(_1913);
                            float _1961 = dot(_1957, _1958);
                            float _1962 = abs(_1961);
                            float _1970 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1962)) * _1962)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1962) * _1962));
                            float _1981 = dot(_1958, _1959);
                            float _1982 = abs(_1981);
                            float _1990 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1982)) * _1982)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1982) * _1982));
                            float _2002 = dot(_1959, _1960);
                            float _2003 = abs(_2002);
                            float _2011 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2003)) * _2003)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2003) * _2003));
                            float _2023 = dot(_1960, _1957);
                            float _2024 = abs(_2023);
                            float _2032 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2024)) * _2024)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2024) * _2024));
                            float3 _2043 = (((cross(_1957, _1958) * ((_1961 > 0.0) ? _1970 : ((0.5 * rsqrt(precise::max(1.0 - (_1961 * _1961), 1.0000000116860974230803549289703e-07))) - _1970))) + (cross(_1958, _1959) * ((_1981 > 0.0) ? _1990 : ((0.5 * rsqrt(precise::max(1.0 - (_1981 * _1981), 1.0000000116860974230803549289703e-07))) - _1990)))) + (cross(_1959, _1960) * ((_2002 > 0.0) ? _2011 : ((0.5 * rsqrt(precise::max(1.0 - (_2002 * _2002), 1.0000000116860974230803549289703e-07))) - _2011)))) + (cross(_1960, _1957) * ((_2023 > 0.0) ? _2032 : ((0.5 * rsqrt(precise::max(1.0 - (_2023 * _2023), 1.0000000116860974230803549289703e-07))) - _2032)));
                            float _2044 = length(_2043);
                            float _2045 = _2043.z;
                            _2062 = float3(_1891 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1224 ? (-_1892) : _1892) / _1891) * 0.5) + 0.5, _1891) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1803;
                            _2063 = float3(_2044 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1224 ? (-_2045) : _2045) / _2044) * 0.5) + 0.5, _2044) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1956;
                        }
                        else
                        {
                            float3 _1750;
                            float3 _1751;
                            if (_1208 == 2u)
                            {
                                float3 _1273;
                                float3 _1275;
                                float3 _1277;
                                float3 _1512;
                                do
                                {
                                    float3x3 _1266 = float3x3(_1253, _1254, _278);
                                    float3 _1267 = _1222 * _1266;
                                    float3 _1269 = (_1198 - in.in_var_TEXCOORD3.xyz) * _1266;
                                    float3 _1271 = (_1202 - in.in_var_TEXCOORD3.xyz) * _1266;
                                    _1273 = (_1267 + _1271) * 0.5;
                                    _1275 = (_1269 - _1271) * 0.5;
                                    _1277 = (_1269 - _1267) * 0.5;
                                    float3 _1278 = _1273 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1279 = _1275 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1280 = _1277 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _1282 = dot(cross(_1279, _1280), _1278);
                                    bool _1283 = _1282 < 9.9999999747524270787835121154785e-07;
                                    if (_1225 && _1283)
                                    {
                                        _1512 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1210 && _1283) && (_1282 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1512 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1293 = dot(_1279, _1279);
                                    float _1294 = dot(_1280, _1280);
                                    float _1295 = dot(_1279, _1280);
                                    float _1297 = _1293 * _1294;
                                    float _1350;
                                    float _1351;
                                    float3 _1352;
                                    float3 _1353;
                                    if ((abs(_1295) / sqrt(_1297)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1310 = _1293 + _1294;
                                        float _1315 = 2.0 * sqrt(((-_1295) * _1295) + _1297);
                                        float _1318 = 0.5 * sqrt(_1310 - _1315);
                                        float _1321 = 0.5 * sqrt(_1310 + _1315);
                                        float _1322 = _1318 + _1321;
                                        float _1323 = _1318 - _1321;
                                        float _1324 = _1322 * _1322;
                                        float _1325 = _1323 * _1323;
                                        float3 _1344;
                                        float3 _1345;
                                        if (_1293 > _1294)
                                        {
                                            float3 _1337 = _1279 * _1295;
                                            _1344 = _1337 + (_1280 * (_1325 - _1293));
                                            _1345 = _1337 + (_1280 * (_1324 - _1293));
                                        }
                                        else
                                        {
                                            float3 _1330 = _1280 * _1295;
                                            _1344 = _1330 + (_1279 * (_1325 - _1294));
                                            _1345 = _1330 + (_1279 * (_1324 - _1294));
                                        }
                                        _1350 = 1.0 / _1325;
                                        _1351 = 1.0 / _1324;
                                        _1352 = fast::normalize(_1344);
                                        _1353 = fast::normalize(_1345);
                                    }
                                    else
                                    {
                                        float _1304 = 1.0 / _1293;
                                        float _1305 = 1.0 / _1294;
                                        _1350 = _1305;
                                        _1351 = _1304;
                                        _1352 = _1280 * sqrt(_1305);
                                        _1353 = _1279 * sqrt(_1304);
                                    }
                                    float3 _1354 = cross(_1353, _1352);
                                    float3 _1360;
                                    if (dot(_1278, _1354) < 0.0)
                                    {
                                        _1360 = _1354 * (-1.0);
                                    }
                                    else
                                    {
                                        _1360 = _1354;
                                    }
                                    float _1361 = dot(_1360, _1278);
                                    float _1363 = dot(_1353, _1278) / _1361;
                                    float _1365 = dot(_1352, _1278) / _1361;
                                    float _1366 = _1361 * _1361;
                                    float _1367 = _1351 * _1366;
                                    float _1368 = _1350 * _1366;
                                    float _1369 = _1367 * _1368;
                                    float _1371 = 1.0 + (_1363 * _1363);
                                    float _1372 = _1365 * _1365;
                                    float4 _1382 = float4(_1369, ((_1369 * (_1371 + _1372)) - _1367) - _1368, (1.0 - (_1367 * _1371)) - (_1368 * (1.0 + _1372)), 1.0);
                                    float2 _1384 = _1382.yz * float2(0.3333333432674407958984375);
                                    float _1386 = _1384.y;
                                    float _1387 = _1384.x;
                                    float _1388 = -_1386;
                                    float _1390 = (_1388 * _1386) + _1387;
                                    float _1391 = -_1387;
                                    float _1393 = (_1391 * _1386) + _1369;
                                    float _1396 = dot(float2(_1386, _1391), float4(_1382.x, _1384.x, _1384.y, _1382.w).xy);
                                    float _1406 = sqrt(dot(float2(4.0 * _1390, -_1393), float3(_1390, _1393, _1396).zy));
                                    float _1409 = precise::atan2(_1406, -((((-2.0) * _1386) * _1390) + _1393)) * 0.3333333432674407958984375;
                                    float _1412 = 2.0 * sqrt(-_1390);
                                    float _1414 = _1412 * cos(_1409);
                                    float _1417 = _1412 * cos(_1409 + 2.0943334102630615234375);
                                    float _1422 = (((_1414 + _1417) > (2.0 * _1386)) ? _1414 : _1417) - _1386;
                                    float _1423 = -_1369;
                                    float _1425 = 2.0 * _1387;
                                    float _1431 = precise::atan2(_1369 * _1406, -((_1423 * _1393) + (_1425 * _1396))) * 0.3333333432674407958984375;
                                    float _1434 = 2.0 * sqrt(-_1396);
                                    float _1436 = _1434 * cos(_1431);
                                    float _1439 = _1434 * cos(_1431 + 2.0943334102630615234375);
                                    float _1443 = (((_1436 + _1439) < _1425) ? _1436 : _1439) + _1387;
                                    float _1446 = ((-_1422) * _1443) - _1423;
                                    float _1454 = _1423 / _1443;
                                    float _1455 = ((_1387 * _1446) - (_1386 * (_1422 * _1423))) / ((_1388 * _1446) + (_1387 * _1443));
                                    float3 _1456 = float3(_1454, _1455, _1422);
                                    float3 _1471;
                                    if ((_1454 < _1455) && (_1454 < _1422))
                                    {
                                        _1471 = _1456.yxz;
                                    }
                                    else
                                    {
                                        float3 _1469;
                                        if ((_1422 < _1454) && (_1422 < _1455))
                                        {
                                            _1469 = _1456.xzy;
                                        }
                                        else
                                        {
                                            _1469 = _1456;
                                        }
                                        _1471 = _1469;
                                    }
                                    float _1486 = -_1471.y;
                                    float _1488 = sqrt(_1486 / _1471.z);
                                    float _1490 = sqrt(_1486 / _1471.x);
                                    float _1498 = (_1488 * _1490) * rsqrt((1.0 + (_1488 * _1488)) * (1.0 + (_1490 * _1490)));
                                    _1512 = float3(_1498 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1367 * _1363) / (_1367 - _1471.y), (_1368 * _1365) / (_1368 - _1471.y), 1.0) * transpose(float3x3(_1353, _1352, _1360))).z * 0.5) + 0.5, _1498) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1749;
                                do
                                {
                                    float3 _1515 = _1273 * _1250;
                                    float3 _1516 = _1275 * _1250;
                                    float3 _1517 = _1277 * _1250;
                                    float _1519 = dot(cross(_1516, _1517), _1515);
                                    bool _1520 = _1519 < 9.9999999747524270787835121154785e-07;
                                    if (_1225 && _1520)
                                    {
                                        _1749 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1210 && _1520) && (_1519 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1749 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1530 = dot(_1516, _1516);
                                    float _1531 = dot(_1517, _1517);
                                    float _1532 = dot(_1516, _1517);
                                    float _1534 = _1530 * _1531;
                                    float _1587;
                                    float _1588;
                                    float3 _1589;
                                    float3 _1590;
                                    if ((abs(_1532) / sqrt(_1534)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1547 = _1530 + _1531;
                                        float _1552 = 2.0 * sqrt(((-_1532) * _1532) + _1534);
                                        float _1555 = 0.5 * sqrt(_1547 - _1552);
                                        float _1558 = 0.5 * sqrt(_1547 + _1552);
                                        float _1559 = _1555 + _1558;
                                        float _1560 = _1555 - _1558;
                                        float _1561 = _1559 * _1559;
                                        float _1562 = _1560 * _1560;
                                        float3 _1581;
                                        float3 _1582;
                                        if (_1530 > _1531)
                                        {
                                            float3 _1574 = _1516 * _1532;
                                            _1581 = _1574 + (_1517 * (_1562 - _1530));
                                            _1582 = _1574 + (_1517 * (_1561 - _1530));
                                        }
                                        else
                                        {
                                            float3 _1567 = _1517 * _1532;
                                            _1581 = _1567 + (_1516 * (_1562 - _1531));
                                            _1582 = _1567 + (_1516 * (_1561 - _1531));
                                        }
                                        _1587 = 1.0 / _1562;
                                        _1588 = 1.0 / _1561;
                                        _1589 = fast::normalize(_1581);
                                        _1590 = fast::normalize(_1582);
                                    }
                                    else
                                    {
                                        float _1541 = 1.0 / _1530;
                                        float _1542 = 1.0 / _1531;
                                        _1587 = _1542;
                                        _1588 = _1541;
                                        _1589 = _1517 * sqrt(_1542);
                                        _1590 = _1516 * sqrt(_1541);
                                    }
                                    float3 _1591 = cross(_1590, _1589);
                                    float3 _1597;
                                    if (dot(_1515, _1591) < 0.0)
                                    {
                                        _1597 = _1591 * (-1.0);
                                    }
                                    else
                                    {
                                        _1597 = _1591;
                                    }
                                    float _1598 = dot(_1597, _1515);
                                    float _1600 = dot(_1590, _1515) / _1598;
                                    float _1602 = dot(_1589, _1515) / _1598;
                                    float _1603 = _1598 * _1598;
                                    float _1604 = _1588 * _1603;
                                    float _1605 = _1587 * _1603;
                                    float _1606 = _1604 * _1605;
                                    float _1608 = 1.0 + (_1600 * _1600);
                                    float _1609 = _1602 * _1602;
                                    float4 _1619 = float4(_1606, ((_1606 * (_1608 + _1609)) - _1604) - _1605, (1.0 - (_1604 * _1608)) - (_1605 * (1.0 + _1609)), 1.0);
                                    float2 _1621 = _1619.yz * float2(0.3333333432674407958984375);
                                    float _1623 = _1621.y;
                                    float _1624 = _1621.x;
                                    float _1625 = -_1623;
                                    float _1627 = (_1625 * _1623) + _1624;
                                    float _1628 = -_1624;
                                    float _1630 = (_1628 * _1623) + _1606;
                                    float _1633 = dot(float2(_1623, _1628), float4(_1619.x, _1621.x, _1621.y, _1619.w).xy);
                                    float _1643 = sqrt(dot(float2(4.0 * _1627, -_1630), float3(_1627, _1630, _1633).zy));
                                    float _1646 = precise::atan2(_1643, -((((-2.0) * _1623) * _1627) + _1630)) * 0.3333333432674407958984375;
                                    float _1649 = 2.0 * sqrt(-_1627);
                                    float _1651 = _1649 * cos(_1646);
                                    float _1654 = _1649 * cos(_1646 + 2.0943334102630615234375);
                                    float _1659 = (((_1651 + _1654) > (2.0 * _1623)) ? _1651 : _1654) - _1623;
                                    float _1660 = -_1606;
                                    float _1662 = 2.0 * _1624;
                                    float _1668 = precise::atan2(_1606 * _1643, -((_1660 * _1630) + (_1662 * _1633))) * 0.3333333432674407958984375;
                                    float _1671 = 2.0 * sqrt(-_1633);
                                    float _1673 = _1671 * cos(_1668);
                                    float _1676 = _1671 * cos(_1668 + 2.0943334102630615234375);
                                    float _1680 = (((_1673 + _1676) < _1662) ? _1673 : _1676) + _1624;
                                    float _1683 = ((-_1659) * _1680) - _1660;
                                    float _1691 = _1660 / _1680;
                                    float _1692 = ((_1624 * _1683) - (_1623 * (_1659 * _1660))) / ((_1625 * _1683) + (_1624 * _1680));
                                    float3 _1693 = float3(_1691, _1692, _1659);
                                    float3 _1708;
                                    if ((_1691 < _1692) && (_1691 < _1659))
                                    {
                                        _1708 = _1693.yxz;
                                    }
                                    else
                                    {
                                        float3 _1706;
                                        if ((_1659 < _1691) && (_1659 < _1692))
                                        {
                                            _1706 = _1693.xzy;
                                        }
                                        else
                                        {
                                            _1706 = _1693;
                                        }
                                        _1708 = _1706;
                                    }
                                    float _1723 = -_1708.y;
                                    float _1725 = sqrt(_1723 / _1708.z);
                                    float _1727 = sqrt(_1723 / _1708.x);
                                    float _1735 = (_1725 * _1727) * rsqrt((1.0 + (_1725 * _1725)) * (1.0 + (_1727 * _1727)));
                                    _1749 = float3(_1735 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1604 * _1600) / (_1604 - _1708.y), (_1605 * _1602) / (_1605 - _1708.y), 1.0) * transpose(float3x3(_1590, _1589, _1597))).z * 0.5) + 0.5, _1735) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1750 = _1512;
                                _1751 = _1749;
                            }
                            else
                            {
                                _1750 = float3(0.0);
                                _1751 = float3(0.0);
                            }
                            _2062 = _1750;
                            _2063 = _1751;
                        }
                        _2072 = _2063 * (((_246 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_980].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _278), 0.0, 1.0)) * _1243.x) + ((float3(1.0) - _246) * _1243.y));
                        _2073 = _2062;
                        break;
                    } while(false);
                    _2074 = _2072;
                    _2075 = _2073;
                }
                else
                {
                    float3 _1157 = ((_1110 * _1137) * _1151) * ((fast::clamp(0.1500000059604644775390625 - _1144, 0.0, 1.0) * _596) + fast::clamp(_1144 + 0.1500000059604644775390625, 0.0, 1.0));
                    float3 _1159 = fast::normalize(_603 + _996);
                    float _1161 = fast::clamp(dot(_278, _1159), 0.0, 1.0);
                    float _1165 = (((_1161 * _607) - _1161) * _1161) + 1.0;
                    _2074 = (mix(_246, _641, float3(powr(1.0 - fast::clamp(dot(_996, _1159), 0.0, 1.0), 5.0))) * ((_607 / (_1165 * _1165)) * (0.5 / ((_1151 * _626) + (_620 * sqrt(((((-_1151) * _607) + _1151) * _1151) + _607)))))) * _1157;
                    _2075 = _1157;
                }
                _2078 = _875 + _2074;
                _2079 = _877 + _2075;
            }
            else
            {
                _2078 = _875;
                _2079 = _877;
            }
            _876 = _2078;
            _878 = _2079;
        }
        else
        {
            _876 = _875;
            _878 = _877;
        }
        _873 = _872;
        _880 = _879;
        int _2082;
        uint _2084;
        uint _2085;
        int _2081 = _881;
        for (;;)
        {
            if (_880 < 8u)
            {
                _2082 = int(spvFindLSB(_873 & uint((_2081 < 31) ? (~((1 << ((_2081 + 1) & 31)) - 1)) : 0)));
                if (_2082 >= 0)
                {
                    _882 = _2082;
                    break;
                }
                _2085 = _880 + 1u;
                _2084 = Fwd_TileLightMask.read(uint((_2085 + _670))).x;
                _2081 = _2082;
                _873 = _2084;
                _880 = _2085;
                continue;
            }
            else
            {
                _882 = _2081;
                break;
            }
        }
        _872 = _873;
        _875 = _876;
        _877 = _878;
        _879 = _880;
        _881 = _882;
        continue;
    }
    float3 _919 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _933 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, (_218 + ((float2(_268.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _919, _919 * _877, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), _875, mix(_246, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_618, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _252)))));
    float4 _937 = float4(_933, 1.0);
    float _972 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _2109;
    if (abs(_972) > 0.00999999977648258209228515625)
    {
        _2109 = (exp(_972 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _972;
    }
    else
    {
        _2109 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _2110 = length(in.in_var_TEXCOORD3.xyz);
    float _2120 = fast::clamp((_2110 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _2130 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_2109 * (_2110 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_2120 * (2.0 - _2120)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _2134 = fast::clamp((_286.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _2159 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_2134 * (2.0 - _2134)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_2110 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_602, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _2130).xyz, _937.xyz, float3(fast::clamp(_2130, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_2159.x, _2159.y, _2159.z, _937.w);
    return out;
}

