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

fragment GlassPS_out GlassPS(GlassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(3)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(4)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(5)]], texture2d<float> Fwd_SceneTarget [[texture(0)]], depth2d<float> Fwd_ShadowMap0 [[texture(1)]], depth2d<float> Fwd_ShadowPool [[texture(2)]], texture2d<float> LTCTex_2 [[texture(3)]], texture2d<float> tintTex [[texture(4)]], texture2d<float> Fwd_CloudShadowMap [[texture(5)]], depth2d<float> Fwd_ShadowMap1 [[texture(6)]], texture2d<float> normalsTex [[texture(7)]], texture2d<float> smoothnessTex [[texture(8)]], texture2d<float> Fwd_ShadowNoise [[texture(9)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(10)]], texture2d<float> LTCTex_1 [[texture(11)]], depth2d<float> Fwd_ShadowMap3 [[texture(12)]], texture2d<float> Fwd_SceneDepth [[texture(13)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(14)]], texture2d_array<float> Fwd_SpotTexArray [[texture(15)]], depth2d<float> Fwd_ShadowMap2 [[texture(16)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(17)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssPointWrap [[sampler(3)]], sampler ssMaterialBilinearClamp [[sampler(4)]], sampler ssFwdComparison [[sampler(5)]], sampler ssMaterialAnisoHigh [[sampler(6)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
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
                    float2 _366 = Fwd_ShadowNoise.sample(ssPointWrap, ((_335 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)), level(0.0)).xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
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
    float3 _685;
    float3 _688;
    _685 = (mix(_246, _641, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _609), 0.0, 1.0), 5.0))) * ((_607 / (_615 * _615)) * (0.5 / ((_599 * _626) + (_620 * sqrt(((((-_599) * _607) + _599) * _599) + _607)))))) * _601;
    _688 = _601;
    float3 _686;
    float3 _689;
    float _691;
    int _693;
    uint _695;
    uint _697;
    int _700;
    float _690 = 0.0;
    int _692 = -1;
    uint _694 = Fwd_TileLightMask._m0[_670];
    uint _696 = 0u;
    for (;;)
    {
        _700 = _692;
        _695 = _694;
        _697 = _696;
        int _701;
        uint _703;
        uint _704;
        for (;;)
        {
            if (_697 < 8u)
            {
                _701 = int(spvFindLSB(_695 & uint((_700 < 31) ? (~((1 << ((_700 + 1) & 31)) - 1)) : 0)));
                if (_701 >= 0)
                {
                    _693 = _701;
                    break;
                }
                _704 = _697 + 1u;
                _703 = Fwd_TileLightMask._m0[_704 + _670];
                _700 = _701;
                _695 = _703;
                _697 = _704;
                continue;
            }
            else
            {
                _693 = _700;
                break;
            }
        }
        uint _725 = uint(_693) + (_697 * 32u);
        int _728 = int(Fwd_TiledLightsShadeInfo._m0[_725].lightType);
        if ((_693 < 0) || (_728 > 4))
        {
            break;
        }
        if (((_728 == 1) && (_690 < 1.0)) && true)
        {
            float3 _743 = Fwd_TiledLightsShadeInfo._m0[_725].posRad.xyz - _286;
            float _747 = dot(Fwd_TiledLightsShadeInfo._m0[_725].projectorMatrix[0u].xyz, _743);
            float _751 = dot(Fwd_TiledLightsShadeInfo._m0[_725].projectorMatrix[1u].xyz, _743);
            float _755 = dot(Fwd_TiledLightsShadeInfo._m0[_725].projectorMatrix[2u].xyz, _743);
            float3 _756 = float3(_747, _751, _755);
            float3 _867;
            float3 _868;
            float _869;
            if (((abs(_747) < 1.0) && (abs(_751) < 1.0)) && (abs(_755) < 1.0))
            {
                float3 _767 = _756 * _756;
                float3 _768 = _767.yzx;
                float3 _769 = _767.zxy;
                float3 _782 = (_756 * sqrt((float3(1.0) - ((_768 + _769) * 0.5)) + ((_768 * _769) * 0.3333333432674407958984375))) * 1.0;
                float _788 = fast::clamp(fast::clamp(1.0 + dot(_782, -_782), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_725].attenuationParams)[1], 0.0, 1.0);
                float _804 = (1.0 - _690) * (((_788 * _788) * (3.0 - (2.0 * _788))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_725].attenuationParams)[0]);
                float _806 = float(Fwd_TiledLightsShadeInfo._m0[_725].resIndex & 65535u);
                float4 _810 = float4(_278, _806);
                float3 _820 = Fwd_TiledLightsShadeInfo._m0[_725].color.xyz * _804;
                float3 _831 = fast::normalize(reflect(_602, _278));
                float3 _837 = select((_743 + Fwd_TiledLightsShadeInfo._m0[_725].shadowMatrix[0u].xyz) / _831, (_743 + Fwd_TiledLightsShadeInfo._m0[_725].shadowMatrix[1u].xyz) / _831, _831 > float3(0.0));
                float4 _850 = float4((-_743) + (_831 * precise::min(precise::min(_837.x, _837.y), _837.z)), _806);
                float4 _854 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _850.xyz, uint(rint(_850.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_725].resIndex >> 24u) & 255u), _672)));
                _867 = _685 + ((((float3(_854.xyz) * _681).xyz * _820) * 1.0) * Fwd_TiledLightsShadeInfo._m0[_725].color.w);
                _868 = _688 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _810.xyz, uint(rint(_810.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_725].resIndex >> 16u) & 255u))).xyz).xyz * _820) * 1.0);
                _869 = _690 + _804;
            }
            else
            {
                _867 = _685;
                _868 = _688;
                _869 = _690;
            }
            _686 = _867;
            _689 = _868;
            _691 = _869;
        }
        else
        {
            _686 = _685;
            _689 = _688;
            _691 = _690;
        }
        _685 = _686;
        _688 = _689;
        _690 = _691;
        _692 = _693;
        _694 = _695;
        _696 = _697;
        continue;
    }
    float3 _873;
    float3 _875;
    _873 = _685;
    _875 = _688;
    uint _871;
    float3 _874;
    float3 _876;
    uint _878;
    int _880;
    uint _870 = _695;
    uint _877 = _697;
    int _879 = _693;
    for (;;)
    {
        if (_879 < 0)
        {
            break;
        }
        uint _978 = uint(_879) + (_877 * 32u);
        int _981 = int(Fwd_TiledLightsShadeInfo._m0[_978].lightType);
        float3 _985 = Fwd_TiledLightsShadeInfo._m0[_978].posRad.xyz - _286;
        float _988 = length(_985);
        if ((true && (_981 > 4)) && (_988 < Fwd_TiledLightsShadeInfo._m0[_978].posRad.w))
        {
            float3 _994 = fast::normalize(_985);
            float _1003 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_978].posRad.w - _988) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_978].posRad.w), 0.0, 1.0);
            float _1007 = 1.0 + (precise::max(_988 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_978].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_978].attenuationParams)[0]);
            float _1010 = (_1003 * _1003) / (_1007 * _1007);
            float3 _1011 = Fwd_TiledLightsShadeInfo._m0[_978].color.xyz * _1010;
            float3 _1108;
            bool _1109;
            bool _1110;
            if (_981 == 6)
            {
                float3 _1105;
                bool _1106;
                bool _1107;
                if (_1010 > 0.0)
                {
                    float4 _1069 = float4(_286, 1.0) * Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix;
                    float _1070 = _1069.w;
                    float2 _1073 = _1069.xy / float2(_1070);
                    float _1075 = _1073.x;
                    float _1076 = _1073.y;
                    bool _1082 = ((_1070 < 0.0) || (precise::min(_1075, _1076) < 0.0)) || (precise::max(_1075, _1076) > 1.0);
                    float3 _1099;
                    if (_1082)
                    {
                        _1099 = _1011;
                    }
                    else
                    {
                        float3 _1093 = float3(_1075, _1076, float(Fwd_TiledLightsShadeInfo._m0[_978].resIndex & 65535u));
                        _1099 = _1011 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _1093.xy, uint(rint(_1093.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_978].resIndex >> 16u) & 255u))).xxx;
                    }
                    _1105 = _1099;
                    _1106 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_978].shadowParams)[0] > 0.0) ? true : false;
                    _1107 = _1082 ? true : false;
                }
                else
                {
                    _1105 = _1011;
                    _1106 = false;
                    _1107 = false;
                }
                _1108 = _1105;
                _1109 = _1106;
                _1110 = _1107;
            }
            else
            {
                bool _1016 = _981 == 7;
                bool _1058;
                if (_1016)
                {
                    float3 _1019 = abs(_985);
                    float _1020 = _1019.x;
                    float _1021 = _1019.y;
                    float _1023 = _1019.z;
                    _1058 = Fwd_TiledLightsShadeInfo._m0[_978].resIndex != uint((((int(_1020 > _1021) * int(_1020 > _1023)) * int(_985.x == _1020)) + ((int(_1020 <= _1021) * int(_1021 > _1023)) * (2 + int(_985.y == _1021)))) + ((int(_1020 <= _1023) * int(_1021 <= _1023)) * (4 + int(_985.z == _1023))));
                }
                else
                {
                    _1058 = false;
                }
                _1108 = _1011;
                _1109 = _1016 ? true : false;
                _1110 = _1058;
            }
            float3 _2076;
            float3 _2077;
            if (!_1110)
            {
                float _1135;
                if (_1109)
                {
                    float4 _1122 = float4(_286, 1.0) * Fwd_TiledLightsShadeInfo._m0[_978].shadowMatrix;
                    _1135 = Fwd_ShadowPool.sample_compare(ssFwdComparison, (_1122.xy / float2(_1122.w)).xy, _1122.z - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_978].shadowParams)[1], level(0.0));
                }
                else
                {
                    _1135 = 1.0;
                }
                float _1142 = dot(_278, _994);
                float _1149 = fast::clamp(_1142, 0.0, 1.0);
                float3 _2072;
                float3 _2073;
                if (_981 == 8)
                {
                    float _1185 = float(Fwd_TiledLightsShadeInfo._m0[_978].resIndex & 65535u);
                    float3 _2070;
                    float3 _2071;
                    do
                    {
                        float3 _1192 = float3(Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[0].z);
                        float3 _1196 = float3(Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[1].z);
                        float3 _1200 = float3(Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[2].z);
                        float3 _1204 = float3(Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[3].z);
                        uint _1206 = uint(Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[0].w);
                        bool _1208 = Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[1].w != 0.0;
                        bool _1210 = Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[2].w != 0.0;
                        float3 _1220 = _1192 - in.in_var_TEXCOORD3.xyz;
                        bool _1222 = dot(_1220, cross(_1196 - _1192, _1204 - _1192)) < 0.0;
                        bool _1223 = !_1208;
                        if (_1222 && _1223)
                        {
                            _2070 = float3(0.0);
                            _2071 = float3(0.0);
                            break;
                        }
                        float _1228 = fast::clamp(_618, 0.0, 1.0);
                        float2 _1233 = (float2(precise::max(_605, 0.0199999995529651641845703125), sqrt(1.0 - _1228)) * 0.984375) + float2(0.0078125);
                        float4 _1237 = LTCTex_1.sample(SampStateTrilinearClamp, _1233, level(0.0));
                        float4 _1241 = LTCTex_2.sample(SampStateTrilinearClamp, _1233, level(0.0));
                        float3x3 _1248 = float3x3(float3(_1237.x, 0.0, _1237.z), float3(0.0, 1.0, 0.0), float3(_1237.y, 0.0, _1237.w));
                        float3 _1251 = fast::normalize(_603 - (_278 * _1228));
                        float3 _1252 = cross(_278, _1251);
                        float3 _2060;
                        float3 _2061;
                        if (_1206 == 1u)
                        {
                            float3x3 _1750 = float3x3(_1251, _1252, _278);
                            float3x3 _1751 = _1750 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1752 = _1220 * _1751;
                            float3 _1753 = _1196 - in.in_var_TEXCOORD3.xyz;
                            float3 _1754 = _1753 * _1751;
                            float3 _1755 = _1200 - in.in_var_TEXCOORD3.xyz;
                            float3 _1757 = _1204 - in.in_var_TEXCOORD3.xyz;
                            float3 _1758 = _1757 * _1751;
                            float3 _1801;
                            if (_1210)
                            {
                                float3 _1761 = _1754 - _1752;
                                float3 _1762 = _1758 - _1752;
                                float3 _1763 = cross(_1761, _1762);
                                float _1764 = dot(_1763, _1763);
                                float _1765 = dot(_1763, _1752);
                                float3 _1769 = ((_1763 * _1765) / float3(_1764)) - _1752;
                                float _1770 = dot(_1761, _1762);
                                float _1772 = 1.0 / dot(_1761, _1761);
                                float3 _1775 = _1762 - ((_1761 * _1770) * _1772);
                                float _1778 = dot(_1775, _1769) / dot(_1775, _1775);
                                float3 _1793 = float3(float2(0.125) + (float2((dot(_1761, _1769) * _1772) - ((_1770 * _1772) * _1778), _1778) * 0.75), _1185);
                                _1801 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1793.xy, uint(rint(_1793.z)), level(log(2048.0 * (abs(_1765) / powr(_1764, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1801 = float3(1.0);
                            }
                            float3 _1802 = fast::normalize(_1752);
                            float3 _1803 = fast::normalize(_1754);
                            float3 _1804 = fast::normalize(_1755 * _1751);
                            float3 _1805 = fast::normalize(_1758);
                            float _1806 = dot(_1802, _1803);
                            float _1807 = abs(_1806);
                            float _1815 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1807)) * _1807)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1807) * _1807));
                            float _1826 = dot(_1803, _1804);
                            float _1827 = abs(_1826);
                            float _1835 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1827)) * _1827)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1827) * _1827));
                            float _1847 = dot(_1804, _1805);
                            float _1848 = abs(_1847);
                            float _1856 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1848)) * _1848)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1848) * _1848));
                            float _1868 = dot(_1805, _1802);
                            float _1869 = abs(_1868);
                            float _1877 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1869)) * _1869)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1869) * _1869));
                            float3 _1888 = (((cross(_1802, _1803) * ((_1806 > 0.0) ? _1815 : ((0.5 * rsqrt(precise::max(1.0 - (_1806 * _1806), 1.0000000116860974230803549289703e-07))) - _1815))) + (cross(_1803, _1804) * ((_1826 > 0.0) ? _1835 : ((0.5 * rsqrt(precise::max(1.0 - (_1826 * _1826), 1.0000000116860974230803549289703e-07))) - _1835)))) + (cross(_1804, _1805) * ((_1847 > 0.0) ? _1856 : ((0.5 * rsqrt(precise::max(1.0 - (_1847 * _1847), 1.0000000116860974230803549289703e-07))) - _1856)))) + (cross(_1805, _1802) * ((_1868 > 0.0) ? _1877 : ((0.5 * rsqrt(precise::max(1.0 - (_1868 * _1868), 1.0000000116860974230803549289703e-07))) - _1877)));
                            float _1889 = length(_1888);
                            float _1890 = _1888.z;
                            float3x3 _1907 = _1750 * _1248;
                            float3 _1908 = _1220 * _1907;
                            float3 _1909 = _1753 * _1907;
                            float3 _1911 = _1757 * _1907;
                            float3 _1954;
                            if (_1210)
                            {
                                float3 _1914 = _1909 - _1908;
                                float3 _1915 = _1911 - _1908;
                                float3 _1916 = cross(_1914, _1915);
                                float _1917 = dot(_1916, _1916);
                                float _1918 = dot(_1916, _1908);
                                float3 _1922 = ((_1916 * _1918) / float3(_1917)) - _1908;
                                float _1923 = dot(_1914, _1915);
                                float _1925 = 1.0 / dot(_1914, _1914);
                                float3 _1928 = _1915 - ((_1914 * _1923) * _1925);
                                float _1931 = dot(_1928, _1922) / dot(_1928, _1928);
                                float3 _1946 = float3(float2(0.125) + (float2((dot(_1914, _1922) * _1925) - ((_1923 * _1925) * _1931), _1931) * 0.75), _1185);
                                _1954 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1946.xy, uint(rint(_1946.z)), level(log(2048.0 * (abs(_1918) / powr(_1917, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1954 = float3(1.0);
                            }
                            float3 _1955 = fast::normalize(_1908);
                            float3 _1956 = fast::normalize(_1909);
                            float3 _1957 = fast::normalize(_1755 * _1907);
                            float3 _1958 = fast::normalize(_1911);
                            float _1959 = dot(_1955, _1956);
                            float _1960 = abs(_1959);
                            float _1968 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1960)) * _1960)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1960) * _1960));
                            float _1979 = dot(_1956, _1957);
                            float _1980 = abs(_1979);
                            float _1988 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1980)) * _1980)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1980) * _1980));
                            float _2000 = dot(_1957, _1958);
                            float _2001 = abs(_2000);
                            float _2009 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2001)) * _2001)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2001) * _2001));
                            float _2021 = dot(_1958, _1955);
                            float _2022 = abs(_2021);
                            float _2030 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2022)) * _2022)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2022) * _2022));
                            float3 _2041 = (((cross(_1955, _1956) * ((_1959 > 0.0) ? _1968 : ((0.5 * rsqrt(precise::max(1.0 - (_1959 * _1959), 1.0000000116860974230803549289703e-07))) - _1968))) + (cross(_1956, _1957) * ((_1979 > 0.0) ? _1988 : ((0.5 * rsqrt(precise::max(1.0 - (_1979 * _1979), 1.0000000116860974230803549289703e-07))) - _1988)))) + (cross(_1957, _1958) * ((_2000 > 0.0) ? _2009 : ((0.5 * rsqrt(precise::max(1.0 - (_2000 * _2000), 1.0000000116860974230803549289703e-07))) - _2009)))) + (cross(_1958, _1955) * ((_2021 > 0.0) ? _2030 : ((0.5 * rsqrt(precise::max(1.0 - (_2021 * _2021), 1.0000000116860974230803549289703e-07))) - _2030)));
                            float _2042 = length(_2041);
                            float _2043 = _2041.z;
                            _2060 = float3(_1889 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1222 ? (-_1890) : _1890) / _1889) * 0.5) + 0.5, _1889) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1801;
                            _2061 = float3(_2042 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1222 ? (-_2043) : _2043) / _2042) * 0.5) + 0.5, _2042) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1954;
                        }
                        else
                        {
                            float3 _1748;
                            float3 _1749;
                            if (_1206 == 2u)
                            {
                                float3 _1271;
                                float3 _1273;
                                float3 _1275;
                                float3 _1510;
                                do
                                {
                                    float3x3 _1264 = float3x3(_1251, _1252, _278);
                                    float3 _1265 = _1220 * _1264;
                                    float3 _1267 = (_1196 - in.in_var_TEXCOORD3.xyz) * _1264;
                                    float3 _1269 = (_1200 - in.in_var_TEXCOORD3.xyz) * _1264;
                                    _1271 = (_1265 + _1269) * 0.5;
                                    _1273 = (_1267 - _1269) * 0.5;
                                    _1275 = (_1267 - _1265) * 0.5;
                                    float3 _1276 = _1271 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1277 = _1273 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1278 = _1275 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _1280 = dot(cross(_1277, _1278), _1276);
                                    bool _1281 = _1280 < 9.9999999747524270787835121154785e-07;
                                    if (_1223 && _1281)
                                    {
                                        _1510 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1208 && _1281) && (_1280 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1510 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1291 = dot(_1277, _1277);
                                    float _1292 = dot(_1278, _1278);
                                    float _1293 = dot(_1277, _1278);
                                    float _1295 = _1291 * _1292;
                                    float _1348;
                                    float _1349;
                                    float3 _1350;
                                    float3 _1351;
                                    if ((abs(_1293) / sqrt(_1295)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1308 = _1291 + _1292;
                                        float _1313 = 2.0 * sqrt(((-_1293) * _1293) + _1295);
                                        float _1316 = 0.5 * sqrt(_1308 - _1313);
                                        float _1319 = 0.5 * sqrt(_1308 + _1313);
                                        float _1320 = _1316 + _1319;
                                        float _1321 = _1316 - _1319;
                                        float _1322 = _1320 * _1320;
                                        float _1323 = _1321 * _1321;
                                        float3 _1342;
                                        float3 _1343;
                                        if (_1291 > _1292)
                                        {
                                            float3 _1335 = _1277 * _1293;
                                            _1342 = _1335 + (_1278 * (_1323 - _1291));
                                            _1343 = _1335 + (_1278 * (_1322 - _1291));
                                        }
                                        else
                                        {
                                            float3 _1328 = _1278 * _1293;
                                            _1342 = _1328 + (_1277 * (_1323 - _1292));
                                            _1343 = _1328 + (_1277 * (_1322 - _1292));
                                        }
                                        _1348 = 1.0 / _1323;
                                        _1349 = 1.0 / _1322;
                                        _1350 = fast::normalize(_1342);
                                        _1351 = fast::normalize(_1343);
                                    }
                                    else
                                    {
                                        float _1302 = 1.0 / _1291;
                                        float _1303 = 1.0 / _1292;
                                        _1348 = _1303;
                                        _1349 = _1302;
                                        _1350 = _1278 * sqrt(_1303);
                                        _1351 = _1277 * sqrt(_1302);
                                    }
                                    float3 _1352 = cross(_1351, _1350);
                                    float3 _1358;
                                    if (dot(_1276, _1352) < 0.0)
                                    {
                                        _1358 = _1352 * (-1.0);
                                    }
                                    else
                                    {
                                        _1358 = _1352;
                                    }
                                    float _1359 = dot(_1358, _1276);
                                    float _1361 = dot(_1351, _1276) / _1359;
                                    float _1363 = dot(_1350, _1276) / _1359;
                                    float _1364 = _1359 * _1359;
                                    float _1365 = _1349 * _1364;
                                    float _1366 = _1348 * _1364;
                                    float _1367 = _1365 * _1366;
                                    float _1369 = 1.0 + (_1361 * _1361);
                                    float _1370 = _1363 * _1363;
                                    float4 _1380 = float4(_1367, ((_1367 * (_1369 + _1370)) - _1365) - _1366, (1.0 - (_1365 * _1369)) - (_1366 * (1.0 + _1370)), 1.0);
                                    float2 _1382 = _1380.yz * float2(0.3333333432674407958984375);
                                    float _1384 = _1382.y;
                                    float _1385 = _1382.x;
                                    float _1386 = -_1384;
                                    float _1388 = (_1386 * _1384) + _1385;
                                    float _1389 = -_1385;
                                    float _1391 = (_1389 * _1384) + _1367;
                                    float _1394 = dot(float2(_1384, _1389), float4(_1380.x, _1382.x, _1382.y, _1380.w).xy);
                                    float _1404 = sqrt(dot(float2(4.0 * _1388, -_1391), float3(_1388, _1391, _1394).zy));
                                    float _1407 = precise::atan2(_1404, -((((-2.0) * _1384) * _1388) + _1391)) * 0.3333333432674407958984375;
                                    float _1410 = 2.0 * sqrt(-_1388);
                                    float _1412 = _1410 * cos(_1407);
                                    float _1415 = _1410 * cos(_1407 + 2.0943334102630615234375);
                                    float _1420 = (((_1412 + _1415) > (2.0 * _1384)) ? _1412 : _1415) - _1384;
                                    float _1421 = -_1367;
                                    float _1423 = 2.0 * _1385;
                                    float _1429 = precise::atan2(_1367 * _1404, -((_1421 * _1391) + (_1423 * _1394))) * 0.3333333432674407958984375;
                                    float _1432 = 2.0 * sqrt(-_1394);
                                    float _1434 = _1432 * cos(_1429);
                                    float _1437 = _1432 * cos(_1429 + 2.0943334102630615234375);
                                    float _1441 = (((_1434 + _1437) < _1423) ? _1434 : _1437) + _1385;
                                    float _1444 = ((-_1420) * _1441) - _1421;
                                    float _1452 = _1421 / _1441;
                                    float _1453 = ((_1385 * _1444) - (_1384 * (_1420 * _1421))) / ((_1386 * _1444) + (_1385 * _1441));
                                    float3 _1454 = float3(_1452, _1453, _1420);
                                    float3 _1469;
                                    if ((_1452 < _1453) && (_1452 < _1420))
                                    {
                                        _1469 = _1454.yxz;
                                    }
                                    else
                                    {
                                        float3 _1467;
                                        if ((_1420 < _1452) && (_1420 < _1453))
                                        {
                                            _1467 = _1454.xzy;
                                        }
                                        else
                                        {
                                            _1467 = _1454;
                                        }
                                        _1469 = _1467;
                                    }
                                    float _1484 = -_1469.y;
                                    float _1486 = sqrt(_1484 / _1469.z);
                                    float _1488 = sqrt(_1484 / _1469.x);
                                    float _1496 = (_1486 * _1488) * rsqrt((1.0 + (_1486 * _1486)) * (1.0 + (_1488 * _1488)));
                                    _1510 = float3(_1496 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1365 * _1361) / (_1365 - _1469.y), (_1366 * _1363) / (_1366 - _1469.y), 1.0) * transpose(float3x3(_1351, _1350, _1358))).z * 0.5) + 0.5, _1496) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1747;
                                do
                                {
                                    float3 _1513 = _1271 * _1248;
                                    float3 _1514 = _1273 * _1248;
                                    float3 _1515 = _1275 * _1248;
                                    float _1517 = dot(cross(_1514, _1515), _1513);
                                    bool _1518 = _1517 < 9.9999999747524270787835121154785e-07;
                                    if (_1223 && _1518)
                                    {
                                        _1747 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1208 && _1518) && (_1517 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1747 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1528 = dot(_1514, _1514);
                                    float _1529 = dot(_1515, _1515);
                                    float _1530 = dot(_1514, _1515);
                                    float _1532 = _1528 * _1529;
                                    float _1585;
                                    float _1586;
                                    float3 _1587;
                                    float3 _1588;
                                    if ((abs(_1530) / sqrt(_1532)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1545 = _1528 + _1529;
                                        float _1550 = 2.0 * sqrt(((-_1530) * _1530) + _1532);
                                        float _1553 = 0.5 * sqrt(_1545 - _1550);
                                        float _1556 = 0.5 * sqrt(_1545 + _1550);
                                        float _1557 = _1553 + _1556;
                                        float _1558 = _1553 - _1556;
                                        float _1559 = _1557 * _1557;
                                        float _1560 = _1558 * _1558;
                                        float3 _1579;
                                        float3 _1580;
                                        if (_1528 > _1529)
                                        {
                                            float3 _1572 = _1514 * _1530;
                                            _1579 = _1572 + (_1515 * (_1560 - _1528));
                                            _1580 = _1572 + (_1515 * (_1559 - _1528));
                                        }
                                        else
                                        {
                                            float3 _1565 = _1515 * _1530;
                                            _1579 = _1565 + (_1514 * (_1560 - _1529));
                                            _1580 = _1565 + (_1514 * (_1559 - _1529));
                                        }
                                        _1585 = 1.0 / _1560;
                                        _1586 = 1.0 / _1559;
                                        _1587 = fast::normalize(_1579);
                                        _1588 = fast::normalize(_1580);
                                    }
                                    else
                                    {
                                        float _1539 = 1.0 / _1528;
                                        float _1540 = 1.0 / _1529;
                                        _1585 = _1540;
                                        _1586 = _1539;
                                        _1587 = _1515 * sqrt(_1540);
                                        _1588 = _1514 * sqrt(_1539);
                                    }
                                    float3 _1589 = cross(_1588, _1587);
                                    float3 _1595;
                                    if (dot(_1513, _1589) < 0.0)
                                    {
                                        _1595 = _1589 * (-1.0);
                                    }
                                    else
                                    {
                                        _1595 = _1589;
                                    }
                                    float _1596 = dot(_1595, _1513);
                                    float _1598 = dot(_1588, _1513) / _1596;
                                    float _1600 = dot(_1587, _1513) / _1596;
                                    float _1601 = _1596 * _1596;
                                    float _1602 = _1586 * _1601;
                                    float _1603 = _1585 * _1601;
                                    float _1604 = _1602 * _1603;
                                    float _1606 = 1.0 + (_1598 * _1598);
                                    float _1607 = _1600 * _1600;
                                    float4 _1617 = float4(_1604, ((_1604 * (_1606 + _1607)) - _1602) - _1603, (1.0 - (_1602 * _1606)) - (_1603 * (1.0 + _1607)), 1.0);
                                    float2 _1619 = _1617.yz * float2(0.3333333432674407958984375);
                                    float _1621 = _1619.y;
                                    float _1622 = _1619.x;
                                    float _1623 = -_1621;
                                    float _1625 = (_1623 * _1621) + _1622;
                                    float _1626 = -_1622;
                                    float _1628 = (_1626 * _1621) + _1604;
                                    float _1631 = dot(float2(_1621, _1626), float4(_1617.x, _1619.x, _1619.y, _1617.w).xy);
                                    float _1641 = sqrt(dot(float2(4.0 * _1625, -_1628), float3(_1625, _1628, _1631).zy));
                                    float _1644 = precise::atan2(_1641, -((((-2.0) * _1621) * _1625) + _1628)) * 0.3333333432674407958984375;
                                    float _1647 = 2.0 * sqrt(-_1625);
                                    float _1649 = _1647 * cos(_1644);
                                    float _1652 = _1647 * cos(_1644 + 2.0943334102630615234375);
                                    float _1657 = (((_1649 + _1652) > (2.0 * _1621)) ? _1649 : _1652) - _1621;
                                    float _1658 = -_1604;
                                    float _1660 = 2.0 * _1622;
                                    float _1666 = precise::atan2(_1604 * _1641, -((_1658 * _1628) + (_1660 * _1631))) * 0.3333333432674407958984375;
                                    float _1669 = 2.0 * sqrt(-_1631);
                                    float _1671 = _1669 * cos(_1666);
                                    float _1674 = _1669 * cos(_1666 + 2.0943334102630615234375);
                                    float _1678 = (((_1671 + _1674) < _1660) ? _1671 : _1674) + _1622;
                                    float _1681 = ((-_1657) * _1678) - _1658;
                                    float _1689 = _1658 / _1678;
                                    float _1690 = ((_1622 * _1681) - (_1621 * (_1657 * _1658))) / ((_1623 * _1681) + (_1622 * _1678));
                                    float3 _1691 = float3(_1689, _1690, _1657);
                                    float3 _1706;
                                    if ((_1689 < _1690) && (_1689 < _1657))
                                    {
                                        _1706 = _1691.yxz;
                                    }
                                    else
                                    {
                                        float3 _1704;
                                        if ((_1657 < _1689) && (_1657 < _1690))
                                        {
                                            _1704 = _1691.xzy;
                                        }
                                        else
                                        {
                                            _1704 = _1691;
                                        }
                                        _1706 = _1704;
                                    }
                                    float _1721 = -_1706.y;
                                    float _1723 = sqrt(_1721 / _1706.z);
                                    float _1725 = sqrt(_1721 / _1706.x);
                                    float _1733 = (_1723 * _1725) * rsqrt((1.0 + (_1723 * _1723)) * (1.0 + (_1725 * _1725)));
                                    _1747 = float3(_1733 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1602 * _1598) / (_1602 - _1706.y), (_1603 * _1600) / (_1603 - _1706.y), 1.0) * transpose(float3x3(_1588, _1587, _1595))).z * 0.5) + 0.5, _1733) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1748 = _1510;
                                _1749 = _1747;
                            }
                            else
                            {
                                _1748 = float3(0.0);
                                _1749 = float3(0.0);
                            }
                            _2060 = _1748;
                            _2061 = _1749;
                        }
                        _2070 = _2061 * (((_246 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_978].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _278), 0.0, 1.0)) * _1241.x) + ((float3(1.0) - _246) * _1241.y));
                        _2071 = _2060;
                        break;
                    } while(false);
                    _2072 = _2070;
                    _2073 = _2071;
                }
                else
                {
                    float3 _1155 = ((_1108 * _1135) * _1149) * ((fast::clamp(0.1500000059604644775390625 - _1142, 0.0, 1.0) * _596) + fast::clamp(_1142 + 0.1500000059604644775390625, 0.0, 1.0));
                    float3 _1157 = fast::normalize(_603 + _994);
                    float _1159 = fast::clamp(dot(_278, _1157), 0.0, 1.0);
                    float _1163 = (((_1159 * _607) - _1159) * _1159) + 1.0;
                    _2072 = (mix(_246, _641, float3(powr(1.0 - fast::clamp(dot(_994, _1157), 0.0, 1.0), 5.0))) * ((_607 / (_1163 * _1163)) * (0.5 / ((_1149 * _626) + (_620 * sqrt(((((-_1149) * _607) + _1149) * _1149) + _607)))))) * _1155;
                    _2073 = _1155;
                }
                _2076 = _873 + _2072;
                _2077 = _875 + _2073;
            }
            else
            {
                _2076 = _873;
                _2077 = _875;
            }
            _874 = _2076;
            _876 = _2077;
        }
        else
        {
            _874 = _873;
            _876 = _875;
        }
        _871 = _870;
        _878 = _877;
        int _2080;
        uint _2082;
        uint _2083;
        int _2079 = _879;
        for (;;)
        {
            if (_878 < 8u)
            {
                _2080 = int(spvFindLSB(_871 & uint((_2079 < 31) ? (~((1 << ((_2079 + 1) & 31)) - 1)) : 0)));
                if (_2080 >= 0)
                {
                    _880 = _2080;
                    break;
                }
                _2083 = _878 + 1u;
                _2082 = Fwd_TileLightMask._m0[_2083 + _670];
                _2079 = _2080;
                _871 = _2082;
                _878 = _2083;
                continue;
            }
            else
            {
                _880 = _2079;
                break;
            }
        }
        _870 = _871;
        _873 = _874;
        _875 = _876;
        _877 = _878;
        _879 = _880;
        continue;
    }
    float3 _917 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _931 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, (_218 + ((float2(_268.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _917, _917 * _875, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), _873, mix(_246, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_618, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _252)))));
    float4 _935 = float4(_931, 1.0);
    float _970 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _2106;
    if (abs(_970) > 0.00999999977648258209228515625)
    {
        _2106 = (exp(_970 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _970;
    }
    else
    {
        _2106 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _2107 = length(in.in_var_TEXCOORD3.xyz);
    float _2117 = fast::clamp((_2107 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _2127 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_2106 * (_2107 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_2117 * (2.0 - _2117)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _2131 = fast::clamp((_286.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _2156 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_2131 * (2.0 - _2131)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_2107 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_602, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _2127).xyz, _935.xyz, float3(fast::clamp(_2127, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_2156.x, _2156.y, _2156.z, _935.w);
    return out;
}

