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

constant float3 _203 = {};

constant spvUnsafeArray<float, 4> _182 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _183 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _184 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _185 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _186 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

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
    float2 _217 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
    int2 _224 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_186[_224.y & 3][_224.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _244 = tintTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _245 = _244.xyz;
    float4 _249 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _251 = PER_MATERIAL.MatSpecColor.w * _249.x;
    float4 _267 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0_1_2_3BumpMapTile.w));
    float3 _268 = float3(_267.y, _267.x, _203.z);
    float2 _269 = _267.yx;
    _268.z = sqrt(fast::clamp(1.0 + dot(_269, -_269), 0.0, 1.0));
    float3 _277 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, (cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * (gl_FrontFacing ? 1.0 : (-1.0))) * _268);
    float3 _285 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _316 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _543;
    if (_316 != 0u)
    {
        float4 _326 = float4(_285, 1.0);
        float4 _328 = _326 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _334 = _328.xy / float2(_328.w);
        float _431;
        bool _432;
        do
        {
            float _339 = (_328.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _340 = _334.x;
            float _344 = _334.y;
            if (((((_340 >= 0.0) && (_340 <= 1.0)) && (_344 >= 0.0)) && (_344 <= 1.0)) && (_339 <= 1.0))
            {
                float _430;
                if (false || ((_316 & 16u) != 0u))
                {
                    _430 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _334.xy, _339, level(0.0));
                }
                else
                {
                    float2 _365 = Fwd_ShadowNoise.sample(ssPointWrap, ((_334 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)), level(0.0)).xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _367 = _365.y;
                    float4 _369 = float4(_365.x, -_367, _367, _365.x);
                    float _371;
                    _371 = 0.0;
                    for (int _374 = 0; float(_374) < 4.0; )
                    {
                        float4 _383 = _369.zwxy;
                        float4 _387 = _334.xyxy;
                        float4 _388 = _387 + ((_369 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_374].xxww) + (_383 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_374].yyzz));
                        float2 _401 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_388.xy, _339).xy, _339, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_388.zw, _339).xy, _339, level(0.0)));
                        int _402 = _374 + 1;
                        float4 _410 = _387 + ((_369 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_402].xxww) + (_383 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_402].yyzz));
                        float2 _423 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_410.xy, _339).xy, _339, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_410.zw, _339).xy, _339, level(0.0)));
                        _371 += dot(float4(_401.x, _401.y, _423.x, _423.y), float4(0.125));
                        _374 += 2;
                        continue;
                    }
                    _430 = powr(_371, 2.0);
                }
                _431 = _430;
                _432 = true;
                break;
            }
            _431 = 1.0;
            _432 = false;
            break;
        } while(false);
        float _542;
        if ((!_432) && ((_316 & 2u) != 0u))
        {
            float4 _440 = _326 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _467;
            bool _468;
            do
            {
                float2 _449 = _440.xy / float2(_440.w);
                float _450 = (_440.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _451 = _449.x;
                float _455 = _449.y;
                if (((((_451 >= 0.0) && (_451 <= 1.0)) && (_455 >= 0.0)) && (_455 <= 1.0)) && (_450 <= 1.0))
                {
                    _467 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _449.xy, _450, level(0.0));
                    _468 = true;
                    break;
                }
                _467 = 1.0;
                _468 = false;
                break;
            } while(false);
            float _541;
            if ((!_468) && ((_316 & 4u) != 0u))
            {
                float4 _476 = _326 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _503;
                bool _504;
                do
                {
                    float2 _485 = _476.xy / float2(_476.w);
                    float _486 = (_476.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _487 = _485.x;
                    float _491 = _485.y;
                    if (((((_487 >= 0.0) && (_487 <= 1.0)) && (_491 >= 0.0)) && (_491 <= 1.0)) && (_486 <= 1.0))
                    {
                        _503 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _485.xy, _486, level(0.0));
                        _504 = true;
                        break;
                    }
                    _503 = 1.0;
                    _504 = false;
                    break;
                } while(false);
                float _540;
                if ((!_504) && ((_316 & 8u) != 0u))
                {
                    float4 _512 = _326 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _539;
                    do
                    {
                        float2 _521 = _512.xy / float2(_512.w);
                        float _522 = (_512.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _523 = _521.x;
                        float _527 = _521.y;
                        if (((((_523 >= 0.0) && (_523 <= 1.0)) && (_527 >= 0.0)) && (_527 <= 1.0)) && (_522 <= 1.0))
                        {
                            _539 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _521.xy, _522, level(0.0));
                            break;
                        }
                        _539 = 1.0;
                        break;
                    } while(false);
                    _540 = _539;
                }
                else
                {
                    _540 = _503;
                }
                _541 = _540;
            }
            else
            {
                _541 = _467;
            }
            _542 = _541;
        }
        else
        {
            _542 = _431;
        }
        _543 = _542;
    }
    else
    {
        _543 = 1.0;
    }
    float _578;
    if (true && ((_316 & 32u) != 0u))
    {
        float _572 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_285.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_285.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _578 = _543 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _572) : _572);
    }
    else
    {
        _578 = _543;
    }
    float _586 = dot(_277, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _595 = fast::clamp((PER_MATERIAL._0BumpScale_1BackLightScale_2_3.y * 2.0) - 1.0, 0.0, 1.0);
    float _598 = fast::clamp(_586, 0.0, 1.0);
    float3 _600 = ((CBPerViewGlobal.CV_SunColor.xyz * _578) * _598) * ((fast::clamp(0.1500000059604644775390625 - _586, 0.0, 1.0) * _595) + fast::clamp(_586 + 0.1500000059604644775390625, 0.0, 1.0));
    float3 _601 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _602 = -_601;
    float _603 = 1.0 - _251;
    float _604 = _603 * _603;
    float _605 = precise::max(_604, 0.001000000047497451305389404296875);
    float _606 = _605 * _605;
    float3 _608 = fast::normalize(_602 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _610 = fast::clamp(dot(_277, _608), 0.0, 1.0);
    float _614 = (((_610 * _606) - _610) * _610) + 1.0;
    float _617 = dot(_277, _602);
    float _618 = abs(_617);
    float _619 = _618 + 9.9999997473787516355514526367188e-06;
    float _625 = sqrt((((((-9.9999997473787516355514526367188e-06) - _618) * _606) + _619) * _619) + _606);
    float3 _640 = float3(fast::clamp(dot(_245, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    uint2 _656 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _658 = _656.x;
    uint _669 = ((uint(_217.y * float(_656.y)) * _658) + uint(_217.x * float(_658))) * 8u;
    float _671 = 6.0 - (_251 * 6.0);
    float4 _677 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(fast::clamp(dot(_602, _277), 0.0, 1.0), _251), level(0.0));
    float3 _680 = mix(_677.xxx, _677.yyy, _245);
    float3 _684;
    float3 _687;
    _684 = (mix(_245, _640, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _608), 0.0, 1.0), 5.0))) * ((_606 / (_614 * _614)) * (0.5 / ((_598 * _625) + (_619 * sqrt(((((-_598) * _606) + _598) * _598) + _606)))))) * _600;
    _687 = _600;
    float3 _685;
    float3 _688;
    float _690;
    int _692;
    uint _694;
    uint _696;
    int _699;
    float _689 = 0.0;
    int _691 = -1;
    uint _693 = Fwd_TileLightMask._m0[_669];
    uint _695 = 0u;
    for (;;)
    {
        _699 = _691;
        _694 = _693;
        _696 = _695;
        int _700;
        uint _702;
        uint _703;
        for (;;)
        {
            if (_696 < 8u)
            {
                _700 = int(spvFindLSB(_694 & uint((_699 < 31) ? (~((1 << ((_699 + 1) & 31)) - 1)) : 0)));
                if (_700 >= 0)
                {
                    _692 = _700;
                    break;
                }
                _703 = _696 + 1u;
                _702 = Fwd_TileLightMask._m0[_703 + _669];
                _699 = _700;
                _694 = _702;
                _696 = _703;
                continue;
            }
            else
            {
                _692 = _699;
                break;
            }
        }
        uint _724 = uint(_692) + (_696 * 32u);
        int _727 = int(Fwd_TiledLightsShadeInfo._m0[_724].lightType);
        if ((_692 < 0) || (_727 > 4))
        {
            break;
        }
        if (((_727 == 1) && (_689 < 1.0)) && true)
        {
            float3 _742 = Fwd_TiledLightsShadeInfo._m0[_724].posRad.xyz - _285;
            float _746 = dot(Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[0u].xyz, _742);
            float _750 = dot(Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[1u].xyz, _742);
            float _754 = dot(Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[2u].xyz, _742);
            float3 _755 = float3(_746, _750, _754);
            float3 _866;
            float3 _867;
            float _868;
            if (((abs(_746) < 1.0) && (abs(_750) < 1.0)) && (abs(_754) < 1.0))
            {
                float3 _766 = _755 * _755;
                float3 _767 = _766.yzx;
                float3 _768 = _766.zxy;
                float3 _781 = (_755 * sqrt((float3(1.0) - ((_767 + _768) * 0.5)) + ((_767 * _768) * 0.3333333432674407958984375))) * 1.0;
                float _787 = fast::clamp(fast::clamp(1.0 + dot(_781, -_781), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_724].attenuationParams)[1], 0.0, 1.0);
                float _803 = (1.0 - _689) * (((_787 * _787) * (3.0 - (2.0 * _787))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_724].attenuationParams)[0]);
                float _805 = float(Fwd_TiledLightsShadeInfo._m0[_724].resIndex & 65535u);
                float4 _809 = float4(_277, _805);
                float3 _819 = Fwd_TiledLightsShadeInfo._m0[_724].color.xyz * _803;
                float3 _830 = fast::normalize(reflect(_601, _277));
                float3 _836 = select((_742 + Fwd_TiledLightsShadeInfo._m0[_724].shadowMatrix[0u].xyz) / _830, (_742 + Fwd_TiledLightsShadeInfo._m0[_724].shadowMatrix[1u].xyz) / _830, _830 > float3(0.0));
                float4 _849 = float4((-_742) + (_830 * precise::min(precise::min(_836.x, _836.y), _836.z)), _805);
                float4 _853 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _849.xyz, uint(rint(_849.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_724].resIndex >> 24u) & 255u), _671)));
                _866 = _684 + ((((float3(_853.xyz) * _680).xyz * _819) * 1.0) * Fwd_TiledLightsShadeInfo._m0[_724].color.w);
                _867 = _687 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _809.xyz, uint(rint(_809.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_724].resIndex >> 16u) & 255u))).xyz).xyz * _819) * 1.0);
                _868 = _689 + _803;
            }
            else
            {
                _866 = _684;
                _867 = _687;
                _868 = _689;
            }
            _685 = _866;
            _688 = _867;
            _690 = _868;
        }
        else
        {
            _685 = _684;
            _688 = _687;
            _690 = _689;
        }
        _684 = _685;
        _687 = _688;
        _689 = _690;
        _691 = _692;
        _693 = _694;
        _695 = _696;
        continue;
    }
    float3 _872;
    float3 _874;
    _872 = _684;
    _874 = _687;
    uint _870;
    float3 _873;
    float3 _875;
    uint _877;
    int _879;
    uint _869 = _694;
    uint _876 = _696;
    int _878 = _692;
    for (;;)
    {
        if (_878 < 0)
        {
            break;
        }
        uint _977 = uint(_878) + (_876 * 32u);
        int _980 = int(Fwd_TiledLightsShadeInfo._m0[_977].lightType);
        float3 _984 = Fwd_TiledLightsShadeInfo._m0[_977].posRad.xyz - _285;
        float _987 = length(_984);
        if ((true && (_980 > 4)) && (_987 < Fwd_TiledLightsShadeInfo._m0[_977].posRad.w))
        {
            float3 _993 = fast::normalize(_984);
            float _1002 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_977].posRad.w - _987) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_977].posRad.w), 0.0, 1.0);
            float _1006 = 1.0 + (precise::max(_987 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_977].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_977].attenuationParams)[0]);
            float _1009 = (_1002 * _1002) / (_1006 * _1006);
            float3 _1010 = Fwd_TiledLightsShadeInfo._m0[_977].color.xyz * _1009;
            float3 _1107;
            bool _1108;
            bool _1109;
            if (_980 == 6)
            {
                float3 _1104;
                bool _1105;
                bool _1106;
                if (_1009 > 0.0)
                {
                    float4 _1068 = float4(_285, 1.0) * Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix;
                    float _1069 = _1068.w;
                    float2 _1072 = _1068.xy / float2(_1069);
                    float _1074 = _1072.x;
                    float _1075 = _1072.y;
                    bool _1081 = ((_1069 < 0.0) || (precise::min(_1074, _1075) < 0.0)) || (precise::max(_1074, _1075) > 1.0);
                    float3 _1098;
                    if (_1081)
                    {
                        _1098 = _1010;
                    }
                    else
                    {
                        float3 _1092 = float3(_1074, _1075, float(Fwd_TiledLightsShadeInfo._m0[_977].resIndex & 65535u));
                        _1098 = _1010 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _1092.xy, uint(rint(_1092.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_977].resIndex >> 16u) & 255u))).xxx;
                    }
                    _1104 = _1098;
                    _1105 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_977].shadowParams)[0] > 0.0) ? true : false;
                    _1106 = _1081 ? true : false;
                }
                else
                {
                    _1104 = _1010;
                    _1105 = false;
                    _1106 = false;
                }
                _1107 = _1104;
                _1108 = _1105;
                _1109 = _1106;
            }
            else
            {
                bool _1015 = _980 == 7;
                bool _1057;
                if (_1015)
                {
                    float3 _1018 = abs(_984);
                    float _1019 = _1018.x;
                    float _1020 = _1018.y;
                    float _1022 = _1018.z;
                    _1057 = Fwd_TiledLightsShadeInfo._m0[_977].resIndex != uint((((int(_1019 > _1020) * int(_1019 > _1022)) * int(_984.x == _1019)) + ((int(_1019 <= _1020) * int(_1020 > _1022)) * (2 + int(_984.y == _1020)))) + ((int(_1019 <= _1022) * int(_1020 <= _1022)) * (4 + int(_984.z == _1022))));
                }
                else
                {
                    _1057 = false;
                }
                _1107 = _1010;
                _1108 = _1015 ? true : false;
                _1109 = _1057;
            }
            float3 _2075;
            float3 _2076;
            if (!_1109)
            {
                float _1134;
                if (_1108)
                {
                    float4 _1121 = float4(_285, 1.0) * Fwd_TiledLightsShadeInfo._m0[_977].shadowMatrix;
                    _1134 = Fwd_ShadowPool.sample_compare(ssFwdComparison, (_1121.xy / float2(_1121.w)).xy, _1121.z - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_977].shadowParams)[1], level(0.0));
                }
                else
                {
                    _1134 = 1.0;
                }
                float _1141 = dot(_277, _993);
                float _1148 = fast::clamp(_1141, 0.0, 1.0);
                float3 _2071;
                float3 _2072;
                if (_980 == 8)
                {
                    float _1184 = float(Fwd_TiledLightsShadeInfo._m0[_977].resIndex & 65535u);
                    float3 _2069;
                    float3 _2070;
                    do
                    {
                        float3 _1191 = float3(Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[0].z);
                        float3 _1195 = float3(Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[1].z);
                        float3 _1199 = float3(Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[2].z);
                        float3 _1203 = float3(Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[3].z);
                        uint _1205 = uint(Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[0].w);
                        bool _1207 = Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[1].w != 0.0;
                        bool _1209 = Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[2].w != 0.0;
                        float3 _1219 = _1191 - in.in_var_TEXCOORD3.xyz;
                        bool _1221 = dot(_1219, cross(_1195 - _1191, _1203 - _1191)) < 0.0;
                        bool _1222 = !_1207;
                        if (_1221 && _1222)
                        {
                            _2069 = float3(0.0);
                            _2070 = float3(0.0);
                            break;
                        }
                        float _1227 = fast::clamp(_617, 0.0, 1.0);
                        float2 _1232 = (float2(precise::max(_604, 0.0199999995529651641845703125), sqrt(1.0 - _1227)) * 0.984375) + float2(0.0078125);
                        float4 _1236 = LTCTex_1.sample(SampStateTrilinearClamp, _1232, level(0.0));
                        float4 _1240 = LTCTex_2.sample(SampStateTrilinearClamp, _1232, level(0.0));
                        float3x3 _1247 = float3x3(float3(_1236.x, 0.0, _1236.z), float3(0.0, 1.0, 0.0), float3(_1236.y, 0.0, _1236.w));
                        float3 _1250 = fast::normalize(_602 - (_277 * _1227));
                        float3 _1251 = cross(_277, _1250);
                        float3 _2059;
                        float3 _2060;
                        if (_1205 == 1u)
                        {
                            float3x3 _1749 = float3x3(_1250, _1251, _277);
                            float3x3 _1750 = _1749 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1751 = _1219 * _1750;
                            float3 _1752 = _1195 - in.in_var_TEXCOORD3.xyz;
                            float3 _1753 = _1752 * _1750;
                            float3 _1754 = _1199 - in.in_var_TEXCOORD3.xyz;
                            float3 _1756 = _1203 - in.in_var_TEXCOORD3.xyz;
                            float3 _1757 = _1756 * _1750;
                            float3 _1800;
                            if (_1209)
                            {
                                float3 _1760 = _1753 - _1751;
                                float3 _1761 = _1757 - _1751;
                                float3 _1762 = cross(_1760, _1761);
                                float _1763 = dot(_1762, _1762);
                                float _1764 = dot(_1762, _1751);
                                float3 _1768 = ((_1762 * _1764) / float3(_1763)) - _1751;
                                float _1769 = dot(_1760, _1761);
                                float _1771 = 1.0 / dot(_1760, _1760);
                                float3 _1774 = _1761 - ((_1760 * _1769) * _1771);
                                float _1777 = dot(_1774, _1768) / dot(_1774, _1774);
                                float3 _1792 = float3(float2(0.125) + (float2((dot(_1760, _1768) * _1771) - ((_1769 * _1771) * _1777), _1777) * 0.75), _1184);
                                _1800 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1792.xy, uint(rint(_1792.z)), level(log(2048.0 * (abs(_1764) / powr(_1763, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1800 = float3(1.0);
                            }
                            float3 _1801 = fast::normalize(_1751);
                            float3 _1802 = fast::normalize(_1753);
                            float3 _1803 = fast::normalize(_1754 * _1750);
                            float3 _1804 = fast::normalize(_1757);
                            float _1805 = dot(_1801, _1802);
                            float _1806 = abs(_1805);
                            float _1814 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1806)) * _1806)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1806) * _1806));
                            float _1825 = dot(_1802, _1803);
                            float _1826 = abs(_1825);
                            float _1834 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1826)) * _1826)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1826) * _1826));
                            float _1846 = dot(_1803, _1804);
                            float _1847 = abs(_1846);
                            float _1855 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1847)) * _1847)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1847) * _1847));
                            float _1867 = dot(_1804, _1801);
                            float _1868 = abs(_1867);
                            float _1876 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1868)) * _1868)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1868) * _1868));
                            float3 _1887 = (((cross(_1801, _1802) * ((_1805 > 0.0) ? _1814 : ((0.5 * rsqrt(precise::max(1.0 - (_1805 * _1805), 1.0000000116860974230803549289703e-07))) - _1814))) + (cross(_1802, _1803) * ((_1825 > 0.0) ? _1834 : ((0.5 * rsqrt(precise::max(1.0 - (_1825 * _1825), 1.0000000116860974230803549289703e-07))) - _1834)))) + (cross(_1803, _1804) * ((_1846 > 0.0) ? _1855 : ((0.5 * rsqrt(precise::max(1.0 - (_1846 * _1846), 1.0000000116860974230803549289703e-07))) - _1855)))) + (cross(_1804, _1801) * ((_1867 > 0.0) ? _1876 : ((0.5 * rsqrt(precise::max(1.0 - (_1867 * _1867), 1.0000000116860974230803549289703e-07))) - _1876)));
                            float _1888 = length(_1887);
                            float _1889 = _1887.z;
                            float3x3 _1906 = _1749 * _1247;
                            float3 _1907 = _1219 * _1906;
                            float3 _1908 = _1752 * _1906;
                            float3 _1910 = _1756 * _1906;
                            float3 _1953;
                            if (_1209)
                            {
                                float3 _1913 = _1908 - _1907;
                                float3 _1914 = _1910 - _1907;
                                float3 _1915 = cross(_1913, _1914);
                                float _1916 = dot(_1915, _1915);
                                float _1917 = dot(_1915, _1907);
                                float3 _1921 = ((_1915 * _1917) / float3(_1916)) - _1907;
                                float _1922 = dot(_1913, _1914);
                                float _1924 = 1.0 / dot(_1913, _1913);
                                float3 _1927 = _1914 - ((_1913 * _1922) * _1924);
                                float _1930 = dot(_1927, _1921) / dot(_1927, _1927);
                                float3 _1945 = float3(float2(0.125) + (float2((dot(_1913, _1921) * _1924) - ((_1922 * _1924) * _1930), _1930) * 0.75), _1184);
                                _1953 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1945.xy, uint(rint(_1945.z)), level(log(2048.0 * (abs(_1917) / powr(_1916, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1953 = float3(1.0);
                            }
                            float3 _1954 = fast::normalize(_1907);
                            float3 _1955 = fast::normalize(_1908);
                            float3 _1956 = fast::normalize(_1754 * _1906);
                            float3 _1957 = fast::normalize(_1910);
                            float _1958 = dot(_1954, _1955);
                            float _1959 = abs(_1958);
                            float _1967 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1959)) * _1959)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1959) * _1959));
                            float _1978 = dot(_1955, _1956);
                            float _1979 = abs(_1978);
                            float _1987 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1979)) * _1979)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1979) * _1979));
                            float _1999 = dot(_1956, _1957);
                            float _2000 = abs(_1999);
                            float _2008 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2000)) * _2000)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2000) * _2000));
                            float _2020 = dot(_1957, _1954);
                            float _2021 = abs(_2020);
                            float _2029 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2021)) * _2021)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2021) * _2021));
                            float3 _2040 = (((cross(_1954, _1955) * ((_1958 > 0.0) ? _1967 : ((0.5 * rsqrt(precise::max(1.0 - (_1958 * _1958), 1.0000000116860974230803549289703e-07))) - _1967))) + (cross(_1955, _1956) * ((_1978 > 0.0) ? _1987 : ((0.5 * rsqrt(precise::max(1.0 - (_1978 * _1978), 1.0000000116860974230803549289703e-07))) - _1987)))) + (cross(_1956, _1957) * ((_1999 > 0.0) ? _2008 : ((0.5 * rsqrt(precise::max(1.0 - (_1999 * _1999), 1.0000000116860974230803549289703e-07))) - _2008)))) + (cross(_1957, _1954) * ((_2020 > 0.0) ? _2029 : ((0.5 * rsqrt(precise::max(1.0 - (_2020 * _2020), 1.0000000116860974230803549289703e-07))) - _2029)));
                            float _2041 = length(_2040);
                            float _2042 = _2040.z;
                            _2059 = float3(_1888 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1221 ? (-_1889) : _1889) / _1888) * 0.5) + 0.5, _1888) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1800;
                            _2060 = float3(_2041 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1221 ? (-_2042) : _2042) / _2041) * 0.5) + 0.5, _2041) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1953;
                        }
                        else
                        {
                            float3 _1747;
                            float3 _1748;
                            if (_1205 == 2u)
                            {
                                float3 _1270;
                                float3 _1272;
                                float3 _1274;
                                float3 _1509;
                                do
                                {
                                    float3x3 _1263 = float3x3(_1250, _1251, _277);
                                    float3 _1264 = _1219 * _1263;
                                    float3 _1266 = (_1195 - in.in_var_TEXCOORD3.xyz) * _1263;
                                    float3 _1268 = (_1199 - in.in_var_TEXCOORD3.xyz) * _1263;
                                    _1270 = (_1264 + _1268) * 0.5;
                                    _1272 = (_1266 - _1268) * 0.5;
                                    _1274 = (_1266 - _1264) * 0.5;
                                    float3 _1275 = _1270 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1276 = _1272 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1277 = _1274 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _1279 = dot(cross(_1276, _1277), _1275);
                                    bool _1280 = _1279 < 9.9999999747524270787835121154785e-07;
                                    if (_1222 && _1280)
                                    {
                                        _1509 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1207 && _1280) && (_1279 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1509 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1290 = dot(_1276, _1276);
                                    float _1291 = dot(_1277, _1277);
                                    float _1292 = dot(_1276, _1277);
                                    float _1294 = _1290 * _1291;
                                    float _1347;
                                    float _1348;
                                    float3 _1349;
                                    float3 _1350;
                                    if ((abs(_1292) / sqrt(_1294)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1307 = _1290 + _1291;
                                        float _1312 = 2.0 * sqrt(((-_1292) * _1292) + _1294);
                                        float _1315 = 0.5 * sqrt(_1307 - _1312);
                                        float _1318 = 0.5 * sqrt(_1307 + _1312);
                                        float _1319 = _1315 + _1318;
                                        float _1320 = _1315 - _1318;
                                        float _1321 = _1319 * _1319;
                                        float _1322 = _1320 * _1320;
                                        float3 _1341;
                                        float3 _1342;
                                        if (_1290 > _1291)
                                        {
                                            float3 _1334 = _1276 * _1292;
                                            _1341 = _1334 + (_1277 * (_1322 - _1290));
                                            _1342 = _1334 + (_1277 * (_1321 - _1290));
                                        }
                                        else
                                        {
                                            float3 _1327 = _1277 * _1292;
                                            _1341 = _1327 + (_1276 * (_1322 - _1291));
                                            _1342 = _1327 + (_1276 * (_1321 - _1291));
                                        }
                                        _1347 = 1.0 / _1322;
                                        _1348 = 1.0 / _1321;
                                        _1349 = fast::normalize(_1341);
                                        _1350 = fast::normalize(_1342);
                                    }
                                    else
                                    {
                                        float _1301 = 1.0 / _1290;
                                        float _1302 = 1.0 / _1291;
                                        _1347 = _1302;
                                        _1348 = _1301;
                                        _1349 = _1277 * sqrt(_1302);
                                        _1350 = _1276 * sqrt(_1301);
                                    }
                                    float3 _1351 = cross(_1350, _1349);
                                    float3 _1357;
                                    if (dot(_1275, _1351) < 0.0)
                                    {
                                        _1357 = _1351 * (-1.0);
                                    }
                                    else
                                    {
                                        _1357 = _1351;
                                    }
                                    float _1358 = dot(_1357, _1275);
                                    float _1360 = dot(_1350, _1275) / _1358;
                                    float _1362 = dot(_1349, _1275) / _1358;
                                    float _1363 = _1358 * _1358;
                                    float _1364 = _1348 * _1363;
                                    float _1365 = _1347 * _1363;
                                    float _1366 = _1364 * _1365;
                                    float _1368 = 1.0 + (_1360 * _1360);
                                    float _1369 = _1362 * _1362;
                                    float4 _1379 = float4(_1366, ((_1366 * (_1368 + _1369)) - _1364) - _1365, (1.0 - (_1364 * _1368)) - (_1365 * (1.0 + _1369)), 1.0);
                                    float2 _1381 = _1379.yz * float2(0.3333333432674407958984375);
                                    float _1383 = _1381.y;
                                    float _1384 = _1381.x;
                                    float _1385 = -_1383;
                                    float _1387 = (_1385 * _1383) + _1384;
                                    float _1388 = -_1384;
                                    float _1390 = (_1388 * _1383) + _1366;
                                    float _1393 = dot(float2(_1383, _1388), float4(_1379.x, _1381.x, _1381.y, _1379.w).xy);
                                    float _1403 = sqrt(dot(float2(4.0 * _1387, -_1390), float3(_1387, _1390, _1393).zy));
                                    float _1406 = precise::atan2(_1403, -((((-2.0) * _1383) * _1387) + _1390)) * 0.3333333432674407958984375;
                                    float _1409 = 2.0 * sqrt(-_1387);
                                    float _1411 = _1409 * cos(_1406);
                                    float _1414 = _1409 * cos(_1406 + 2.0943334102630615234375);
                                    float _1419 = (((_1411 + _1414) > (2.0 * _1383)) ? _1411 : _1414) - _1383;
                                    float _1420 = -_1366;
                                    float _1422 = 2.0 * _1384;
                                    float _1428 = precise::atan2(_1366 * _1403, -((_1420 * _1390) + (_1422 * _1393))) * 0.3333333432674407958984375;
                                    float _1431 = 2.0 * sqrt(-_1393);
                                    float _1433 = _1431 * cos(_1428);
                                    float _1436 = _1431 * cos(_1428 + 2.0943334102630615234375);
                                    float _1440 = (((_1433 + _1436) < _1422) ? _1433 : _1436) + _1384;
                                    float _1443 = ((-_1419) * _1440) - _1420;
                                    float _1451 = _1420 / _1440;
                                    float _1452 = ((_1384 * _1443) - (_1383 * (_1419 * _1420))) / ((_1385 * _1443) + (_1384 * _1440));
                                    float3 _1453 = float3(_1451, _1452, _1419);
                                    float3 _1468;
                                    if ((_1451 < _1452) && (_1451 < _1419))
                                    {
                                        _1468 = _1453.yxz;
                                    }
                                    else
                                    {
                                        float3 _1466;
                                        if ((_1419 < _1451) && (_1419 < _1452))
                                        {
                                            _1466 = _1453.xzy;
                                        }
                                        else
                                        {
                                            _1466 = _1453;
                                        }
                                        _1468 = _1466;
                                    }
                                    float _1483 = -_1468.y;
                                    float _1485 = sqrt(_1483 / _1468.z);
                                    float _1487 = sqrt(_1483 / _1468.x);
                                    float _1495 = (_1485 * _1487) * rsqrt((1.0 + (_1485 * _1485)) * (1.0 + (_1487 * _1487)));
                                    _1509 = float3(_1495 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1364 * _1360) / (_1364 - _1468.y), (_1365 * _1362) / (_1365 - _1468.y), 1.0) * transpose(float3x3(_1350, _1349, _1357))).z * 0.5) + 0.5, _1495) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1746;
                                do
                                {
                                    float3 _1512 = _1270 * _1247;
                                    float3 _1513 = _1272 * _1247;
                                    float3 _1514 = _1274 * _1247;
                                    float _1516 = dot(cross(_1513, _1514), _1512);
                                    bool _1517 = _1516 < 9.9999999747524270787835121154785e-07;
                                    if (_1222 && _1517)
                                    {
                                        _1746 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1207 && _1517) && (_1516 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1746 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1527 = dot(_1513, _1513);
                                    float _1528 = dot(_1514, _1514);
                                    float _1529 = dot(_1513, _1514);
                                    float _1531 = _1527 * _1528;
                                    float _1584;
                                    float _1585;
                                    float3 _1586;
                                    float3 _1587;
                                    if ((abs(_1529) / sqrt(_1531)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1544 = _1527 + _1528;
                                        float _1549 = 2.0 * sqrt(((-_1529) * _1529) + _1531);
                                        float _1552 = 0.5 * sqrt(_1544 - _1549);
                                        float _1555 = 0.5 * sqrt(_1544 + _1549);
                                        float _1556 = _1552 + _1555;
                                        float _1557 = _1552 - _1555;
                                        float _1558 = _1556 * _1556;
                                        float _1559 = _1557 * _1557;
                                        float3 _1578;
                                        float3 _1579;
                                        if (_1527 > _1528)
                                        {
                                            float3 _1571 = _1513 * _1529;
                                            _1578 = _1571 + (_1514 * (_1559 - _1527));
                                            _1579 = _1571 + (_1514 * (_1558 - _1527));
                                        }
                                        else
                                        {
                                            float3 _1564 = _1514 * _1529;
                                            _1578 = _1564 + (_1513 * (_1559 - _1528));
                                            _1579 = _1564 + (_1513 * (_1558 - _1528));
                                        }
                                        _1584 = 1.0 / _1559;
                                        _1585 = 1.0 / _1558;
                                        _1586 = fast::normalize(_1578);
                                        _1587 = fast::normalize(_1579);
                                    }
                                    else
                                    {
                                        float _1538 = 1.0 / _1527;
                                        float _1539 = 1.0 / _1528;
                                        _1584 = _1539;
                                        _1585 = _1538;
                                        _1586 = _1514 * sqrt(_1539);
                                        _1587 = _1513 * sqrt(_1538);
                                    }
                                    float3 _1588 = cross(_1587, _1586);
                                    float3 _1594;
                                    if (dot(_1512, _1588) < 0.0)
                                    {
                                        _1594 = _1588 * (-1.0);
                                    }
                                    else
                                    {
                                        _1594 = _1588;
                                    }
                                    float _1595 = dot(_1594, _1512);
                                    float _1597 = dot(_1587, _1512) / _1595;
                                    float _1599 = dot(_1586, _1512) / _1595;
                                    float _1600 = _1595 * _1595;
                                    float _1601 = _1585 * _1600;
                                    float _1602 = _1584 * _1600;
                                    float _1603 = _1601 * _1602;
                                    float _1605 = 1.0 + (_1597 * _1597);
                                    float _1606 = _1599 * _1599;
                                    float4 _1616 = float4(_1603, ((_1603 * (_1605 + _1606)) - _1601) - _1602, (1.0 - (_1601 * _1605)) - (_1602 * (1.0 + _1606)), 1.0);
                                    float2 _1618 = _1616.yz * float2(0.3333333432674407958984375);
                                    float _1620 = _1618.y;
                                    float _1621 = _1618.x;
                                    float _1622 = -_1620;
                                    float _1624 = (_1622 * _1620) + _1621;
                                    float _1625 = -_1621;
                                    float _1627 = (_1625 * _1620) + _1603;
                                    float _1630 = dot(float2(_1620, _1625), float4(_1616.x, _1618.x, _1618.y, _1616.w).xy);
                                    float _1640 = sqrt(dot(float2(4.0 * _1624, -_1627), float3(_1624, _1627, _1630).zy));
                                    float _1643 = precise::atan2(_1640, -((((-2.0) * _1620) * _1624) + _1627)) * 0.3333333432674407958984375;
                                    float _1646 = 2.0 * sqrt(-_1624);
                                    float _1648 = _1646 * cos(_1643);
                                    float _1651 = _1646 * cos(_1643 + 2.0943334102630615234375);
                                    float _1656 = (((_1648 + _1651) > (2.0 * _1620)) ? _1648 : _1651) - _1620;
                                    float _1657 = -_1603;
                                    float _1659 = 2.0 * _1621;
                                    float _1665 = precise::atan2(_1603 * _1640, -((_1657 * _1627) + (_1659 * _1630))) * 0.3333333432674407958984375;
                                    float _1668 = 2.0 * sqrt(-_1630);
                                    float _1670 = _1668 * cos(_1665);
                                    float _1673 = _1668 * cos(_1665 + 2.0943334102630615234375);
                                    float _1677 = (((_1670 + _1673) < _1659) ? _1670 : _1673) + _1621;
                                    float _1680 = ((-_1656) * _1677) - _1657;
                                    float _1688 = _1657 / _1677;
                                    float _1689 = ((_1621 * _1680) - (_1620 * (_1656 * _1657))) / ((_1622 * _1680) + (_1621 * _1677));
                                    float3 _1690 = float3(_1688, _1689, _1656);
                                    float3 _1705;
                                    if ((_1688 < _1689) && (_1688 < _1656))
                                    {
                                        _1705 = _1690.yxz;
                                    }
                                    else
                                    {
                                        float3 _1703;
                                        if ((_1656 < _1688) && (_1656 < _1689))
                                        {
                                            _1703 = _1690.xzy;
                                        }
                                        else
                                        {
                                            _1703 = _1690;
                                        }
                                        _1705 = _1703;
                                    }
                                    float _1720 = -_1705.y;
                                    float _1722 = sqrt(_1720 / _1705.z);
                                    float _1724 = sqrt(_1720 / _1705.x);
                                    float _1732 = (_1722 * _1724) * rsqrt((1.0 + (_1722 * _1722)) * (1.0 + (_1724 * _1724)));
                                    _1746 = float3(_1732 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1601 * _1597) / (_1601 - _1705.y), (_1602 * _1599) / (_1602 - _1705.y), 1.0) * transpose(float3x3(_1587, _1586, _1594))).z * 0.5) + 0.5, _1732) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1747 = _1509;
                                _1748 = _1746;
                            }
                            else
                            {
                                _1747 = float3(0.0);
                                _1748 = float3(0.0);
                            }
                            _2059 = _1747;
                            _2060 = _1748;
                        }
                        _2069 = _2060 * (((_245 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_977].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _277), 0.0, 1.0)) * _1240.x) + ((float3(1.0) - _245) * _1240.y));
                        _2070 = _2059;
                        break;
                    } while(false);
                    _2071 = _2069;
                    _2072 = _2070;
                }
                else
                {
                    float3 _1154 = ((_1107 * _1134) * _1148) * ((fast::clamp(0.1500000059604644775390625 - _1141, 0.0, 1.0) * _595) + fast::clamp(_1141 + 0.1500000059604644775390625, 0.0, 1.0));
                    float3 _1156 = fast::normalize(_602 + _993);
                    float _1158 = fast::clamp(dot(_277, _1156), 0.0, 1.0);
                    float _1162 = (((_1158 * _606) - _1158) * _1158) + 1.0;
                    _2071 = (mix(_245, _640, float3(powr(1.0 - fast::clamp(dot(_993, _1156), 0.0, 1.0), 5.0))) * ((_606 / (_1162 * _1162)) * (0.5 / ((_1148 * _625) + (_619 * sqrt(((((-_1148) * _606) + _1148) * _1148) + _606)))))) * _1154;
                    _2072 = _1154;
                }
                _2075 = _872 + _2071;
                _2076 = _874 + _2072;
            }
            else
            {
                _2075 = _872;
                _2076 = _874;
            }
            _873 = _2075;
            _875 = _2076;
        }
        else
        {
            _873 = _872;
            _875 = _874;
        }
        _870 = _869;
        _877 = _876;
        int _2079;
        uint _2081;
        uint _2082;
        int _2078 = _878;
        for (;;)
        {
            if (_877 < 8u)
            {
                _2079 = int(spvFindLSB(_870 & uint((_2078 < 31) ? (~((1 << ((_2078 + 1) & 31)) - 1)) : 0)));
                if (_2079 >= 0)
                {
                    _879 = _2079;
                    break;
                }
                _2082 = _877 + 1u;
                _2081 = Fwd_TileLightMask._m0[_2082 + _669];
                _2078 = _2079;
                _870 = _2081;
                _877 = _2082;
                continue;
            }
            else
            {
                _879 = _2078;
                break;
            }
        }
        _869 = _870;
        _872 = _873;
        _874 = _875;
        _876 = _877;
        _878 = _879;
        continue;
    }
    float3 _916 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _930 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, (_217 + ((float2(_267.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _916, _916 * _874, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), _872, mix(_245, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_617, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _251)))));
    float4 _934 = float4(_930, 1.0);
    float _969 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _2105;
    if (abs(_969) > 0.00999999977648258209228515625)
    {
        _2105 = (exp(_969 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _969;
    }
    else
    {
        _2105 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _2106 = length(in.in_var_TEXCOORD3.xyz);
    float _2116 = fast::clamp((_2106 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _2126 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_2105 * (_2106 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_2116 * (2.0 - _2116)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _2130 = fast::clamp((_285.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _2155 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_2130 * (2.0 - _2130)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_2106 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_601, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _2126).xyz, _934.xyz, float3(fast::clamp(_2126, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_2155.x, _2155.y, _2155.z, _934.w);
    return out;
}

