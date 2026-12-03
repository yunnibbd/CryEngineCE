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

constant spvUnsafeArray<float, 4> _183 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _184 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _185 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _186 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _187 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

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
    float2 _219 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
    int2 _226 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_187[_226.y & 3][_226.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _246 = tintTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _247 = _246.xyz;
    float4 _251 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _253 = PER_MATERIAL.MatSpecColor.w * _251.x;
    float4 _269 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0_1_2_3BumpMapTile.w));
    float3 _270 = float3(_269.y, _269.x, _204.z);
    float2 _271 = _269.yx;
    _270.z = sqrt(fast::clamp(1.0 + dot(_271, -_271), 0.0, 1.0));
    float3 _279 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, (cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * (gl_FrontFacing ? 1.0 : (-1.0))) * _270);
    float3 _287 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _318 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _542;
    if (_318 != 0u)
    {
        float4 _328 = float4(_287, 1.0);
        float4 _330 = _328 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _336 = _330.xy / float2(_330.w);
        float _430;
        bool _431;
        do
        {
            float _341 = (_330.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _342 = _336.x;
            float _346 = _336.y;
            if (((((_342 >= 0.0) && (_342 <= 1.0)) && (_346 >= 0.0)) && (_346 <= 1.0)) && (_341 <= 1.0))
            {
                float _429;
                if (false || ((_318 & 16u) != 0u))
                {
                    _429 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _336.xy, _341, level(0.0));
                }
                else
                {
                    float2 _364 = Fwd_ShadowNoise.sample(ssPointWrap, ((_336 * 1000.0) * 16.5), level(0.0)).xy * (float2(1.10000002384185791015625) * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _366 = _364.y;
                    float4 _368 = float4(_364.x, -_366, _366, _364.x);
                    float _370;
                    _370 = 0.0;
                    for (int _373 = 0; float(_373) < 2.0; )
                    {
                        float4 _382 = _368.zwxy;
                        float4 _386 = _336.xyxy;
                        float4 _387 = _386 + ((_368 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_373].xxww) + (_382 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_373].yyzz));
                        float2 _400 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_387.xy, _341).xy, _341, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_387.zw, _341).xy, _341, level(0.0)));
                        int _401 = _373 + 1;
                        float4 _409 = _386 + ((_368 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_401].xxww) + (_382 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_401].yyzz));
                        float2 _422 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_409.xy, _341).xy, _341, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_409.zw, _341).xy, _341, level(0.0)));
                        _370 += dot(float4(_400.x, _400.y, _422.x, _422.y), float4(0.25));
                        _373 += 2;
                        continue;
                    }
                    _429 = powr(_370, 2.0);
                }
                _430 = _429;
                _431 = true;
                break;
            }
            _430 = 1.0;
            _431 = false;
            break;
        } while(false);
        float _541;
        if ((!_431) && ((_318 & 2u) != 0u))
        {
            float4 _439 = _328 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _466;
            bool _467;
            do
            {
                float2 _448 = _439.xy / float2(_439.w);
                float _449 = (_439.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _450 = _448.x;
                float _454 = _448.y;
                if (((((_450 >= 0.0) && (_450 <= 1.0)) && (_454 >= 0.0)) && (_454 <= 1.0)) && (_449 <= 1.0))
                {
                    _466 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _448.xy, _449, level(0.0));
                    _467 = true;
                    break;
                }
                _466 = 1.0;
                _467 = false;
                break;
            } while(false);
            float _540;
            if ((!_467) && ((_318 & 4u) != 0u))
            {
                float4 _475 = _328 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _502;
                bool _503;
                do
                {
                    float2 _484 = _475.xy / float2(_475.w);
                    float _485 = (_475.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _486 = _484.x;
                    float _490 = _484.y;
                    if (((((_486 >= 0.0) && (_486 <= 1.0)) && (_490 >= 0.0)) && (_490 <= 1.0)) && (_485 <= 1.0))
                    {
                        _502 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _484.xy, _485, level(0.0));
                        _503 = true;
                        break;
                    }
                    _502 = 1.0;
                    _503 = false;
                    break;
                } while(false);
                float _539;
                if ((!_503) && ((_318 & 8u) != 0u))
                {
                    float4 _511 = _328 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _538;
                    do
                    {
                        float2 _520 = _511.xy / float2(_511.w);
                        float _521 = (_511.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _522 = _520.x;
                        float _526 = _520.y;
                        if (((((_522 >= 0.0) && (_522 <= 1.0)) && (_526 >= 0.0)) && (_526 <= 1.0)) && (_521 <= 1.0))
                        {
                            _538 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _520.xy, _521, level(0.0));
                            break;
                        }
                        _538 = 1.0;
                        break;
                    } while(false);
                    _539 = _538;
                }
                else
                {
                    _539 = _502;
                }
                _540 = _539;
            }
            else
            {
                _540 = _466;
            }
            _541 = _540;
        }
        else
        {
            _541 = _430;
        }
        _542 = _541;
    }
    else
    {
        _542 = 1.0;
    }
    float _577;
    if (true && ((_318 & 32u) != 0u))
    {
        float _571 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_287.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_287.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _577 = _542 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _571) : _571);
    }
    else
    {
        _577 = _542;
    }
    float _585 = dot(_279, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _594 = fast::clamp((PER_MATERIAL._0BumpScale_1BackLightScale_2_3.y * 2.0) - 1.0, 0.0, 1.0);
    float _597 = fast::clamp(_585, 0.0, 1.0);
    float3 _599 = ((CBPerViewGlobal.CV_SunColor.xyz * _577) * _597) * ((fast::clamp(0.1500000059604644775390625 - _585, 0.0, 1.0) * _594) + fast::clamp(_585 + 0.1500000059604644775390625, 0.0, 1.0));
    float3 _600 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _601 = -_600;
    float _602 = 1.0 - _253;
    float _603 = _602 * _602;
    float _604 = precise::max(_603, 0.001000000047497451305389404296875);
    float _605 = _604 * _604;
    float3 _607 = fast::normalize(_601 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _609 = fast::clamp(dot(_279, _607), 0.0, 1.0);
    float _613 = (((_609 * _605) - _609) * _609) + 1.0;
    float _616 = dot(_279, _601);
    float _617 = abs(_616);
    float _618 = _617 + 9.9999997473787516355514526367188e-06;
    float _624 = sqrt((((((-9.9999997473787516355514526367188e-06) - _617) * _605) + _618) * _618) + _605);
    float3 _639 = float3(fast::clamp(dot(_247, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    uint2 _655 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _657 = _655.x;
    uint _668 = ((uint(_219.y * float(_655.y)) * _657) + uint(_219.x * float(_657))) * 8u;
    float _670 = 6.0 - (_253 * 6.0);
    float4 _676 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(fast::clamp(dot(_601, _279), 0.0, 1.0), _253), level(0.0));
    float3 _679 = mix(_676.xxx, _676.yyy, _247);
    float3 _683;
    float3 _686;
    _683 = (mix(_247, _639, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _607), 0.0, 1.0), 5.0))) * ((_605 / (_613 * _613)) * (0.5 / ((_597 * _624) + (_618 * sqrt(((((-_597) * _605) + _597) * _597) + _605)))))) * _599;
    _686 = _599;
    float3 _684;
    float3 _687;
    float _689;
    int _691;
    uint _693;
    uint _695;
    int _698;
    float _688 = 0.0;
    int _690 = -1;
    uint _692 = Fwd_TileLightMask._m0[_668];
    uint _694 = 0u;
    for (;;)
    {
        _698 = _690;
        _693 = _692;
        _695 = _694;
        int _699;
        uint _701;
        uint _702;
        for (;;)
        {
            if (_695 < 8u)
            {
                _699 = int(spvFindLSB(_693 & uint((_698 < 31) ? (~((1 << ((_698 + 1) & 31)) - 1)) : 0)));
                if (_699 >= 0)
                {
                    _691 = _699;
                    break;
                }
                _702 = _695 + 1u;
                _701 = Fwd_TileLightMask._m0[_702 + _668];
                _698 = _699;
                _693 = _701;
                _695 = _702;
                continue;
            }
            else
            {
                _691 = _698;
                break;
            }
        }
        uint _723 = uint(_691) + (_695 * 32u);
        int _726 = int(Fwd_TiledLightsShadeInfo._m0[_723].lightType);
        if ((_691 < 0) || (_726 > 4))
        {
            break;
        }
        if (((_726 == 1) && (_688 < 1.0)) && true)
        {
            float3 _741 = Fwd_TiledLightsShadeInfo._m0[_723].posRad.xyz - _287;
            float _745 = dot(Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[0u].xyz, _741);
            float _749 = dot(Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[1u].xyz, _741);
            float _753 = dot(Fwd_TiledLightsShadeInfo._m0[_723].projectorMatrix[2u].xyz, _741);
            float3 _754 = float3(_745, _749, _753);
            float3 _865;
            float3 _866;
            float _867;
            if (((abs(_745) < 1.0) && (abs(_749) < 1.0)) && (abs(_753) < 1.0))
            {
                float3 _765 = _754 * _754;
                float3 _766 = _765.yzx;
                float3 _767 = _765.zxy;
                float3 _780 = (_754 * sqrt((float3(1.0) - ((_766 + _767) * 0.5)) + ((_766 * _767) * 0.3333333432674407958984375))) * 1.0;
                float _786 = fast::clamp(fast::clamp(1.0 + dot(_780, -_780), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_723].attenuationParams)[1], 0.0, 1.0);
                float _802 = (1.0 - _688) * (((_786 * _786) * (3.0 - (2.0 * _786))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_723].attenuationParams)[0]);
                float _804 = float(Fwd_TiledLightsShadeInfo._m0[_723].resIndex & 65535u);
                float4 _808 = float4(_279, _804);
                float3 _818 = Fwd_TiledLightsShadeInfo._m0[_723].color.xyz * _802;
                float3 _829 = fast::normalize(reflect(_600, _279));
                float3 _835 = select((_741 + Fwd_TiledLightsShadeInfo._m0[_723].shadowMatrix[0u].xyz) / _829, (_741 + Fwd_TiledLightsShadeInfo._m0[_723].shadowMatrix[1u].xyz) / _829, _829 > float3(0.0));
                float4 _848 = float4((-_741) + (_829 * precise::min(precise::min(_835.x, _835.y), _835.z)), _804);
                float4 _852 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _848.xyz, uint(rint(_848.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_723].resIndex >> 24u) & 255u), _670)));
                _865 = _683 + ((((float3(_852.xyz) * _679).xyz * _818) * 1.0) * Fwd_TiledLightsShadeInfo._m0[_723].color.w);
                _866 = _686 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _808.xyz, uint(rint(_808.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_723].resIndex >> 16u) & 255u))).xyz).xyz * _818) * 1.0);
                _867 = _688 + _802;
            }
            else
            {
                _865 = _683;
                _866 = _686;
                _867 = _688;
            }
            _684 = _865;
            _687 = _866;
            _689 = _867;
        }
        else
        {
            _684 = _683;
            _687 = _686;
            _689 = _688;
        }
        _683 = _684;
        _686 = _687;
        _688 = _689;
        _690 = _691;
        _692 = _693;
        _694 = _695;
        continue;
    }
    float3 _871;
    float3 _873;
    _871 = _683;
    _873 = _686;
    uint _869;
    float3 _872;
    float3 _874;
    uint _876;
    int _878;
    uint _868 = _693;
    uint _875 = _695;
    int _877 = _691;
    for (;;)
    {
        if (_877 < 0)
        {
            break;
        }
        uint _976 = uint(_877) + (_875 * 32u);
        int _979 = int(Fwd_TiledLightsShadeInfo._m0[_976].lightType);
        float3 _983 = Fwd_TiledLightsShadeInfo._m0[_976].posRad.xyz - _287;
        float _986 = length(_983);
        if ((true && (_979 > 4)) && (_986 < Fwd_TiledLightsShadeInfo._m0[_976].posRad.w))
        {
            float3 _992 = fast::normalize(_983);
            float _1001 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_976].posRad.w - _986) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_976].posRad.w), 0.0, 1.0);
            float _1005 = 1.0 + (precise::max(_986 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_976].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_976].attenuationParams)[0]);
            float _1008 = (_1001 * _1001) / (_1005 * _1005);
            float3 _1009 = Fwd_TiledLightsShadeInfo._m0[_976].color.xyz * _1008;
            float3 _1106;
            bool _1107;
            bool _1108;
            if (_979 == 6)
            {
                float3 _1103;
                bool _1104;
                bool _1105;
                if (_1008 > 0.0)
                {
                    float4 _1067 = float4(_287, 1.0) * Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix;
                    float _1068 = _1067.w;
                    float2 _1071 = _1067.xy / float2(_1068);
                    float _1073 = _1071.x;
                    float _1074 = _1071.y;
                    bool _1080 = ((_1068 < 0.0) || (precise::min(_1073, _1074) < 0.0)) || (precise::max(_1073, _1074) > 1.0);
                    float3 _1097;
                    if (_1080)
                    {
                        _1097 = _1009;
                    }
                    else
                    {
                        float3 _1091 = float3(_1073, _1074, float(Fwd_TiledLightsShadeInfo._m0[_976].resIndex & 65535u));
                        _1097 = _1009 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _1091.xy, uint(rint(_1091.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_976].resIndex >> 16u) & 255u))).xxx;
                    }
                    _1103 = _1097;
                    _1104 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_976].shadowParams)[0] > 0.0) ? true : false;
                    _1105 = _1080 ? true : false;
                }
                else
                {
                    _1103 = _1009;
                    _1104 = false;
                    _1105 = false;
                }
                _1106 = _1103;
                _1107 = _1104;
                _1108 = _1105;
            }
            else
            {
                bool _1014 = _979 == 7;
                bool _1056;
                if (_1014)
                {
                    float3 _1017 = abs(_983);
                    float _1018 = _1017.x;
                    float _1019 = _1017.y;
                    float _1021 = _1017.z;
                    _1056 = Fwd_TiledLightsShadeInfo._m0[_976].resIndex != uint((((int(_1018 > _1019) * int(_1018 > _1021)) * int(_983.x == _1018)) + ((int(_1018 <= _1019) * int(_1019 > _1021)) * (2 + int(_983.y == _1019)))) + ((int(_1018 <= _1021) * int(_1019 <= _1021)) * (4 + int(_983.z == _1021))));
                }
                else
                {
                    _1056 = false;
                }
                _1106 = _1009;
                _1107 = _1014 ? true : false;
                _1108 = _1056;
            }
            float3 _2074;
            float3 _2075;
            if (!_1108)
            {
                float _1133;
                if (_1107)
                {
                    float4 _1120 = float4(_287, 1.0) * Fwd_TiledLightsShadeInfo._m0[_976].shadowMatrix;
                    _1133 = Fwd_ShadowPool.sample_compare(ssFwdComparison, (_1120.xy / float2(_1120.w)).xy, _1120.z - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_976].shadowParams)[1], level(0.0));
                }
                else
                {
                    _1133 = 1.0;
                }
                float _1140 = dot(_279, _992);
                float _1147 = fast::clamp(_1140, 0.0, 1.0);
                float3 _2070;
                float3 _2071;
                if (_979 == 8)
                {
                    float _1183 = float(Fwd_TiledLightsShadeInfo._m0[_976].resIndex & 65535u);
                    float3 _2068;
                    float3 _2069;
                    do
                    {
                        float3 _1190 = float3(Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[0].z);
                        float3 _1194 = float3(Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[1].z);
                        float3 _1198 = float3(Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[2].z);
                        float3 _1202 = float3(Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[3].z);
                        uint _1204 = uint(Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[0].w);
                        bool _1206 = Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[1].w != 0.0;
                        bool _1208 = Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[2].w != 0.0;
                        float3 _1218 = _1190 - in.in_var_TEXCOORD3.xyz;
                        bool _1220 = dot(_1218, cross(_1194 - _1190, _1202 - _1190)) < 0.0;
                        bool _1221 = !_1206;
                        if (_1220 && _1221)
                        {
                            _2068 = float3(0.0);
                            _2069 = float3(0.0);
                            break;
                        }
                        float _1226 = fast::clamp(_616, 0.0, 1.0);
                        float2 _1231 = (float2(precise::max(_603, 0.0199999995529651641845703125), sqrt(1.0 - _1226)) * 0.984375) + float2(0.0078125);
                        float4 _1235 = LTCTex_1.sample(SampStateTrilinearClamp, _1231, level(0.0));
                        float4 _1239 = LTCTex_2.sample(SampStateTrilinearClamp, _1231, level(0.0));
                        float3x3 _1246 = float3x3(float3(_1235.x, 0.0, _1235.z), float3(0.0, 1.0, 0.0), float3(_1235.y, 0.0, _1235.w));
                        float3 _1249 = fast::normalize(_601 - (_279 * _1226));
                        float3 _1250 = cross(_279, _1249);
                        float3 _2058;
                        float3 _2059;
                        if (_1204 == 1u)
                        {
                            float3x3 _1748 = float3x3(_1249, _1250, _279);
                            float3x3 _1749 = _1748 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1750 = _1218 * _1749;
                            float3 _1751 = _1194 - in.in_var_TEXCOORD3.xyz;
                            float3 _1752 = _1751 * _1749;
                            float3 _1753 = _1198 - in.in_var_TEXCOORD3.xyz;
                            float3 _1755 = _1202 - in.in_var_TEXCOORD3.xyz;
                            float3 _1756 = _1755 * _1749;
                            float3 _1799;
                            if (_1208)
                            {
                                float3 _1759 = _1752 - _1750;
                                float3 _1760 = _1756 - _1750;
                                float3 _1761 = cross(_1759, _1760);
                                float _1762 = dot(_1761, _1761);
                                float _1763 = dot(_1761, _1750);
                                float3 _1767 = ((_1761 * _1763) / float3(_1762)) - _1750;
                                float _1768 = dot(_1759, _1760);
                                float _1770 = 1.0 / dot(_1759, _1759);
                                float3 _1773 = _1760 - ((_1759 * _1768) * _1770);
                                float _1776 = dot(_1773, _1767) / dot(_1773, _1773);
                                float3 _1791 = float3(float2(0.125) + (float2((dot(_1759, _1767) * _1770) - ((_1768 * _1770) * _1776), _1776) * 0.75), _1183);
                                _1799 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1791.xy, uint(rint(_1791.z)), level(log(2048.0 * (abs(_1763) / powr(_1762, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1799 = float3(1.0);
                            }
                            float3 _1800 = fast::normalize(_1750);
                            float3 _1801 = fast::normalize(_1752);
                            float3 _1802 = fast::normalize(_1753 * _1749);
                            float3 _1803 = fast::normalize(_1756);
                            float _1804 = dot(_1800, _1801);
                            float _1805 = abs(_1804);
                            float _1813 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1805)) * _1805)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1805) * _1805));
                            float _1824 = dot(_1801, _1802);
                            float _1825 = abs(_1824);
                            float _1833 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1825)) * _1825)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1825) * _1825));
                            float _1845 = dot(_1802, _1803);
                            float _1846 = abs(_1845);
                            float _1854 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1846)) * _1846)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1846) * _1846));
                            float _1866 = dot(_1803, _1800);
                            float _1867 = abs(_1866);
                            float _1875 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1867)) * _1867)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1867) * _1867));
                            float3 _1886 = (((cross(_1800, _1801) * ((_1804 > 0.0) ? _1813 : ((0.5 * rsqrt(precise::max(1.0 - (_1804 * _1804), 1.0000000116860974230803549289703e-07))) - _1813))) + (cross(_1801, _1802) * ((_1824 > 0.0) ? _1833 : ((0.5 * rsqrt(precise::max(1.0 - (_1824 * _1824), 1.0000000116860974230803549289703e-07))) - _1833)))) + (cross(_1802, _1803) * ((_1845 > 0.0) ? _1854 : ((0.5 * rsqrt(precise::max(1.0 - (_1845 * _1845), 1.0000000116860974230803549289703e-07))) - _1854)))) + (cross(_1803, _1800) * ((_1866 > 0.0) ? _1875 : ((0.5 * rsqrt(precise::max(1.0 - (_1866 * _1866), 1.0000000116860974230803549289703e-07))) - _1875)));
                            float _1887 = length(_1886);
                            float _1888 = _1886.z;
                            float3x3 _1905 = _1748 * _1246;
                            float3 _1906 = _1218 * _1905;
                            float3 _1907 = _1751 * _1905;
                            float3 _1909 = _1755 * _1905;
                            float3 _1952;
                            if (_1208)
                            {
                                float3 _1912 = _1907 - _1906;
                                float3 _1913 = _1909 - _1906;
                                float3 _1914 = cross(_1912, _1913);
                                float _1915 = dot(_1914, _1914);
                                float _1916 = dot(_1914, _1906);
                                float3 _1920 = ((_1914 * _1916) / float3(_1915)) - _1906;
                                float _1921 = dot(_1912, _1913);
                                float _1923 = 1.0 / dot(_1912, _1912);
                                float3 _1926 = _1913 - ((_1912 * _1921) * _1923);
                                float _1929 = dot(_1926, _1920) / dot(_1926, _1926);
                                float3 _1944 = float3(float2(0.125) + (float2((dot(_1912, _1920) * _1923) - ((_1921 * _1923) * _1929), _1929) * 0.75), _1183);
                                _1952 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1944.xy, uint(rint(_1944.z)), level(log(2048.0 * (abs(_1916) / powr(_1915, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1952 = float3(1.0);
                            }
                            float3 _1953 = fast::normalize(_1906);
                            float3 _1954 = fast::normalize(_1907);
                            float3 _1955 = fast::normalize(_1753 * _1905);
                            float3 _1956 = fast::normalize(_1909);
                            float _1957 = dot(_1953, _1954);
                            float _1958 = abs(_1957);
                            float _1966 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1958)) * _1958)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1958) * _1958));
                            float _1977 = dot(_1954, _1955);
                            float _1978 = abs(_1977);
                            float _1986 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1978)) * _1978)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1978) * _1978));
                            float _1998 = dot(_1955, _1956);
                            float _1999 = abs(_1998);
                            float _2007 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1999)) * _1999)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1999) * _1999));
                            float _2019 = dot(_1956, _1953);
                            float _2020 = abs(_2019);
                            float _2028 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2020)) * _2020)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2020) * _2020));
                            float3 _2039 = (((cross(_1953, _1954) * ((_1957 > 0.0) ? _1966 : ((0.5 * rsqrt(precise::max(1.0 - (_1957 * _1957), 1.0000000116860974230803549289703e-07))) - _1966))) + (cross(_1954, _1955) * ((_1977 > 0.0) ? _1986 : ((0.5 * rsqrt(precise::max(1.0 - (_1977 * _1977), 1.0000000116860974230803549289703e-07))) - _1986)))) + (cross(_1955, _1956) * ((_1998 > 0.0) ? _2007 : ((0.5 * rsqrt(precise::max(1.0 - (_1998 * _1998), 1.0000000116860974230803549289703e-07))) - _2007)))) + (cross(_1956, _1953) * ((_2019 > 0.0) ? _2028 : ((0.5 * rsqrt(precise::max(1.0 - (_2019 * _2019), 1.0000000116860974230803549289703e-07))) - _2028)));
                            float _2040 = length(_2039);
                            float _2041 = _2039.z;
                            _2058 = float3(_1887 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1220 ? (-_1888) : _1888) / _1887) * 0.5) + 0.5, _1887) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1799;
                            _2059 = float3(_2040 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1220 ? (-_2041) : _2041) / _2040) * 0.5) + 0.5, _2040) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1952;
                        }
                        else
                        {
                            float3 _1746;
                            float3 _1747;
                            if (_1204 == 2u)
                            {
                                float3 _1269;
                                float3 _1271;
                                float3 _1273;
                                float3 _1508;
                                do
                                {
                                    float3x3 _1262 = float3x3(_1249, _1250, _279);
                                    float3 _1263 = _1218 * _1262;
                                    float3 _1265 = (_1194 - in.in_var_TEXCOORD3.xyz) * _1262;
                                    float3 _1267 = (_1198 - in.in_var_TEXCOORD3.xyz) * _1262;
                                    _1269 = (_1263 + _1267) * 0.5;
                                    _1271 = (_1265 - _1267) * 0.5;
                                    _1273 = (_1265 - _1263) * 0.5;
                                    float3 _1274 = _1269 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1275 = _1271 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1276 = _1273 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _1278 = dot(cross(_1275, _1276), _1274);
                                    bool _1279 = _1278 < 9.9999999747524270787835121154785e-07;
                                    if (_1221 && _1279)
                                    {
                                        _1508 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1206 && _1279) && (_1278 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1508 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1289 = dot(_1275, _1275);
                                    float _1290 = dot(_1276, _1276);
                                    float _1291 = dot(_1275, _1276);
                                    float _1293 = _1289 * _1290;
                                    float _1346;
                                    float _1347;
                                    float3 _1348;
                                    float3 _1349;
                                    if ((abs(_1291) / sqrt(_1293)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1306 = _1289 + _1290;
                                        float _1311 = 2.0 * sqrt(((-_1291) * _1291) + _1293);
                                        float _1314 = 0.5 * sqrt(_1306 - _1311);
                                        float _1317 = 0.5 * sqrt(_1306 + _1311);
                                        float _1318 = _1314 + _1317;
                                        float _1319 = _1314 - _1317;
                                        float _1320 = _1318 * _1318;
                                        float _1321 = _1319 * _1319;
                                        float3 _1340;
                                        float3 _1341;
                                        if (_1289 > _1290)
                                        {
                                            float3 _1333 = _1275 * _1291;
                                            _1340 = _1333 + (_1276 * (_1321 - _1289));
                                            _1341 = _1333 + (_1276 * (_1320 - _1289));
                                        }
                                        else
                                        {
                                            float3 _1326 = _1276 * _1291;
                                            _1340 = _1326 + (_1275 * (_1321 - _1290));
                                            _1341 = _1326 + (_1275 * (_1320 - _1290));
                                        }
                                        _1346 = 1.0 / _1321;
                                        _1347 = 1.0 / _1320;
                                        _1348 = fast::normalize(_1340);
                                        _1349 = fast::normalize(_1341);
                                    }
                                    else
                                    {
                                        float _1300 = 1.0 / _1289;
                                        float _1301 = 1.0 / _1290;
                                        _1346 = _1301;
                                        _1347 = _1300;
                                        _1348 = _1276 * sqrt(_1301);
                                        _1349 = _1275 * sqrt(_1300);
                                    }
                                    float3 _1350 = cross(_1349, _1348);
                                    float3 _1356;
                                    if (dot(_1274, _1350) < 0.0)
                                    {
                                        _1356 = _1350 * (-1.0);
                                    }
                                    else
                                    {
                                        _1356 = _1350;
                                    }
                                    float _1357 = dot(_1356, _1274);
                                    float _1359 = dot(_1349, _1274) / _1357;
                                    float _1361 = dot(_1348, _1274) / _1357;
                                    float _1362 = _1357 * _1357;
                                    float _1363 = _1347 * _1362;
                                    float _1364 = _1346 * _1362;
                                    float _1365 = _1363 * _1364;
                                    float _1367 = 1.0 + (_1359 * _1359);
                                    float _1368 = _1361 * _1361;
                                    float4 _1378 = float4(_1365, ((_1365 * (_1367 + _1368)) - _1363) - _1364, (1.0 - (_1363 * _1367)) - (_1364 * (1.0 + _1368)), 1.0);
                                    float2 _1380 = _1378.yz * float2(0.3333333432674407958984375);
                                    float _1382 = _1380.y;
                                    float _1383 = _1380.x;
                                    float _1384 = -_1382;
                                    float _1386 = (_1384 * _1382) + _1383;
                                    float _1387 = -_1383;
                                    float _1389 = (_1387 * _1382) + _1365;
                                    float _1392 = dot(float2(_1382, _1387), float4(_1378.x, _1380.x, _1380.y, _1378.w).xy);
                                    float _1402 = sqrt(dot(float2(4.0 * _1386, -_1389), float3(_1386, _1389, _1392).zy));
                                    float _1405 = precise::atan2(_1402, -((((-2.0) * _1382) * _1386) + _1389)) * 0.3333333432674407958984375;
                                    float _1408 = 2.0 * sqrt(-_1386);
                                    float _1410 = _1408 * cos(_1405);
                                    float _1413 = _1408 * cos(_1405 + 2.0943334102630615234375);
                                    float _1418 = (((_1410 + _1413) > (2.0 * _1382)) ? _1410 : _1413) - _1382;
                                    float _1419 = -_1365;
                                    float _1421 = 2.0 * _1383;
                                    float _1427 = precise::atan2(_1365 * _1402, -((_1419 * _1389) + (_1421 * _1392))) * 0.3333333432674407958984375;
                                    float _1430 = 2.0 * sqrt(-_1392);
                                    float _1432 = _1430 * cos(_1427);
                                    float _1435 = _1430 * cos(_1427 + 2.0943334102630615234375);
                                    float _1439 = (((_1432 + _1435) < _1421) ? _1432 : _1435) + _1383;
                                    float _1442 = ((-_1418) * _1439) - _1419;
                                    float _1450 = _1419 / _1439;
                                    float _1451 = ((_1383 * _1442) - (_1382 * (_1418 * _1419))) / ((_1384 * _1442) + (_1383 * _1439));
                                    float3 _1452 = float3(_1450, _1451, _1418);
                                    float3 _1467;
                                    if ((_1450 < _1451) && (_1450 < _1418))
                                    {
                                        _1467 = _1452.yxz;
                                    }
                                    else
                                    {
                                        float3 _1465;
                                        if ((_1418 < _1450) && (_1418 < _1451))
                                        {
                                            _1465 = _1452.xzy;
                                        }
                                        else
                                        {
                                            _1465 = _1452;
                                        }
                                        _1467 = _1465;
                                    }
                                    float _1482 = -_1467.y;
                                    float _1484 = sqrt(_1482 / _1467.z);
                                    float _1486 = sqrt(_1482 / _1467.x);
                                    float _1494 = (_1484 * _1486) * rsqrt((1.0 + (_1484 * _1484)) * (1.0 + (_1486 * _1486)));
                                    _1508 = float3(_1494 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1363 * _1359) / (_1363 - _1467.y), (_1364 * _1361) / (_1364 - _1467.y), 1.0) * transpose(float3x3(_1349, _1348, _1356))).z * 0.5) + 0.5, _1494) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1745;
                                do
                                {
                                    float3 _1511 = _1269 * _1246;
                                    float3 _1512 = _1271 * _1246;
                                    float3 _1513 = _1273 * _1246;
                                    float _1515 = dot(cross(_1512, _1513), _1511);
                                    bool _1516 = _1515 < 9.9999999747524270787835121154785e-07;
                                    if (_1221 && _1516)
                                    {
                                        _1745 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1206 && _1516) && (_1515 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1745 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1526 = dot(_1512, _1512);
                                    float _1527 = dot(_1513, _1513);
                                    float _1528 = dot(_1512, _1513);
                                    float _1530 = _1526 * _1527;
                                    float _1583;
                                    float _1584;
                                    float3 _1585;
                                    float3 _1586;
                                    if ((abs(_1528) / sqrt(_1530)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1543 = _1526 + _1527;
                                        float _1548 = 2.0 * sqrt(((-_1528) * _1528) + _1530);
                                        float _1551 = 0.5 * sqrt(_1543 - _1548);
                                        float _1554 = 0.5 * sqrt(_1543 + _1548);
                                        float _1555 = _1551 + _1554;
                                        float _1556 = _1551 - _1554;
                                        float _1557 = _1555 * _1555;
                                        float _1558 = _1556 * _1556;
                                        float3 _1577;
                                        float3 _1578;
                                        if (_1526 > _1527)
                                        {
                                            float3 _1570 = _1512 * _1528;
                                            _1577 = _1570 + (_1513 * (_1558 - _1526));
                                            _1578 = _1570 + (_1513 * (_1557 - _1526));
                                        }
                                        else
                                        {
                                            float3 _1563 = _1513 * _1528;
                                            _1577 = _1563 + (_1512 * (_1558 - _1527));
                                            _1578 = _1563 + (_1512 * (_1557 - _1527));
                                        }
                                        _1583 = 1.0 / _1558;
                                        _1584 = 1.0 / _1557;
                                        _1585 = fast::normalize(_1577);
                                        _1586 = fast::normalize(_1578);
                                    }
                                    else
                                    {
                                        float _1537 = 1.0 / _1526;
                                        float _1538 = 1.0 / _1527;
                                        _1583 = _1538;
                                        _1584 = _1537;
                                        _1585 = _1513 * sqrt(_1538);
                                        _1586 = _1512 * sqrt(_1537);
                                    }
                                    float3 _1587 = cross(_1586, _1585);
                                    float3 _1593;
                                    if (dot(_1511, _1587) < 0.0)
                                    {
                                        _1593 = _1587 * (-1.0);
                                    }
                                    else
                                    {
                                        _1593 = _1587;
                                    }
                                    float _1594 = dot(_1593, _1511);
                                    float _1596 = dot(_1586, _1511) / _1594;
                                    float _1598 = dot(_1585, _1511) / _1594;
                                    float _1599 = _1594 * _1594;
                                    float _1600 = _1584 * _1599;
                                    float _1601 = _1583 * _1599;
                                    float _1602 = _1600 * _1601;
                                    float _1604 = 1.0 + (_1596 * _1596);
                                    float _1605 = _1598 * _1598;
                                    float4 _1615 = float4(_1602, ((_1602 * (_1604 + _1605)) - _1600) - _1601, (1.0 - (_1600 * _1604)) - (_1601 * (1.0 + _1605)), 1.0);
                                    float2 _1617 = _1615.yz * float2(0.3333333432674407958984375);
                                    float _1619 = _1617.y;
                                    float _1620 = _1617.x;
                                    float _1621 = -_1619;
                                    float _1623 = (_1621 * _1619) + _1620;
                                    float _1624 = -_1620;
                                    float _1626 = (_1624 * _1619) + _1602;
                                    float _1629 = dot(float2(_1619, _1624), float4(_1615.x, _1617.x, _1617.y, _1615.w).xy);
                                    float _1639 = sqrt(dot(float2(4.0 * _1623, -_1626), float3(_1623, _1626, _1629).zy));
                                    float _1642 = precise::atan2(_1639, -((((-2.0) * _1619) * _1623) + _1626)) * 0.3333333432674407958984375;
                                    float _1645 = 2.0 * sqrt(-_1623);
                                    float _1647 = _1645 * cos(_1642);
                                    float _1650 = _1645 * cos(_1642 + 2.0943334102630615234375);
                                    float _1655 = (((_1647 + _1650) > (2.0 * _1619)) ? _1647 : _1650) - _1619;
                                    float _1656 = -_1602;
                                    float _1658 = 2.0 * _1620;
                                    float _1664 = precise::atan2(_1602 * _1639, -((_1656 * _1626) + (_1658 * _1629))) * 0.3333333432674407958984375;
                                    float _1667 = 2.0 * sqrt(-_1629);
                                    float _1669 = _1667 * cos(_1664);
                                    float _1672 = _1667 * cos(_1664 + 2.0943334102630615234375);
                                    float _1676 = (((_1669 + _1672) < _1658) ? _1669 : _1672) + _1620;
                                    float _1679 = ((-_1655) * _1676) - _1656;
                                    float _1687 = _1656 / _1676;
                                    float _1688 = ((_1620 * _1679) - (_1619 * (_1655 * _1656))) / ((_1621 * _1679) + (_1620 * _1676));
                                    float3 _1689 = float3(_1687, _1688, _1655);
                                    float3 _1704;
                                    if ((_1687 < _1688) && (_1687 < _1655))
                                    {
                                        _1704 = _1689.yxz;
                                    }
                                    else
                                    {
                                        float3 _1702;
                                        if ((_1655 < _1687) && (_1655 < _1688))
                                        {
                                            _1702 = _1689.xzy;
                                        }
                                        else
                                        {
                                            _1702 = _1689;
                                        }
                                        _1704 = _1702;
                                    }
                                    float _1719 = -_1704.y;
                                    float _1721 = sqrt(_1719 / _1704.z);
                                    float _1723 = sqrt(_1719 / _1704.x);
                                    float _1731 = (_1721 * _1723) * rsqrt((1.0 + (_1721 * _1721)) * (1.0 + (_1723 * _1723)));
                                    _1745 = float3(_1731 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1600 * _1596) / (_1600 - _1704.y), (_1601 * _1598) / (_1601 - _1704.y), 1.0) * transpose(float3x3(_1586, _1585, _1593))).z * 0.5) + 0.5, _1731) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1746 = _1508;
                                _1747 = _1745;
                            }
                            else
                            {
                                _1746 = float3(0.0);
                                _1747 = float3(0.0);
                            }
                            _2058 = _1746;
                            _2059 = _1747;
                        }
                        _2068 = _2059 * (((_247 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_976].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _279), 0.0, 1.0)) * _1239.x) + ((float3(1.0) - _247) * _1239.y));
                        _2069 = _2058;
                        break;
                    } while(false);
                    _2070 = _2068;
                    _2071 = _2069;
                }
                else
                {
                    float3 _1153 = ((_1106 * _1133) * _1147) * ((fast::clamp(0.1500000059604644775390625 - _1140, 0.0, 1.0) * _594) + fast::clamp(_1140 + 0.1500000059604644775390625, 0.0, 1.0));
                    float3 _1155 = fast::normalize(_601 + _992);
                    float _1157 = fast::clamp(dot(_279, _1155), 0.0, 1.0);
                    float _1161 = (((_1157 * _605) - _1157) * _1157) + 1.0;
                    _2070 = (mix(_247, _639, float3(powr(1.0 - fast::clamp(dot(_992, _1155), 0.0, 1.0), 5.0))) * ((_605 / (_1161 * _1161)) * (0.5 / ((_1147 * _624) + (_618 * sqrt(((((-_1147) * _605) + _1147) * _1147) + _605)))))) * _1153;
                    _2071 = _1153;
                }
                _2074 = _871 + _2070;
                _2075 = _873 + _2071;
            }
            else
            {
                _2074 = _871;
                _2075 = _873;
            }
            _872 = _2074;
            _874 = _2075;
        }
        else
        {
            _872 = _871;
            _874 = _873;
        }
        _869 = _868;
        _876 = _875;
        int _2078;
        uint _2080;
        uint _2081;
        int _2077 = _877;
        for (;;)
        {
            if (_876 < 8u)
            {
                _2078 = int(spvFindLSB(_869 & uint((_2077 < 31) ? (~((1 << ((_2077 + 1) & 31)) - 1)) : 0)));
                if (_2078 >= 0)
                {
                    _878 = _2078;
                    break;
                }
                _2081 = _876 + 1u;
                _2080 = Fwd_TileLightMask._m0[_2081 + _668];
                _2077 = _2078;
                _869 = _2080;
                _876 = _2081;
                continue;
            }
            else
            {
                _878 = _2077;
                break;
            }
        }
        _868 = _869;
        _871 = _872;
        _873 = _874;
        _875 = _876;
        _877 = _878;
        continue;
    }
    float3 _915 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _929 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, (_219 + ((float2(_269.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _915, _915 * _873, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), _871, mix(_247, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_616, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _253)))));
    float4 _933 = float4(_929, 1.0);
    float _968 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _2104;
    if (abs(_968) > 0.00999999977648258209228515625)
    {
        _2104 = (exp(_968 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _968;
    }
    else
    {
        _2104 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _2105 = length(in.in_var_TEXCOORD3.xyz);
    float _2115 = fast::clamp((_2105 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _2125 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_2104 * (_2105 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_2115 * (2.0 - _2115)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _2129 = fast::clamp((_287.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _2154 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_2129 * (2.0 - _2129)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_2105 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_600, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _2125).xyz, _933.xyz, float3(fast::clamp(_2125, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_2154.x, _2154.y, _2154.z, _933.w);
    return out;
}

