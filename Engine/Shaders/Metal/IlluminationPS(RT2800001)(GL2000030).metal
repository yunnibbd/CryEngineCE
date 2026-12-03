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
    float4 MatEmissiveColor;
    char _m3_pad[80];
    float4 CM_DetailTilingAndAlphaRef;
    char _m4_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m5_pad[48];
    float2 _0EmittanceMapGamma_1ObmDisplacement_2_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m7_pad[48];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

constant float3 _173 = {};
constant float3 _174 = {};
constant float _175 = {};

struct IlluminationPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct IlluminationPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_COLOR0 [[user(locn5)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> LTCTex_2 [[texture(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> Bump2Tex [[texture(5)]], texture2d<float> smoothnessTex [[texture(6)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(7)]], texture2d<float> BlendTex [[texture(8)]], texture2d<float> LTCTex_1 [[texture(9)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(10)]], texture2d_array<float> Fwd_SpotTexArray [[texture(11)]], texture2d<float> smoothness2Tex [[texture(12)]], texture2d<float> Fwd_RandomRotations [[texture(13)]], texture2d<float> diffuseTex [[texture(14)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(15)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1944;
    do
    {
        float3 _190 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _192 = dot(_190, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _216;
        if (_192)
        {
            float4 _201 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _202 = _201.xyz;
            _216 = _190 * precise::max((_202 * powr(precise::max(dot(_202, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2_3.x - 1.0)).xyz * _201.w, float3(0.0)).xyz;
        }
        else
        {
            _216 = _190;
        }
        if (_192 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1944 = float4(_216.x, _216.y, _216.z, float4(0.0).w);
            break;
        }
        float4 _235 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _236 = float3(_235.y, _235.x, _173.z);
        float2 _237 = _235.yx;
        _236.z = sqrt(fast::clamp(1.0 + dot(_237, -_237), 0.0, 1.0));
        float4 _250 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float4 _258 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _275 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
        float _281 = fast::clamp(powr((in.in_var_COLOR0.w * _275.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
        float2 _285 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float4 _288 = Diffuse2Tex.sample(ssMaterialAnisoHigh, _285);
        float3 _293 = float3(_281);
        float4 _298 = smoothness2Tex.sample(ssMaterialTrilinear, _285);
        float _300 = mix(PER_MATERIAL.MatSpecColor.w * _250.x, _298.x, _281);
        float3 _304 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _293);
        float4 _308 = Bump2Tex.sample(ssMaterialAnisoHigh, _285);
        float3 _309 = float3(_308.y, _308.x, _173.z);
        float2 _310 = _308.yx;
        _309.z = sqrt(fast::clamp(1.0 + dot(_310, -_310), 0.0, 1.0));
        float3 _320 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * mix(_236, _309, _293));
        float2 _325 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _330 = _325 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _333 = int(_330.x);
        int _334 = int(_330.y);
        int3 _336 = int4(_333, _334, 0, 0).xyz;
        float3 _347 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_336.xy), uint(_336.z), 0).x);
        float3 _349 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _351 = fast::clamp(dot(_320, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _353 = 1.0 - precise::min(_300, 1.0);
        float _354 = _353 * _353;
        float3 _356 = fast::normalize(_349 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _360 = abs(dot(_320, _349));
        float _361 = _360 + 9.9999997473787516355514526367188e-06;
        float3 _362 = float3(_351);
        float3 _364 = float3(fast::clamp(dot(_349, _356), 0.0, 1.0));
        float _367 = mix(1.0, 0.662251651287078857421875, _354);
        float3 _368 = float3(0.5 * _354);
        float3 _372 = _368 + (((_364 * 2.0) * _364) * _354);
        float _373 = _372.x;
        float3 _374 = float3(1.0) - _362;
        float _375 = _374.x;
        float3 _381 = float3(1.0) - precise::max(float3(_361), float3(0.100000001490116119384765625));
        float _382 = _381.x;
        float _386 = (((_382 * _382) * _382) * _382) * _382;
        float _392 = 1.0 - _300;
        float _393 = _392 * _392;
        float _394 = precise::max(_393, 0.001000000047497451305389404296875);
        float _395 = _394 * _394;
        float _397 = fast::clamp(dot(_320, _356), 0.0, 1.0);
        float _401 = (((_397 * _395) - _397) * _397) + 1.0;
        float _409 = sqrt((((((-9.9999997473787516355514526367188e-06) - _360) * _395) + _361) * _361) + _395);
        float3 _424 = float3(fast::clamp(dot(_304, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _438 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _440 = _438.x;
        uint _451 = ((uint(_325.y * float(_438.y)) * _440) + uint(_325.x * float(_440))) * 8u;
        float3 _452 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _453 = -_452;
        float _455 = 6.0 - (_300 * 6.0);
        float _457 = fast::clamp(dot(_453, _320), 0.0, 1.0);
        float4 _461 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_457, _300), level(0.0));
        float3 _464 = mix(_461.xxx, _461.yyy, _304);
        float4 _467 = Fwd_RandomRotations.read(uint2(uint2(_330)), 0u);
        float _468 = _467.w;
        float _470 = fast::clamp(1.0 - _468, 0.0, 1.0);
        float _473 = fast::clamp(1.0 - (_468 * 1.5), 0.0, 1.0);
        float _474 = _470 * _470;
        float _476 = precise::max(_473 * _473, 0.300000011920928955078125);
        float _481 = fast::clamp((powr(_457 + _476, _300) - 1.0) + _476, 0.0, 1.0);
        float3 _485;
        float3 _488;
        _485 = ((mix(_304, _424, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _356), 0.0, 1.0), 5.0))) * ((_395 / (_401 * _401)) * (0.5 / ((_351 * _409) + (_361 * sqrt(((((-_351) * _395) + _351) * _351) + _395)))))) * _351) * _347;
        _488 = _347 * (_362 * ((mix(1.0, _373, (((_375 * _375) * _375) * _375) * _375) * mix(1.0, _373, _386)) * _367)).x;
        float3 _486;
        float3 _489;
        float _491;
        int _493;
        uint _495;
        uint _497;
        int _500;
        float _490 = 0.0;
        int _492 = -1;
        uint _494 = Fwd_TileLightMask._m0[_451];
        uint _496 = 0u;
        for (;;)
        {
            _500 = _492;
            _495 = _494;
            _497 = _496;
            int _501;
            uint _503;
            uint _504;
            for (;;)
            {
                if (_497 < 8u)
                {
                    _501 = int(spvFindLSB(_495 & uint((_500 < 31) ? (~((1 << ((_500 + 1) & 31)) - 1)) : 0)));
                    if (_501 >= 0)
                    {
                        _493 = _501;
                        break;
                    }
                    _504 = _497 + 1u;
                    _503 = Fwd_TileLightMask._m0[_504 + _451];
                    _500 = _501;
                    _495 = _503;
                    _497 = _504;
                    continue;
                }
                else
                {
                    _493 = _500;
                    break;
                }
            }
            uint _525 = uint(_493) + (_497 * 32u);
            int _528 = int(Fwd_TiledLightsShadeInfo._m0[_525].lightType);
            if ((_493 < 0) || (_528 > 4))
            {
                break;
            }
            if (((_528 == 1) && (_490 < 1.0)) && true)
            {
                float3 _551 = Fwd_TiledLightsShadeInfo._m0[_525].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _555 = dot(Fwd_TiledLightsShadeInfo._m0[_525].projectorMatrix[0u].xyz, _551);
                float _559 = dot(Fwd_TiledLightsShadeInfo._m0[_525].projectorMatrix[1u].xyz, _551);
                float _563 = dot(Fwd_TiledLightsShadeInfo._m0[_525].projectorMatrix[2u].xyz, _551);
                float3 _564 = float3(_555, _559, _563);
                float3 _675;
                float3 _676;
                float _677;
                if (((abs(_555) < 1.0) && (abs(_559) < 1.0)) && (abs(_563) < 1.0))
                {
                    float3 _575 = _564 * _564;
                    float3 _576 = _575.yzx;
                    float3 _577 = _575.zxy;
                    float3 _590 = (_564 * sqrt((float3(1.0) - ((_576 + _577) * 0.5)) + ((_576 * _577) * 0.3333333432674407958984375))) * 1.0;
                    float _596 = fast::clamp(fast::clamp(1.0 + dot(_590, -_590), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_525].attenuationParams)[1], 0.0, 1.0);
                    float _612 = (1.0 - _490) * (((_596 * _596) * (3.0 - (2.0 * _596))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_525].attenuationParams)[0]);
                    float _614 = float(Fwd_TiledLightsShadeInfo._m0[_525].resIndex & 65535u);
                    float4 _618 = float4(_320, _614);
                    float3 _628 = Fwd_TiledLightsShadeInfo._m0[_525].color.xyz * _612;
                    float3 _639 = fast::normalize(reflect(_452, _320));
                    float3 _645 = select((_551 + Fwd_TiledLightsShadeInfo._m0[_525].shadowMatrix[0u].xyz) / _639, (_551 + Fwd_TiledLightsShadeInfo._m0[_525].shadowMatrix[1u].xyz) / _639, _639 > float3(0.0));
                    float4 _658 = float4((-_551) + (_639 * precise::min(precise::min(_645.x, _645.y), _645.z)), _614);
                    _675 = _485 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _658.xyz, uint(rint(_658.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_525].resIndex >> 24u) & 255u), _455))).xyz) * _464).xyz * _628) * _481) * Fwd_TiledLightsShadeInfo._m0[_525].color.w);
                    _676 = _488 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _618.xyz, uint(rint(_618.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_525].resIndex >> 16u) & 255u))).xyz).xyz * _628) * _474);
                    _677 = _490 + _612;
                }
                else
                {
                    _675 = _485;
                    _676 = _488;
                    _677 = _490;
                }
                _486 = _675;
                _489 = _676;
                _491 = _677;
            }
            else
            {
                _486 = _485;
                _489 = _488;
                _491 = _490;
            }
            _485 = _486;
            _488 = _489;
            _490 = _491;
            _492 = _493;
            _494 = _495;
            _496 = _497;
            continue;
        }
        float3 _681;
        float3 _683;
        _681 = _485;
        _683 = _488;
        uint _679;
        float3 _682;
        float3 _684;
        uint _686;
        int _688;
        uint _678 = _495;
        uint _685 = _497;
        int _687 = _493;
        for (;;)
        {
            if (_687 < 0)
            {
                break;
            }
            uint _748 = uint(_687) + (_685 * 32u);
            int _751 = int(Fwd_TiledLightsShadeInfo._m0[_748].lightType);
            float3 _762 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _763 = Fwd_TiledLightsShadeInfo._m0[_748].posRad.xyz - _762;
            float _766 = length(_763);
            if ((true && (_751 > 4)) && (_766 < Fwd_TiledLightsShadeInfo._m0[_748].posRad.w))
            {
                float3 _772 = fast::normalize(_763);
                float _781 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_748].posRad.w - _766) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_748].posRad.w), 0.0, 1.0);
                float _785 = 1.0 + (precise::max(_766 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_748].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_748].attenuationParams)[0]);
                float _788 = (_781 * _781) / (_785 * _785);
                float3 _789 = Fwd_TiledLightsShadeInfo._m0[_748].color.xyz * _788;
                float3 _886;
                bool _887;
                bool _888;
                if (_751 == 6)
                {
                    float3 _883;
                    bool _884;
                    bool _885;
                    if (_788 > 0.0)
                    {
                        float4 _847 = float4(_762, 1.0) * Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix;
                        float _848 = _847.w;
                        float2 _851 = _847.xy / float2(_848);
                        float _853 = _851.x;
                        float _854 = _851.y;
                        bool _860 = ((_848 < 0.0) || (precise::min(_853, _854) < 0.0)) || (precise::max(_853, _854) > 1.0);
                        float3 _877;
                        if (_860)
                        {
                            _877 = _789;
                        }
                        else
                        {
                            float3 _871 = float3(_853, _854, float(Fwd_TiledLightsShadeInfo._m0[_748].resIndex & 65535u));
                            _877 = _789 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _871.xy, uint(rint(_871.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_748].resIndex >> 16u) & 255u))).xxx;
                        }
                        _883 = _877;
                        _884 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_748].shadowParams)[0] > 0.0) ? true : false;
                        _885 = _860 ? true : false;
                    }
                    else
                    {
                        _883 = _789;
                        _884 = false;
                        _885 = false;
                    }
                    _886 = _883;
                    _887 = _884;
                    _888 = _885;
                }
                else
                {
                    bool _794 = _751 == 7;
                    bool _836;
                    if (_794)
                    {
                        float3 _797 = abs(_763);
                        float _798 = _797.x;
                        float _799 = _797.y;
                        float _801 = _797.z;
                        _836 = Fwd_TiledLightsShadeInfo._m0[_748].resIndex != uint((((int(_798 > _799) * int(_798 > _801)) * int(_763.x == _798)) + ((int(_798 <= _799) * int(_799 > _801)) * (2 + int(_763.y == _799)))) + ((int(_798 <= _801) * int(_799 <= _801)) * (4 + int(_763.z == _801))));
                    }
                    else
                    {
                        _836 = false;
                    }
                    _886 = _789;
                    _887 = _794 ? true : false;
                    _888 = _836;
                }
                float3 _1862;
                float3 _1863;
                if (!_888)
                {
                    float _903;
                    if (_887)
                    {
                        uint3 _898 = uint3(int3(_333, _334, int(Fwd_TiledLightsShadeInfo._m0[_748].shadowMaskIndex)));
                        _903 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_898.xy), uint(_898.z), 0u)).x;
                    }
                    else
                    {
                        _903 = 1.0;
                    }
                    float3 _904 = _886 * _903;
                    float _911 = fast::clamp(dot(_320, _772), 0.0, 1.0);
                    float3 _1855;
                    float3 _1856;
                    if (_751 == 8)
                    {
                        float _967 = float(Fwd_TiledLightsShadeInfo._m0[_748].resIndex & 65535u);
                        float3 _1853;
                        float3 _1854;
                        do
                        {
                            float3 _974 = float3(Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[0].z);
                            float3 _978 = float3(Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[1].z);
                            float3 _982 = float3(Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[2].z);
                            float3 _986 = float3(Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[3].z);
                            uint _988 = uint(Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[0].w);
                            bool _990 = Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[1].w != 0.0;
                            bool _992 = Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[2].w != 0.0;
                            float3 _1002 = _974 - in.in_var_TEXCOORD3.xyz;
                            bool _1004 = dot(_1002, cross(_978 - _974, _986 - _974)) < 0.0;
                            bool _1005 = !_990;
                            if (_1004 && _1005)
                            {
                                _1853 = float3(0.0);
                                _1854 = float3(0.0);
                                break;
                            }
                            float _1011 = fast::clamp(dot(_320, _453), 0.0, 1.0);
                            float2 _1016 = (float2(precise::max(_393, 0.0199999995529651641845703125), sqrt(1.0 - _1011)) * 0.984375) + float2(0.0078125);
                            float4 _1020 = LTCTex_1.sample(SampStateTrilinearClamp, _1016, level(0.0));
                            float4 _1024 = LTCTex_2.sample(SampStateTrilinearClamp, _1016, level(0.0));
                            float3x3 _1031 = float3x3(float3(_1020.x, 0.0, _1020.z), float3(0.0, 1.0, 0.0), float3(_1020.y, 0.0, _1020.w));
                            float3 _1034 = fast::normalize(_453 - (_320 * _1011));
                            float3 _1035 = cross(_320, _1034);
                            float3 _1843;
                            float3 _1844;
                            if (_988 == 1u)
                            {
                                float3x3 _1533 = float3x3(_1034, _1035, _320);
                                float3x3 _1534 = _1533 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1535 = _1002 * _1534;
                                float3 _1536 = _978 - in.in_var_TEXCOORD3.xyz;
                                float3 _1537 = _1536 * _1534;
                                float3 _1538 = _982 - in.in_var_TEXCOORD3.xyz;
                                float3 _1540 = _986 - in.in_var_TEXCOORD3.xyz;
                                float3 _1541 = _1540 * _1534;
                                float3 _1584;
                                if (_992)
                                {
                                    float3 _1544 = _1537 - _1535;
                                    float3 _1545 = _1541 - _1535;
                                    float3 _1546 = cross(_1544, _1545);
                                    float _1547 = dot(_1546, _1546);
                                    float _1548 = dot(_1546, _1535);
                                    float3 _1552 = ((_1546 * _1548) / float3(_1547)) - _1535;
                                    float _1553 = dot(_1544, _1545);
                                    float _1555 = 1.0 / dot(_1544, _1544);
                                    float3 _1558 = _1545 - ((_1544 * _1553) * _1555);
                                    float _1561 = dot(_1558, _1552) / dot(_1558, _1558);
                                    float3 _1576 = float3(float2(0.125) + (float2((dot(_1544, _1552) * _1555) - ((_1553 * _1555) * _1561), _1561) * 0.75), _967);
                                    _1584 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1576.xy, uint(rint(_1576.z)), level(log(2048.0 * (abs(_1548) / powr(_1547, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1584 = float3(1.0);
                                }
                                float3 _1585 = fast::normalize(_1535);
                                float3 _1586 = fast::normalize(_1537);
                                float3 _1587 = fast::normalize(_1538 * _1534);
                                float3 _1588 = fast::normalize(_1541);
                                float _1589 = dot(_1585, _1586);
                                float _1590 = abs(_1589);
                                float _1598 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1590)) * _1590)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1590) * _1590));
                                float _1609 = dot(_1586, _1587);
                                float _1610 = abs(_1609);
                                float _1618 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1610)) * _1610)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1610) * _1610));
                                float _1630 = dot(_1587, _1588);
                                float _1631 = abs(_1630);
                                float _1639 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1631)) * _1631)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1631) * _1631));
                                float _1651 = dot(_1588, _1585);
                                float _1652 = abs(_1651);
                                float _1660 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1652)) * _1652)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1652) * _1652));
                                float3 _1671 = (((cross(_1585, _1586) * ((_1589 > 0.0) ? _1598 : ((0.5 * rsqrt(precise::max(1.0 - (_1589 * _1589), 1.0000000116860974230803549289703e-07))) - _1598))) + (cross(_1586, _1587) * ((_1609 > 0.0) ? _1618 : ((0.5 * rsqrt(precise::max(1.0 - (_1609 * _1609), 1.0000000116860974230803549289703e-07))) - _1618)))) + (cross(_1587, _1588) * ((_1630 > 0.0) ? _1639 : ((0.5 * rsqrt(precise::max(1.0 - (_1630 * _1630), 1.0000000116860974230803549289703e-07))) - _1639)))) + (cross(_1588, _1585) * ((_1651 > 0.0) ? _1660 : ((0.5 * rsqrt(precise::max(1.0 - (_1651 * _1651), 1.0000000116860974230803549289703e-07))) - _1660)));
                                float _1672 = length(_1671);
                                float _1673 = _1671.z;
                                float3x3 _1690 = _1533 * _1031;
                                float3 _1691 = _1002 * _1690;
                                float3 _1692 = _1536 * _1690;
                                float3 _1694 = _1540 * _1690;
                                float3 _1737;
                                if (_992)
                                {
                                    float3 _1697 = _1692 - _1691;
                                    float3 _1698 = _1694 - _1691;
                                    float3 _1699 = cross(_1697, _1698);
                                    float _1700 = dot(_1699, _1699);
                                    float _1701 = dot(_1699, _1691);
                                    float3 _1705 = ((_1699 * _1701) / float3(_1700)) - _1691;
                                    float _1706 = dot(_1697, _1698);
                                    float _1708 = 1.0 / dot(_1697, _1697);
                                    float3 _1711 = _1698 - ((_1697 * _1706) * _1708);
                                    float _1714 = dot(_1711, _1705) / dot(_1711, _1711);
                                    float3 _1729 = float3(float2(0.125) + (float2((dot(_1697, _1705) * _1708) - ((_1706 * _1708) * _1714), _1714) * 0.75), _967);
                                    _1737 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1729.xy, uint(rint(_1729.z)), level(log(2048.0 * (abs(_1701) / powr(_1700, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1737 = float3(1.0);
                                }
                                float3 _1738 = fast::normalize(_1691);
                                float3 _1739 = fast::normalize(_1692);
                                float3 _1740 = fast::normalize(_1538 * _1690);
                                float3 _1741 = fast::normalize(_1694);
                                float _1742 = dot(_1738, _1739);
                                float _1743 = abs(_1742);
                                float _1751 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1743)) * _1743)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1743) * _1743));
                                float _1762 = dot(_1739, _1740);
                                float _1763 = abs(_1762);
                                float _1771 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1763)) * _1763)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1763) * _1763));
                                float _1783 = dot(_1740, _1741);
                                float _1784 = abs(_1783);
                                float _1792 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1784)) * _1784)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1784) * _1784));
                                float _1804 = dot(_1741, _1738);
                                float _1805 = abs(_1804);
                                float _1813 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1805)) * _1805)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1805) * _1805));
                                float3 _1824 = (((cross(_1738, _1739) * ((_1742 > 0.0) ? _1751 : ((0.5 * rsqrt(precise::max(1.0 - (_1742 * _1742), 1.0000000116860974230803549289703e-07))) - _1751))) + (cross(_1739, _1740) * ((_1762 > 0.0) ? _1771 : ((0.5 * rsqrt(precise::max(1.0 - (_1762 * _1762), 1.0000000116860974230803549289703e-07))) - _1771)))) + (cross(_1740, _1741) * ((_1783 > 0.0) ? _1792 : ((0.5 * rsqrt(precise::max(1.0 - (_1783 * _1783), 1.0000000116860974230803549289703e-07))) - _1792)))) + (cross(_1741, _1738) * ((_1804 > 0.0) ? _1813 : ((0.5 * rsqrt(precise::max(1.0 - (_1804 * _1804), 1.0000000116860974230803549289703e-07))) - _1813)));
                                float _1825 = length(_1824);
                                float _1826 = _1824.z;
                                _1843 = float3(_1672 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1004 ? (-_1673) : _1673) / _1672) * 0.5) + 0.5, _1672) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1584;
                                _1844 = float3(_1825 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1004 ? (-_1826) : _1826) / _1825) * 0.5) + 0.5, _1825) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1737;
                            }
                            else
                            {
                                float3 _1531;
                                float3 _1532;
                                if (_988 == 2u)
                                {
                                    float3 _1054;
                                    float3 _1056;
                                    float3 _1058;
                                    float3 _1293;
                                    do
                                    {
                                        float3x3 _1047 = float3x3(_1034, _1035, _320);
                                        float3 _1048 = _1002 * _1047;
                                        float3 _1050 = (_978 - in.in_var_TEXCOORD3.xyz) * _1047;
                                        float3 _1052 = (_982 - in.in_var_TEXCOORD3.xyz) * _1047;
                                        _1054 = (_1048 + _1052) * 0.5;
                                        _1056 = (_1050 - _1052) * 0.5;
                                        _1058 = (_1050 - _1048) * 0.5;
                                        float3 _1059 = _1054 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1060 = _1056 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1061 = _1058 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1063 = dot(cross(_1060, _1061), _1059);
                                        bool _1064 = _1063 < 9.9999999747524270787835121154785e-07;
                                        if (_1005 && _1064)
                                        {
                                            _1293 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_990 && _1064) && (_1063 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1293 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1074 = dot(_1060, _1060);
                                        float _1075 = dot(_1061, _1061);
                                        float _1076 = dot(_1060, _1061);
                                        float _1078 = _1074 * _1075;
                                        float _1131;
                                        float _1132;
                                        float3 _1133;
                                        float3 _1134;
                                        if ((abs(_1076) / sqrt(_1078)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1091 = _1074 + _1075;
                                            float _1096 = 2.0 * sqrt(((-_1076) * _1076) + _1078);
                                            float _1099 = 0.5 * sqrt(_1091 - _1096);
                                            float _1102 = 0.5 * sqrt(_1091 + _1096);
                                            float _1103 = _1099 + _1102;
                                            float _1104 = _1099 - _1102;
                                            float _1105 = _1103 * _1103;
                                            float _1106 = _1104 * _1104;
                                            float3 _1125;
                                            float3 _1126;
                                            if (_1074 > _1075)
                                            {
                                                float3 _1118 = _1060 * _1076;
                                                _1125 = _1118 + (_1061 * (_1106 - _1074));
                                                _1126 = _1118 + (_1061 * (_1105 - _1074));
                                            }
                                            else
                                            {
                                                float3 _1111 = _1061 * _1076;
                                                _1125 = _1111 + (_1060 * (_1106 - _1075));
                                                _1126 = _1111 + (_1060 * (_1105 - _1075));
                                            }
                                            _1131 = 1.0 / _1106;
                                            _1132 = 1.0 / _1105;
                                            _1133 = fast::normalize(_1125);
                                            _1134 = fast::normalize(_1126);
                                        }
                                        else
                                        {
                                            float _1085 = 1.0 / _1074;
                                            float _1086 = 1.0 / _1075;
                                            _1131 = _1086;
                                            _1132 = _1085;
                                            _1133 = _1061 * sqrt(_1086);
                                            _1134 = _1060 * sqrt(_1085);
                                        }
                                        float3 _1135 = cross(_1134, _1133);
                                        float3 _1141;
                                        if (dot(_1059, _1135) < 0.0)
                                        {
                                            _1141 = _1135 * (-1.0);
                                        }
                                        else
                                        {
                                            _1141 = _1135;
                                        }
                                        float _1142 = dot(_1141, _1059);
                                        float _1144 = dot(_1134, _1059) / _1142;
                                        float _1146 = dot(_1133, _1059) / _1142;
                                        float _1147 = _1142 * _1142;
                                        float _1148 = _1132 * _1147;
                                        float _1149 = _1131 * _1147;
                                        float _1150 = _1148 * _1149;
                                        float _1152 = 1.0 + (_1144 * _1144);
                                        float _1153 = _1146 * _1146;
                                        float4 _1163 = float4(_1150, ((_1150 * (_1152 + _1153)) - _1148) - _1149, (1.0 - (_1148 * _1152)) - (_1149 * (1.0 + _1153)), 1.0);
                                        float2 _1165 = _1163.yz * float2(0.3333333432674407958984375);
                                        float _1167 = _1165.y;
                                        float _1168 = _1165.x;
                                        float _1169 = -_1167;
                                        float _1171 = (_1169 * _1167) + _1168;
                                        float _1172 = -_1168;
                                        float _1174 = (_1172 * _1167) + _1150;
                                        float _1177 = dot(float2(_1167, _1172), float4(_1163.x, _1165.x, _1165.y, _1163.w).xy);
                                        float _1187 = sqrt(dot(float2(4.0 * _1171, -_1174), float3(_1171, _1174, _1177).zy));
                                        float _1190 = precise::atan2(_1187, -((((-2.0) * _1167) * _1171) + _1174)) * 0.3333333432674407958984375;
                                        float _1193 = 2.0 * sqrt(-_1171);
                                        float _1195 = _1193 * cos(_1190);
                                        float _1198 = _1193 * cos(_1190 + 2.0943334102630615234375);
                                        float _1203 = (((_1195 + _1198) > (2.0 * _1167)) ? _1195 : _1198) - _1167;
                                        float _1204 = -_1150;
                                        float _1206 = 2.0 * _1168;
                                        float _1212 = precise::atan2(_1150 * _1187, -((_1204 * _1174) + (_1206 * _1177))) * 0.3333333432674407958984375;
                                        float _1215 = 2.0 * sqrt(-_1177);
                                        float _1217 = _1215 * cos(_1212);
                                        float _1220 = _1215 * cos(_1212 + 2.0943334102630615234375);
                                        float _1224 = (((_1217 + _1220) < _1206) ? _1217 : _1220) + _1168;
                                        float _1227 = ((-_1203) * _1224) - _1204;
                                        float _1235 = _1204 / _1224;
                                        float _1236 = ((_1168 * _1227) - (_1167 * (_1203 * _1204))) / ((_1169 * _1227) + (_1168 * _1224));
                                        float3 _1237 = float3(_1235, _1236, _1203);
                                        float3 _1252;
                                        if ((_1235 < _1236) && (_1235 < _1203))
                                        {
                                            _1252 = _1237.yxz;
                                        }
                                        else
                                        {
                                            float3 _1250;
                                            if ((_1203 < _1235) && (_1203 < _1236))
                                            {
                                                _1250 = _1237.xzy;
                                            }
                                            else
                                            {
                                                _1250 = _1237;
                                            }
                                            _1252 = _1250;
                                        }
                                        float _1267 = -_1252.y;
                                        float _1269 = sqrt(_1267 / _1252.z);
                                        float _1271 = sqrt(_1267 / _1252.x);
                                        float _1279 = (_1269 * _1271) * rsqrt((1.0 + (_1269 * _1269)) * (1.0 + (_1271 * _1271)));
                                        _1293 = float3(_1279 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1148 * _1144) / (_1148 - _1252.y), (_1149 * _1146) / (_1149 - _1252.y), 1.0) * transpose(float3x3(_1134, _1133, _1141))).z * 0.5) + 0.5, _1279) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1530;
                                    do
                                    {
                                        float3 _1296 = _1054 * _1031;
                                        float3 _1297 = _1056 * _1031;
                                        float3 _1298 = _1058 * _1031;
                                        float _1300 = dot(cross(_1297, _1298), _1296);
                                        bool _1301 = _1300 < 9.9999999747524270787835121154785e-07;
                                        if (_1005 && _1301)
                                        {
                                            _1530 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_990 && _1301) && (_1300 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1530 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1311 = dot(_1297, _1297);
                                        float _1312 = dot(_1298, _1298);
                                        float _1313 = dot(_1297, _1298);
                                        float _1315 = _1311 * _1312;
                                        float _1368;
                                        float _1369;
                                        float3 _1370;
                                        float3 _1371;
                                        if ((abs(_1313) / sqrt(_1315)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1328 = _1311 + _1312;
                                            float _1333 = 2.0 * sqrt(((-_1313) * _1313) + _1315);
                                            float _1336 = 0.5 * sqrt(_1328 - _1333);
                                            float _1339 = 0.5 * sqrt(_1328 + _1333);
                                            float _1340 = _1336 + _1339;
                                            float _1341 = _1336 - _1339;
                                            float _1342 = _1340 * _1340;
                                            float _1343 = _1341 * _1341;
                                            float3 _1362;
                                            float3 _1363;
                                            if (_1311 > _1312)
                                            {
                                                float3 _1355 = _1297 * _1313;
                                                _1362 = _1355 + (_1298 * (_1343 - _1311));
                                                _1363 = _1355 + (_1298 * (_1342 - _1311));
                                            }
                                            else
                                            {
                                                float3 _1348 = _1298 * _1313;
                                                _1362 = _1348 + (_1297 * (_1343 - _1312));
                                                _1363 = _1348 + (_1297 * (_1342 - _1312));
                                            }
                                            _1368 = 1.0 / _1343;
                                            _1369 = 1.0 / _1342;
                                            _1370 = fast::normalize(_1362);
                                            _1371 = fast::normalize(_1363);
                                        }
                                        else
                                        {
                                            float _1322 = 1.0 / _1311;
                                            float _1323 = 1.0 / _1312;
                                            _1368 = _1323;
                                            _1369 = _1322;
                                            _1370 = _1298 * sqrt(_1323);
                                            _1371 = _1297 * sqrt(_1322);
                                        }
                                        float3 _1372 = cross(_1371, _1370);
                                        float3 _1378;
                                        if (dot(_1296, _1372) < 0.0)
                                        {
                                            _1378 = _1372 * (-1.0);
                                        }
                                        else
                                        {
                                            _1378 = _1372;
                                        }
                                        float _1379 = dot(_1378, _1296);
                                        float _1381 = dot(_1371, _1296) / _1379;
                                        float _1383 = dot(_1370, _1296) / _1379;
                                        float _1384 = _1379 * _1379;
                                        float _1385 = _1369 * _1384;
                                        float _1386 = _1368 * _1384;
                                        float _1387 = _1385 * _1386;
                                        float _1389 = 1.0 + (_1381 * _1381);
                                        float _1390 = _1383 * _1383;
                                        float4 _1400 = float4(_1387, ((_1387 * (_1389 + _1390)) - _1385) - _1386, (1.0 - (_1385 * _1389)) - (_1386 * (1.0 + _1390)), 1.0);
                                        float2 _1402 = _1400.yz * float2(0.3333333432674407958984375);
                                        float _1404 = _1402.y;
                                        float _1405 = _1402.x;
                                        float _1406 = -_1404;
                                        float _1408 = (_1406 * _1404) + _1405;
                                        float _1409 = -_1405;
                                        float _1411 = (_1409 * _1404) + _1387;
                                        float _1414 = dot(float2(_1404, _1409), float4(_1400.x, _1402.x, _1402.y, _1400.w).xy);
                                        float _1424 = sqrt(dot(float2(4.0 * _1408, -_1411), float3(_1408, _1411, _1414).zy));
                                        float _1427 = precise::atan2(_1424, -((((-2.0) * _1404) * _1408) + _1411)) * 0.3333333432674407958984375;
                                        float _1430 = 2.0 * sqrt(-_1408);
                                        float _1432 = _1430 * cos(_1427);
                                        float _1435 = _1430 * cos(_1427 + 2.0943334102630615234375);
                                        float _1440 = (((_1432 + _1435) > (2.0 * _1404)) ? _1432 : _1435) - _1404;
                                        float _1441 = -_1387;
                                        float _1443 = 2.0 * _1405;
                                        float _1449 = precise::atan2(_1387 * _1424, -((_1441 * _1411) + (_1443 * _1414))) * 0.3333333432674407958984375;
                                        float _1452 = 2.0 * sqrt(-_1414);
                                        float _1454 = _1452 * cos(_1449);
                                        float _1457 = _1452 * cos(_1449 + 2.0943334102630615234375);
                                        float _1461 = (((_1454 + _1457) < _1443) ? _1454 : _1457) + _1405;
                                        float _1464 = ((-_1440) * _1461) - _1441;
                                        float _1472 = _1441 / _1461;
                                        float _1473 = ((_1405 * _1464) - (_1404 * (_1440 * _1441))) / ((_1406 * _1464) + (_1405 * _1461));
                                        float3 _1474 = float3(_1472, _1473, _1440);
                                        float3 _1489;
                                        if ((_1472 < _1473) && (_1472 < _1440))
                                        {
                                            _1489 = _1474.yxz;
                                        }
                                        else
                                        {
                                            float3 _1487;
                                            if ((_1440 < _1472) && (_1440 < _1473))
                                            {
                                                _1487 = _1474.xzy;
                                            }
                                            else
                                            {
                                                _1487 = _1474;
                                            }
                                            _1489 = _1487;
                                        }
                                        float _1504 = -_1489.y;
                                        float _1506 = sqrt(_1504 / _1489.z);
                                        float _1508 = sqrt(_1504 / _1489.x);
                                        float _1516 = (_1506 * _1508) * rsqrt((1.0 + (_1506 * _1506)) * (1.0 + (_1508 * _1508)));
                                        _1530 = float3(_1516 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1385 * _1381) / (_1385 - _1489.y), (_1386 * _1383) / (_1386 - _1489.y), 1.0) * transpose(float3x3(_1371, _1370, _1378))).z * 0.5) + 0.5, _1516) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1531 = _1293;
                                    _1532 = _1530;
                                }
                                else
                                {
                                    _1531 = float3(0.0);
                                    _1532 = float3(0.0);
                                }
                                _1843 = _1531;
                                _1844 = _1532;
                            }
                            _1853 = _1843;
                            _1854 = _1844 * (((_304 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_748].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _320), 0.0, 1.0)) * _1024.x) + ((float3(1.0) - _304) * _1024.y));
                            break;
                        } while(false);
                        _1855 = _1853;
                        _1856 = _1854;
                    }
                    else
                    {
                        float3 _917 = fast::normalize(_349 + _772);
                        float3 _920 = float3(_911);
                        float3 _921 = float3(fast::clamp(dot(_349, _917), 0.0, 1.0));
                        float3 _925 = _368 + (((_921 * 2.0) * _921) * _354);
                        float _926 = _925.x;
                        float3 _927 = float3(1.0) - _920;
                        float _928 = _927.x;
                        float3 _939;
                        _939.x = (_920 * ((mix(1.0, _926, (((_928 * _928) * _928) * _928) * _928) * mix(1.0, _926, _386)) * _367)).x;
                        float _941 = fast::clamp(dot(_320, _917), 0.0, 1.0);
                        float _945 = (((_941 * _395) - _941) * _941) + 1.0;
                        _1855 = _939;
                        _1856 = (mix(_304, _424, float3(powr(1.0 - fast::clamp(dot(_772, _917), 0.0, 1.0), 5.0))) * ((_395 / (_945 * _945)) * (0.5 / ((_911 * _409) + (_361 * sqrt(((((-_911) * _395) + _911) * _911) + _395)))))) * _911;
                    }
                    _1862 = _681 + (_1856 * _904);
                    _1863 = _683 + (_904 * _1855.x);
                }
                else
                {
                    _1862 = _681;
                    _1863 = _683;
                }
                _682 = _1862;
                _684 = _1863;
            }
            else
            {
                _682 = _681;
                _684 = _683;
            }
            _679 = _678;
            _686 = _685;
            int _1866;
            uint _1868;
            uint _1869;
            int _1865 = _687;
            for (;;)
            {
                if (_686 < 8u)
                {
                    _1866 = int(spvFindLSB(_679 & uint((_1865 < 31) ? (~((1 << ((_1865 + 1) & 31)) - 1)) : 0)));
                    if (_1866 >= 0)
                    {
                        _688 = _1866;
                        break;
                    }
                    _1869 = _686 + 1u;
                    _1868 = Fwd_TileLightMask._m0[_1869 + _451];
                    _1865 = _1866;
                    _679 = _1868;
                    _686 = _1869;
                    continue;
                }
                else
                {
                    _688 = _1865;
                    break;
                }
            }
            _678 = _679;
            _681 = _682;
            _683 = _684;
            _685 = _686;
            _687 = _688;
            continue;
        }
        float3 _699 = ((_683 * (mix(PER_MATERIAL.MatDifColor.xyz * _258.xyz, float3(_288.xyz), _293) * fast::clamp(1.0 - dot(_304, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _681) + _216;
        float4 _700 = float4(_699.x, _699.y, _699.z, float4(0.0).w);
        _700.w = 1.0;
        float _740 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1892;
        if (abs(_740) > 0.00999999977648258209228515625)
        {
            _1892 = (exp(_740 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _740;
        }
        else
        {
            _1892 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1893 = length(in.in_var_TEXCOORD3.xyz);
        float _1903 = fast::clamp((_1893 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1913 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1892 * (_1893 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1903 * (2.0 - _1903)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1917 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_175, _175, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1942 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1917 * (2.0 - _1917)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1893 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_452, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1913).xyz, _700.xyz, float3(fast::clamp(_1913, 0.0, 1.0)));
        _1944 = float4(_1942.x, _1942.y, _1942.z, _700.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1944;
    return out;
}

