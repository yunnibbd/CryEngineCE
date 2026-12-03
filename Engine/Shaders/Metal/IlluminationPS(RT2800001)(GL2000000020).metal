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
    float _0EmittanceMapGamma_1_2_3;
    char _m6_pad[88];
    float2 _0_1SSSIndex_2_3;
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

constant float3 _169 = {};
constant float3 _170 = {};
constant float _171 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], texture_buffer<uint> Fwd_TileLightMask [[texture(12)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1891;
    do
    {
        float3 _187 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _189 = dot(_187, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _213;
        if (_189)
        {
            float4 _198 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _199 = _198.xyz;
            _213 = _187 * precise::max((_199 * powr(precise::max(dot(_199, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _198.w, float3(0.0)).xyz;
        }
        else
        {
            _213 = _187;
        }
        if (_189 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1891 = float4(_213.x, _213.y, _213.z, float4(0.0).w);
            break;
        }
        float4 _232 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _233 = float3(_232.y, _232.x, _169.z);
        float2 _234 = _232.yx;
        _233.z = sqrt(fast::clamp(1.0 + dot(_234, -_234), 0.0, 1.0));
        float4 _247 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _249 = PER_MATERIAL.MatSpecColor.w * _247.x;
        float4 _255 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _264 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _233);
        float2 _269 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _274 = _269 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _277 = int(_274.x);
        int _278 = int(_274.y);
        int3 _280 = int4(_277, _278, 0, 0).xyz;
        float3 _291 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_280.xy), uint(_280.z), 0).x);
        float3 _293 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _295 = fast::clamp(dot(_264, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _297 = 1.0 - precise::min(_249, 1.0);
        float _298 = _297 * _297;
        float3 _300 = fast::normalize(_293 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _304 = abs(dot(_264, _293));
        float _305 = _304 + 9.9999997473787516355514526367188e-06;
        float3 _306 = float3(_295);
        float3 _308 = float3(fast::clamp(dot(_293, _300), 0.0, 1.0));
        float _311 = mix(1.0, 0.662251651287078857421875, _298);
        float3 _312 = float3(0.5 * _298);
        float3 _316 = _312 + (((_308 * 2.0) * _308) * _298);
        float _317 = _316.x;
        float3 _318 = float3(1.0) - _306;
        float _319 = _318.x;
        float3 _325 = float3(1.0) - precise::max(float3(_305), float3(0.100000001490116119384765625));
        float _326 = _325.x;
        float _330 = (((_326 * _326) * _326) * _326) * _326;
        float _336 = 1.0 - _249;
        float _337 = _336 * _336;
        float _338 = precise::max(_337, 0.001000000047497451305389404296875);
        float _339 = _338 * _338;
        float _341 = fast::clamp(dot(_264, _300), 0.0, 1.0);
        float _345 = (((_341 * _339) - _341) * _341) + 1.0;
        float _353 = sqrt((((((-9.9999997473787516355514526367188e-06) - _304) * _339) + _305) * _305) + _339);
        float3 _368 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _382 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _384 = _382.x;
        uint _395 = ((uint(_269.y * float(_382.y)) * _384) + uint(_269.x * float(_384))) * 8u;
        float3 _396 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _397 = -_396;
        float _399 = 6.0 - (_249 * 6.0);
        float _401 = fast::clamp(dot(_397, _264), 0.0, 1.0);
        float4 _405 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_401, _249), level(0.0));
        float3 _408 = mix(_405.xxx, _405.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _411 = Fwd_RandomRotations.read(uint2(uint2(_274)), 0u);
        float _412 = _411.w;
        float _414 = fast::clamp(1.0 - _412, 0.0, 1.0);
        float _417 = fast::clamp(1.0 - (_412 * 1.5), 0.0, 1.0);
        float _418 = _414 * _414;
        float _420 = precise::max(_417 * _417, 0.300000011920928955078125);
        float _425 = fast::clamp((powr(_401 + _420, _249) - 1.0) + _420, 0.0, 1.0);
        uint4 _427 = Fwd_TileLightMask.read(uint(_395));
        uint _428 = _427.x;
        float3 _430;
        float3 _433;
        _430 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _368, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _300), 0.0, 1.0), 5.0))) * ((_339 / (_345 * _345)) * (0.5 / ((_295 * _353) + (_305 * sqrt(((((-_295) * _339) + _295) * _295) + _339)))))) * _295) * _291;
        _433 = _291 * (_306 * ((mix(1.0, _317, (((_319 * _319) * _319) * _319) * _319) * mix(1.0, _317, _330)) * _311)).x;
        float3 _431;
        float3 _434;
        float _436;
        int _438;
        uint _440;
        uint _442;
        int _445;
        float _435 = 0.0;
        int _437 = -1;
        uint _439 = _428;
        uint _441 = 0u;
        for (;;)
        {
            _445 = _437;
            _440 = _439;
            _442 = _441;
            int _446;
            uint _448;
            uint _449;
            for (;;)
            {
                if (_442 < 8u)
                {
                    _446 = int(spvFindLSB(_440 & uint((_445 < 31) ? (~((1 << ((_445 + 1) & 31)) - 1)) : 0)));
                    if (_446 >= 0)
                    {
                        _438 = _446;
                        break;
                    }
                    _449 = _442 + 1u;
                    _448 = Fwd_TileLightMask.read(uint((_449 + _395))).x;
                    _445 = _446;
                    _440 = _448;
                    _442 = _449;
                    continue;
                }
                else
                {
                    _438 = _445;
                    break;
                }
            }
            uint _471 = uint(_438) + (_442 * 32u);
            int _474 = int(Fwd_TiledLightsShadeInfo._m0[_471].lightType);
            if ((_438 < 0) || (_474 > 4))
            {
                break;
            }
            if (((_474 == 1) && (_435 < 1.0)) && true)
            {
                float3 _497 = Fwd_TiledLightsShadeInfo._m0[_471].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _501 = dot(Fwd_TiledLightsShadeInfo._m0[_471].projectorMatrix[0u].xyz, _497);
                float _505 = dot(Fwd_TiledLightsShadeInfo._m0[_471].projectorMatrix[1u].xyz, _497);
                float _509 = dot(Fwd_TiledLightsShadeInfo._m0[_471].projectorMatrix[2u].xyz, _497);
                float3 _510 = float3(_501, _505, _509);
                float3 _621;
                float3 _622;
                float _623;
                if (((abs(_501) < 1.0) && (abs(_505) < 1.0)) && (abs(_509) < 1.0))
                {
                    float3 _521 = _510 * _510;
                    float3 _522 = _521.yzx;
                    float3 _523 = _521.zxy;
                    float3 _536 = (_510 * sqrt((float3(1.0) - ((_522 + _523) * 0.5)) + ((_522 * _523) * 0.3333333432674407958984375))) * 1.0;
                    float _542 = fast::clamp(fast::clamp(1.0 + dot(_536, -_536), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_471].attenuationParams)[1], 0.0, 1.0);
                    float _558 = (1.0 - _435) * (((_542 * _542) * (3.0 - (2.0 * _542))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_471].attenuationParams)[0]);
                    float _560 = float(Fwd_TiledLightsShadeInfo._m0[_471].resIndex & 65535u);
                    float4 _564 = float4(_264, _560);
                    float3 _574 = Fwd_TiledLightsShadeInfo._m0[_471].color.xyz * _558;
                    float3 _585 = fast::normalize(reflect(_396, _264));
                    float3 _591 = select((_497 + Fwd_TiledLightsShadeInfo._m0[_471].shadowMatrix[0u].xyz) / _585, (_497 + Fwd_TiledLightsShadeInfo._m0[_471].shadowMatrix[1u].xyz) / _585, _585 > float3(0.0));
                    float4 _604 = float4((-_497) + (_585 * precise::min(precise::min(_591.x, _591.y), _591.z)), _560);
                    float4 _608 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _604.xyz, uint(rint(_604.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_471].resIndex >> 24u) & 255u), _399)));
                    _621 = _430 + ((((float3(_608.xyz) * _408).xyz * _574) * _425) * Fwd_TiledLightsShadeInfo._m0[_471].color.w);
                    _622 = _433 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _564.xyz, uint(rint(_564.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_471].resIndex >> 16u) & 255u))).xyz).xyz * _574) * _418);
                    _623 = _435 + _558;
                }
                else
                {
                    _621 = _430;
                    _622 = _433;
                    _623 = _435;
                }
                _431 = _621;
                _434 = _622;
                _436 = _623;
            }
            else
            {
                _431 = _430;
                _434 = _433;
                _436 = _435;
            }
            _430 = _431;
            _433 = _434;
            _435 = _436;
            _437 = _438;
            _439 = _440;
            _441 = _442;
            continue;
        }
        float3 _627;
        float3 _629;
        _627 = _430;
        _629 = _433;
        uint _625;
        float3 _628;
        float3 _630;
        uint _632;
        int _634;
        uint _624 = _440;
        uint _631 = _442;
        int _633 = _438;
        for (;;)
        {
            if (_633 < 0)
            {
                break;
            }
            uint _694 = uint(_633) + (_631 * 32u);
            int _697 = int(Fwd_TiledLightsShadeInfo._m0[_694].lightType);
            float3 _708 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _709 = Fwd_TiledLightsShadeInfo._m0[_694].posRad.xyz - _708;
            float _712 = length(_709);
            if ((true && (_697 > 4)) && (_712 < Fwd_TiledLightsShadeInfo._m0[_694].posRad.w))
            {
                float3 _718 = fast::normalize(_709);
                float _727 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_694].posRad.w - _712) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_694].posRad.w), 0.0, 1.0);
                float _731 = 1.0 + (precise::max(_712 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_694].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_694].attenuationParams)[0]);
                float _734 = (_727 * _727) / (_731 * _731);
                float3 _735 = Fwd_TiledLightsShadeInfo._m0[_694].color.xyz * _734;
                float3 _832;
                bool _833;
                bool _834;
                if (_697 == 6)
                {
                    float3 _829;
                    bool _830;
                    bool _831;
                    if (_734 > 0.0)
                    {
                        float4 _793 = float4(_708, 1.0) * Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix;
                        float _794 = _793.w;
                        float2 _797 = _793.xy / float2(_794);
                        float _799 = _797.x;
                        float _800 = _797.y;
                        bool _806 = ((_794 < 0.0) || (precise::min(_799, _800) < 0.0)) || (precise::max(_799, _800) > 1.0);
                        float3 _823;
                        if (_806)
                        {
                            _823 = _735;
                        }
                        else
                        {
                            float3 _817 = float3(_799, _800, float(Fwd_TiledLightsShadeInfo._m0[_694].resIndex & 65535u));
                            _823 = _735 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _817.xy, uint(rint(_817.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_694].resIndex >> 16u) & 255u))).xxx;
                        }
                        _829 = _823;
                        _830 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_694].shadowParams)[0] > 0.0) ? true : false;
                        _831 = _806 ? true : false;
                    }
                    else
                    {
                        _829 = _735;
                        _830 = false;
                        _831 = false;
                    }
                    _832 = _829;
                    _833 = _830;
                    _834 = _831;
                }
                else
                {
                    bool _740 = _697 == 7;
                    bool _782;
                    if (_740)
                    {
                        float3 _743 = abs(_709);
                        float _744 = _743.x;
                        float _745 = _743.y;
                        float _747 = _743.z;
                        _782 = Fwd_TiledLightsShadeInfo._m0[_694].resIndex != uint((((int(_744 > _745) * int(_744 > _747)) * int(_709.x == _744)) + ((int(_744 <= _745) * int(_745 > _747)) * (2 + int(_709.y == _745)))) + ((int(_744 <= _747) * int(_745 <= _747)) * (4 + int(_709.z == _747))));
                    }
                    else
                    {
                        _782 = false;
                    }
                    _832 = _735;
                    _833 = _740 ? true : false;
                    _834 = _782;
                }
                float3 _1808;
                float3 _1809;
                if (!_834)
                {
                    float _849;
                    if (_833)
                    {
                        uint3 _844 = uint3(int3(_277, _278, int(Fwd_TiledLightsShadeInfo._m0[_694].shadowMaskIndex)));
                        _849 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_844.xy), uint(_844.z), 0u)).x;
                    }
                    else
                    {
                        _849 = 1.0;
                    }
                    float3 _850 = _832 * _849;
                    float _857 = fast::clamp(dot(_264, _718), 0.0, 1.0);
                    float3 _1801;
                    float3 _1802;
                    if (_697 == 8)
                    {
                        float _913 = float(Fwd_TiledLightsShadeInfo._m0[_694].resIndex & 65535u);
                        float3 _1799;
                        float3 _1800;
                        do
                        {
                            float3 _920 = float3(Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[0].z);
                            float3 _924 = float3(Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[1].z);
                            float3 _928 = float3(Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[2].z);
                            float3 _932 = float3(Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[3].z);
                            uint _934 = uint(Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[0].w);
                            bool _936 = Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[1].w != 0.0;
                            bool _938 = Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[2].w != 0.0;
                            float3 _948 = _920 - in.in_var_TEXCOORD3.xyz;
                            bool _950 = dot(_948, cross(_924 - _920, _932 - _920)) < 0.0;
                            bool _951 = !_936;
                            if (_950 && _951)
                            {
                                _1799 = float3(0.0);
                                _1800 = float3(0.0);
                                break;
                            }
                            float _957 = fast::clamp(dot(_264, _397), 0.0, 1.0);
                            float2 _962 = (float2(precise::max(_337, 0.0199999995529651641845703125), sqrt(1.0 - _957)) * 0.984375) + float2(0.0078125);
                            float4 _966 = LTCTex_1.sample(SampStateTrilinearClamp, _962, level(0.0));
                            float4 _970 = LTCTex_2.sample(SampStateTrilinearClamp, _962, level(0.0));
                            float3x3 _977 = float3x3(float3(_966.x, 0.0, _966.z), float3(0.0, 1.0, 0.0), float3(_966.y, 0.0, _966.w));
                            float3 _980 = fast::normalize(_397 - (_264 * _957));
                            float3 _981 = cross(_264, _980);
                            float3 _1789;
                            float3 _1790;
                            if (_934 == 1u)
                            {
                                float3x3 _1479 = float3x3(_980, _981, _264);
                                float3x3 _1480 = _1479 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1481 = _948 * _1480;
                                float3 _1482 = _924 - in.in_var_TEXCOORD3.xyz;
                                float3 _1483 = _1482 * _1480;
                                float3 _1484 = _928 - in.in_var_TEXCOORD3.xyz;
                                float3 _1486 = _932 - in.in_var_TEXCOORD3.xyz;
                                float3 _1487 = _1486 * _1480;
                                float3 _1530;
                                if (_938)
                                {
                                    float3 _1490 = _1483 - _1481;
                                    float3 _1491 = _1487 - _1481;
                                    float3 _1492 = cross(_1490, _1491);
                                    float _1493 = dot(_1492, _1492);
                                    float _1494 = dot(_1492, _1481);
                                    float3 _1498 = ((_1492 * _1494) / float3(_1493)) - _1481;
                                    float _1499 = dot(_1490, _1491);
                                    float _1501 = 1.0 / dot(_1490, _1490);
                                    float3 _1504 = _1491 - ((_1490 * _1499) * _1501);
                                    float _1507 = dot(_1504, _1498) / dot(_1504, _1504);
                                    float3 _1522 = float3(float2(0.125) + (float2((dot(_1490, _1498) * _1501) - ((_1499 * _1501) * _1507), _1507) * 0.75), _913);
                                    _1530 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1522.xy, uint(rint(_1522.z)), level(log(2048.0 * (abs(_1494) / powr(_1493, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1530 = float3(1.0);
                                }
                                float3 _1531 = fast::normalize(_1481);
                                float3 _1532 = fast::normalize(_1483);
                                float3 _1533 = fast::normalize(_1484 * _1480);
                                float3 _1534 = fast::normalize(_1487);
                                float _1535 = dot(_1531, _1532);
                                float _1536 = abs(_1535);
                                float _1544 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1536)) * _1536)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1536) * _1536));
                                float _1555 = dot(_1532, _1533);
                                float _1556 = abs(_1555);
                                float _1564 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1556)) * _1556)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1556) * _1556));
                                float _1576 = dot(_1533, _1534);
                                float _1577 = abs(_1576);
                                float _1585 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1577)) * _1577)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1577) * _1577));
                                float _1597 = dot(_1534, _1531);
                                float _1598 = abs(_1597);
                                float _1606 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1598)) * _1598)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1598) * _1598));
                                float3 _1617 = (((cross(_1531, _1532) * ((_1535 > 0.0) ? _1544 : ((0.5 * rsqrt(precise::max(1.0 - (_1535 * _1535), 1.0000000116860974230803549289703e-07))) - _1544))) + (cross(_1532, _1533) * ((_1555 > 0.0) ? _1564 : ((0.5 * rsqrt(precise::max(1.0 - (_1555 * _1555), 1.0000000116860974230803549289703e-07))) - _1564)))) + (cross(_1533, _1534) * ((_1576 > 0.0) ? _1585 : ((0.5 * rsqrt(precise::max(1.0 - (_1576 * _1576), 1.0000000116860974230803549289703e-07))) - _1585)))) + (cross(_1534, _1531) * ((_1597 > 0.0) ? _1606 : ((0.5 * rsqrt(precise::max(1.0 - (_1597 * _1597), 1.0000000116860974230803549289703e-07))) - _1606)));
                                float _1618 = length(_1617);
                                float3x3 _1636 = _1479 * _977;
                                float3 _1637 = _948 * _1636;
                                float3 _1638 = _1482 * _1636;
                                float3 _1640 = _1486 * _1636;
                                float3 _1683;
                                if (_938)
                                {
                                    float3 _1643 = _1638 - _1637;
                                    float3 _1644 = _1640 - _1637;
                                    float3 _1645 = cross(_1643, _1644);
                                    float _1646 = dot(_1645, _1645);
                                    float _1647 = dot(_1645, _1637);
                                    float3 _1651 = ((_1645 * _1647) / float3(_1646)) - _1637;
                                    float _1652 = dot(_1643, _1644);
                                    float _1654 = 1.0 / dot(_1643, _1643);
                                    float3 _1657 = _1644 - ((_1643 * _1652) * _1654);
                                    float _1660 = dot(_1657, _1651) / dot(_1657, _1657);
                                    float3 _1675 = float3(float2(0.125) + (float2((dot(_1643, _1651) * _1654) - ((_1652 * _1654) * _1660), _1660) * 0.75), _913);
                                    _1683 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1675.xy, uint(rint(_1675.z)), level(log(2048.0 * (abs(_1647) / powr(_1646, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1683 = float3(1.0);
                                }
                                float3 _1684 = fast::normalize(_1637);
                                float3 _1685 = fast::normalize(_1638);
                                float3 _1686 = fast::normalize(_1484 * _1636);
                                float3 _1687 = fast::normalize(_1640);
                                float _1688 = dot(_1684, _1685);
                                float _1689 = abs(_1688);
                                float _1697 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1689)) * _1689)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1689) * _1689));
                                float _1708 = dot(_1685, _1686);
                                float _1709 = abs(_1708);
                                float _1717 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1709)) * _1709)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1709) * _1709));
                                float _1729 = dot(_1686, _1687);
                                float _1730 = abs(_1729);
                                float _1738 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1730)) * _1730)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1730) * _1730));
                                float _1750 = dot(_1687, _1684);
                                float _1751 = abs(_1750);
                                float _1759 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1751)) * _1751)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1751) * _1751));
                                float3 _1770 = (((cross(_1684, _1685) * ((_1688 > 0.0) ? _1697 : ((0.5 * rsqrt(precise::max(1.0 - (_1688 * _1688), 1.0000000116860974230803549289703e-07))) - _1697))) + (cross(_1685, _1686) * ((_1708 > 0.0) ? _1717 : ((0.5 * rsqrt(precise::max(1.0 - (_1708 * _1708), 1.0000000116860974230803549289703e-07))) - _1717)))) + (cross(_1686, _1687) * ((_1729 > 0.0) ? _1738 : ((0.5 * rsqrt(precise::max(1.0 - (_1729 * _1729), 1.0000000116860974230803549289703e-07))) - _1738)))) + (cross(_1687, _1684) * ((_1750 > 0.0) ? _1759 : ((0.5 * rsqrt(precise::max(1.0 - (_1750 * _1750), 1.0000000116860974230803549289703e-07))) - _1759)));
                                float _1771 = length(_1770);
                                float _1772 = _1770.z;
                                _1789 = float3(_1618 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_950 ? (-_1617.z) : _1617.z) / _1618) * 0.5) + 0.5, _1618) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1530;
                                _1790 = float3(_1771 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_950 ? (-_1772) : _1772) / _1771) * 0.5) + 0.5, _1771) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1683;
                            }
                            else
                            {
                                float3 _1477;
                                float3 _1478;
                                if (_934 == 2u)
                                {
                                    float3 _1000;
                                    float3 _1002;
                                    float3 _1004;
                                    float3 _1239;
                                    do
                                    {
                                        float3x3 _993 = float3x3(_980, _981, _264);
                                        float3 _994 = _948 * _993;
                                        float3 _996 = (_924 - in.in_var_TEXCOORD3.xyz) * _993;
                                        float3 _998 = (_928 - in.in_var_TEXCOORD3.xyz) * _993;
                                        _1000 = (_994 + _998) * 0.5;
                                        _1002 = (_996 - _998) * 0.5;
                                        _1004 = (_996 - _994) * 0.5;
                                        float3 _1005 = _1000 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1006 = _1002 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1007 = _1004 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1009 = dot(cross(_1006, _1007), _1005);
                                        bool _1010 = _1009 < 9.9999999747524270787835121154785e-07;
                                        if (_951 && _1010)
                                        {
                                            _1239 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_936 && _1010) && (_1009 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1239 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1020 = dot(_1006, _1006);
                                        float _1021 = dot(_1007, _1007);
                                        float _1022 = dot(_1006, _1007);
                                        float _1024 = _1020 * _1021;
                                        float _1077;
                                        float _1078;
                                        float3 _1079;
                                        float3 _1080;
                                        if ((abs(_1022) / sqrt(_1024)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1037 = _1020 + _1021;
                                            float _1042 = 2.0 * sqrt(((-_1022) * _1022) + _1024);
                                            float _1045 = 0.5 * sqrt(_1037 - _1042);
                                            float _1048 = 0.5 * sqrt(_1037 + _1042);
                                            float _1049 = _1045 + _1048;
                                            float _1050 = _1045 - _1048;
                                            float _1051 = _1049 * _1049;
                                            float _1052 = _1050 * _1050;
                                            float3 _1071;
                                            float3 _1072;
                                            if (_1020 > _1021)
                                            {
                                                float3 _1064 = _1006 * _1022;
                                                _1071 = _1064 + (_1007 * (_1052 - _1020));
                                                _1072 = _1064 + (_1007 * (_1051 - _1020));
                                            }
                                            else
                                            {
                                                float3 _1057 = _1007 * _1022;
                                                _1071 = _1057 + (_1006 * (_1052 - _1021));
                                                _1072 = _1057 + (_1006 * (_1051 - _1021));
                                            }
                                            _1077 = 1.0 / _1052;
                                            _1078 = 1.0 / _1051;
                                            _1079 = fast::normalize(_1071);
                                            _1080 = fast::normalize(_1072);
                                        }
                                        else
                                        {
                                            float _1031 = 1.0 / _1020;
                                            float _1032 = 1.0 / _1021;
                                            _1077 = _1032;
                                            _1078 = _1031;
                                            _1079 = _1007 * sqrt(_1032);
                                            _1080 = _1006 * sqrt(_1031);
                                        }
                                        float3 _1081 = cross(_1080, _1079);
                                        float3 _1087;
                                        if (dot(_1005, _1081) < 0.0)
                                        {
                                            _1087 = _1081 * (-1.0);
                                        }
                                        else
                                        {
                                            _1087 = _1081;
                                        }
                                        float _1088 = dot(_1087, _1005);
                                        float _1090 = dot(_1080, _1005) / _1088;
                                        float _1092 = dot(_1079, _1005) / _1088;
                                        float _1093 = _1088 * _1088;
                                        float _1094 = _1078 * _1093;
                                        float _1095 = _1077 * _1093;
                                        float _1096 = _1094 * _1095;
                                        float _1098 = 1.0 + (_1090 * _1090);
                                        float _1099 = _1092 * _1092;
                                        float4 _1109 = float4(_1096, ((_1096 * (_1098 + _1099)) - _1094) - _1095, (1.0 - (_1094 * _1098)) - (_1095 * (1.0 + _1099)), 1.0);
                                        float2 _1111 = _1109.yz * float2(0.3333333432674407958984375);
                                        float _1113 = _1111.y;
                                        float _1114 = _1111.x;
                                        float _1115 = -_1113;
                                        float _1117 = (_1115 * _1113) + _1114;
                                        float _1118 = -_1114;
                                        float _1120 = (_1118 * _1113) + _1096;
                                        float _1123 = dot(float2(_1113, _1118), float4(_1109.x, _1111.x, _1111.y, _1109.w).xy);
                                        float _1133 = sqrt(dot(float2(4.0 * _1117, -_1120), float3(_1117, _1120, _1123).zy));
                                        float _1136 = precise::atan2(_1133, -((((-2.0) * _1113) * _1117) + _1120)) * 0.3333333432674407958984375;
                                        float _1139 = 2.0 * sqrt(-_1117);
                                        float _1141 = _1139 * cos(_1136);
                                        float _1144 = _1139 * cos(_1136 + 2.0943334102630615234375);
                                        float _1149 = (((_1141 + _1144) > (2.0 * _1113)) ? _1141 : _1144) - _1113;
                                        float _1150 = -_1096;
                                        float _1152 = 2.0 * _1114;
                                        float _1158 = precise::atan2(_1096 * _1133, -((_1150 * _1120) + (_1152 * _1123))) * 0.3333333432674407958984375;
                                        float _1161 = 2.0 * sqrt(-_1123);
                                        float _1163 = _1161 * cos(_1158);
                                        float _1166 = _1161 * cos(_1158 + 2.0943334102630615234375);
                                        float _1170 = (((_1163 + _1166) < _1152) ? _1163 : _1166) + _1114;
                                        float _1173 = ((-_1149) * _1170) - _1150;
                                        float _1181 = _1150 / _1170;
                                        float _1182 = ((_1114 * _1173) - (_1113 * (_1149 * _1150))) / ((_1115 * _1173) + (_1114 * _1170));
                                        float3 _1183 = float3(_1181, _1182, _1149);
                                        float3 _1198;
                                        if ((_1181 < _1182) && (_1181 < _1149))
                                        {
                                            _1198 = _1183.yxz;
                                        }
                                        else
                                        {
                                            float3 _1196;
                                            if ((_1149 < _1181) && (_1149 < _1182))
                                            {
                                                _1196 = _1183.xzy;
                                            }
                                            else
                                            {
                                                _1196 = _1183;
                                            }
                                            _1198 = _1196;
                                        }
                                        float _1213 = -_1198.y;
                                        float _1215 = sqrt(_1213 / _1198.z);
                                        float _1217 = sqrt(_1213 / _1198.x);
                                        float _1225 = (_1215 * _1217) * rsqrt((1.0 + (_1215 * _1215)) * (1.0 + (_1217 * _1217)));
                                        _1239 = float3(_1225 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1094 * _1090) / (_1094 - _1198.y), (_1095 * _1092) / (_1095 - _1198.y), 1.0) * transpose(float3x3(_1080, _1079, _1087))).z * 0.5) + 0.5, _1225) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1476;
                                    do
                                    {
                                        float3 _1242 = _1000 * _977;
                                        float3 _1243 = _1002 * _977;
                                        float3 _1244 = _1004 * _977;
                                        float _1246 = dot(cross(_1243, _1244), _1242);
                                        bool _1247 = _1246 < 9.9999999747524270787835121154785e-07;
                                        if (_951 && _1247)
                                        {
                                            _1476 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_936 && _1247) && (_1246 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1476 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1257 = dot(_1243, _1243);
                                        float _1258 = dot(_1244, _1244);
                                        float _1259 = dot(_1243, _1244);
                                        float _1261 = _1257 * _1258;
                                        float _1314;
                                        float _1315;
                                        float3 _1316;
                                        float3 _1317;
                                        if ((abs(_1259) / sqrt(_1261)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1274 = _1257 + _1258;
                                            float _1279 = 2.0 * sqrt(((-_1259) * _1259) + _1261);
                                            float _1282 = 0.5 * sqrt(_1274 - _1279);
                                            float _1285 = 0.5 * sqrt(_1274 + _1279);
                                            float _1286 = _1282 + _1285;
                                            float _1287 = _1282 - _1285;
                                            float _1288 = _1286 * _1286;
                                            float _1289 = _1287 * _1287;
                                            float3 _1308;
                                            float3 _1309;
                                            if (_1257 > _1258)
                                            {
                                                float3 _1301 = _1243 * _1259;
                                                _1308 = _1301 + (_1244 * (_1289 - _1257));
                                                _1309 = _1301 + (_1244 * (_1288 - _1257));
                                            }
                                            else
                                            {
                                                float3 _1294 = _1244 * _1259;
                                                _1308 = _1294 + (_1243 * (_1289 - _1258));
                                                _1309 = _1294 + (_1243 * (_1288 - _1258));
                                            }
                                            _1314 = 1.0 / _1289;
                                            _1315 = 1.0 / _1288;
                                            _1316 = fast::normalize(_1308);
                                            _1317 = fast::normalize(_1309);
                                        }
                                        else
                                        {
                                            float _1268 = 1.0 / _1257;
                                            float _1269 = 1.0 / _1258;
                                            _1314 = _1269;
                                            _1315 = _1268;
                                            _1316 = _1244 * sqrt(_1269);
                                            _1317 = _1243 * sqrt(_1268);
                                        }
                                        float3 _1318 = cross(_1317, _1316);
                                        float3 _1324;
                                        if (dot(_1242, _1318) < 0.0)
                                        {
                                            _1324 = _1318 * (-1.0);
                                        }
                                        else
                                        {
                                            _1324 = _1318;
                                        }
                                        float _1325 = dot(_1324, _1242);
                                        float _1327 = dot(_1317, _1242) / _1325;
                                        float _1329 = dot(_1316, _1242) / _1325;
                                        float _1330 = _1325 * _1325;
                                        float _1331 = _1315 * _1330;
                                        float _1332 = _1314 * _1330;
                                        float _1333 = _1331 * _1332;
                                        float _1335 = 1.0 + (_1327 * _1327);
                                        float _1336 = _1329 * _1329;
                                        float4 _1346 = float4(_1333, ((_1333 * (_1335 + _1336)) - _1331) - _1332, (1.0 - (_1331 * _1335)) - (_1332 * (1.0 + _1336)), 1.0);
                                        float2 _1348 = _1346.yz * float2(0.3333333432674407958984375);
                                        float _1350 = _1348.y;
                                        float _1351 = _1348.x;
                                        float _1352 = -_1350;
                                        float _1354 = (_1352 * _1350) + _1351;
                                        float _1355 = -_1351;
                                        float _1357 = (_1355 * _1350) + _1333;
                                        float _1360 = dot(float2(_1350, _1355), float4(_1346.x, _1348.x, _1348.y, _1346.w).xy);
                                        float _1370 = sqrt(dot(float2(4.0 * _1354, -_1357), float3(_1354, _1357, _1360).zy));
                                        float _1373 = precise::atan2(_1370, -((((-2.0) * _1350) * _1354) + _1357)) * 0.3333333432674407958984375;
                                        float _1376 = 2.0 * sqrt(-_1354);
                                        float _1378 = _1376 * cos(_1373);
                                        float _1381 = _1376 * cos(_1373 + 2.0943334102630615234375);
                                        float _1386 = (((_1378 + _1381) > (2.0 * _1350)) ? _1378 : _1381) - _1350;
                                        float _1387 = -_1333;
                                        float _1389 = 2.0 * _1351;
                                        float _1395 = precise::atan2(_1333 * _1370, -((_1387 * _1357) + (_1389 * _1360))) * 0.3333333432674407958984375;
                                        float _1398 = 2.0 * sqrt(-_1360);
                                        float _1400 = _1398 * cos(_1395);
                                        float _1403 = _1398 * cos(_1395 + 2.0943334102630615234375);
                                        float _1407 = (((_1400 + _1403) < _1389) ? _1400 : _1403) + _1351;
                                        float _1410 = ((-_1386) * _1407) - _1387;
                                        float _1418 = _1387 / _1407;
                                        float _1419 = ((_1351 * _1410) - (_1350 * (_1386 * _1387))) / ((_1352 * _1410) + (_1351 * _1407));
                                        float3 _1420 = float3(_1418, _1419, _1386);
                                        float3 _1435;
                                        if ((_1418 < _1419) && (_1418 < _1386))
                                        {
                                            _1435 = _1420.yxz;
                                        }
                                        else
                                        {
                                            float3 _1433;
                                            if ((_1386 < _1418) && (_1386 < _1419))
                                            {
                                                _1433 = _1420.xzy;
                                            }
                                            else
                                            {
                                                _1433 = _1420;
                                            }
                                            _1435 = _1433;
                                        }
                                        float _1450 = -_1435.y;
                                        float _1452 = sqrt(_1450 / _1435.z);
                                        float _1454 = sqrt(_1450 / _1435.x);
                                        float _1462 = (_1452 * _1454) * rsqrt((1.0 + (_1452 * _1452)) * (1.0 + (_1454 * _1454)));
                                        _1476 = float3(_1462 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1331 * _1327) / (_1331 - _1435.y), (_1332 * _1329) / (_1332 - _1435.y), 1.0) * transpose(float3x3(_1317, _1316, _1324))).z * 0.5) + 0.5, _1462) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1477 = _1239;
                                    _1478 = _1476;
                                }
                                else
                                {
                                    _1477 = float3(0.0);
                                    _1478 = float3(0.0);
                                }
                                _1789 = _1477;
                                _1790 = _1478;
                            }
                            _1799 = _1789;
                            _1800 = _1790 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_694].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _264), 0.0, 1.0)) * _970.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _970.y));
                            break;
                        } while(false);
                        _1801 = _1799;
                        _1802 = _1800;
                    }
                    else
                    {
                        float3 _863 = fast::normalize(_293 + _718);
                        float3 _866 = float3(_857);
                        float3 _867 = float3(fast::clamp(dot(_293, _863), 0.0, 1.0));
                        float3 _871 = _312 + (((_867 * 2.0) * _867) * _298);
                        float _872 = _871.x;
                        float3 _873 = float3(1.0) - _866;
                        float _874 = _873.x;
                        float3 _885;
                        _885.x = (_866 * ((mix(1.0, _872, (((_874 * _874) * _874) * _874) * _874) * mix(1.0, _872, _330)) * _311)).x;
                        float _887 = fast::clamp(dot(_264, _863), 0.0, 1.0);
                        float _891 = (((_887 * _339) - _887) * _887) + 1.0;
                        _1801 = _885;
                        _1802 = (mix(PER_MATERIAL.MatSpecColor.xyz, _368, float3(powr(1.0 - fast::clamp(dot(_718, _863), 0.0, 1.0), 5.0))) * ((_339 / (_891 * _891)) * (0.5 / ((_857 * _353) + (_305 * sqrt(((((-_857) * _339) + _857) * _857) + _339)))))) * _857;
                    }
                    _1808 = _627 + (_1802 * _850);
                    _1809 = _629 + (_850 * _1801.x);
                }
                else
                {
                    _1808 = _627;
                    _1809 = _629;
                }
                _628 = _1808;
                _630 = _1809;
            }
            else
            {
                _628 = _627;
                _630 = _629;
            }
            _625 = _624;
            _632 = _631;
            int _1812;
            uint _1814;
            uint _1815;
            int _1811 = _633;
            for (;;)
            {
                if (_632 < 8u)
                {
                    _1812 = int(spvFindLSB(_625 & uint((_1811 < 31) ? (~((1 << ((_1811 + 1) & 31)) - 1)) : 0)));
                    if (_1812 >= 0)
                    {
                        _634 = _1812;
                        break;
                    }
                    _1815 = _632 + 1u;
                    _1814 = Fwd_TileLightMask.read(uint((_1815 + _395))).x;
                    _1811 = _1812;
                    _625 = _1814;
                    _632 = _1815;
                    continue;
                }
                else
                {
                    _634 = _1811;
                    break;
                }
            }
            _624 = _625;
            _627 = _628;
            _629 = _630;
            _631 = _632;
            _633 = _634;
            continue;
        }
        float3 _645 = ((_629 * (((PER_MATERIAL.MatDifColor.xyz * _255.xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _627) + _213;
        float4 _646 = float4(_645.x, _645.y, _645.z, float4(0.0).w);
        _646.w = 1.0;
        float _686 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1839;
        if (abs(_686) > 0.00999999977648258209228515625)
        {
            _1839 = (exp(_686 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _686;
        }
        else
        {
            _1839 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1840 = length(in.in_var_TEXCOORD3.xyz);
        float _1850 = fast::clamp((_1840 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1860 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1839 * (_1840 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1850 * (2.0 - _1850)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1864 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_171, _171, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1889 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1864 * (2.0 - _1864)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1840 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_396, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1860).xyz, _646.xyz, float3(fast::clamp(_1860, 0.0, 1.0)));
        _1891 = float4(_1889.x, _1889.y, _1889.z, _646.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1891;
    return out;
}

