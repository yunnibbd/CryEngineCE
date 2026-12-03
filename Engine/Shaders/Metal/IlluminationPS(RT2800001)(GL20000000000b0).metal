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
    char _m6_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m7_pad[32];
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

constant float3 _175 = {};
constant float3 _176 = {};
constant float _177 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> LTCTex_2 [[texture(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(3)]], texture2d<float> specularTex [[texture(4)]], texture2d<float> normalsTex [[texture(5)]], texture2d<float> detailTex [[texture(6)]], texture2d<float> Bump2Tex [[texture(7)]], texture2d<float> smoothnessTex [[texture(8)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(9)]], texture2d<float> BlendTex [[texture(10)]], texture2d<float> LTCTex_1 [[texture(11)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(12)]], texture2d_array<float> Fwd_SpotTexArray [[texture(13)]], texture2d<float> smoothness2Tex [[texture(14)]], texture2d<float> Fwd_RandomRotations [[texture(15)]], texture2d<float> diffuseTex [[texture(16)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(17)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1982;
    do
    {
        float3 _192 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _194 = dot(_192, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _218;
        if (_194)
        {
            float4 _203 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _204 = _203.xyz;
            _218 = _192 * precise::max((_204 * powr(precise::max(dot(_204, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _203.w, float3(0.0)).xyz;
        }
        else
        {
            _218 = _192;
        }
        if (_194 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1982 = float4(_218.x, _218.y, _218.z, float4(0.0).w);
            break;
        }
        float4 _237 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _238 = float3(_237.y, _237.x, _175.z);
        float2 _239 = _237.yx;
        _238.z = sqrt(fast::clamp(1.0 + dot(_239, -_239), 0.0, 1.0));
        float4 _252 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float4 _260 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _268 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _283 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
        float _289 = fast::clamp(powr((in.in_var_COLOR0.w * _283.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
        float2 _293 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float4 _296 = Diffuse2Tex.sample(ssMaterialAnisoHigh, _293);
        float3 _301 = float3(_289);
        float3 _302 = mix(PER_MATERIAL.MatDifColor.xyz * _260.xyz, float3(_296.xyz), _301);
        float4 _306 = smoothness2Tex.sample(ssMaterialTrilinear, _293);
        float _308 = mix(PER_MATERIAL.MatSpecColor.w * _252.x, _306.x, _289);
        float3 _312 = mix(PER_MATERIAL.MatSpecColor.xyz * _268.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _301);
        float4 _316 = Bump2Tex.sample(ssMaterialAnisoHigh, _293);
        float3 _317 = float3(_316.y, _316.x, _175.z);
        float2 _318 = _316.yx;
        _317.z = sqrt(fast::clamp(1.0 + dot(_318, -_318), 0.0, 1.0));
        float3 _325 = mix(_238, _317, _301);
        float4 _340 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _345 = ((_340.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _348 = _325.xy + _345.xy;
        float _352 = _308 + (_308 * _345.w);
        float3 _358 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_348.x, _348.y, _325.z));
        float2 _363 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _368 = _363 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _371 = int(_368.x);
        int _372 = int(_368.y);
        int3 _374 = int4(_371, _372, 0, 0).xyz;
        float3 _385 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_374.xy), uint(_374.z), 0).x);
        float3 _387 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _389 = fast::clamp(dot(_358, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _391 = 1.0 - precise::min(_352, 1.0);
        float _392 = _391 * _391;
        float3 _394 = fast::normalize(_387 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _398 = abs(dot(_358, _387));
        float _399 = _398 + 9.9999997473787516355514526367188e-06;
        float3 _400 = float3(_389);
        float3 _402 = float3(fast::clamp(dot(_387, _394), 0.0, 1.0));
        float _405 = mix(1.0, 0.662251651287078857421875, _392);
        float3 _406 = float3(0.5 * _392);
        float3 _410 = _406 + (((_402 * 2.0) * _402) * _392);
        float _411 = _410.x;
        float3 _412 = float3(1.0) - _400;
        float _413 = _412.x;
        float3 _419 = float3(1.0) - precise::max(float3(_399), float3(0.100000001490116119384765625));
        float _420 = _419.x;
        float _424 = (((_420 * _420) * _420) * _420) * _420;
        float _430 = 1.0 - _352;
        float _431 = _430 * _430;
        float _432 = precise::max(_431, 0.001000000047497451305389404296875);
        float _433 = _432 * _432;
        float _435 = fast::clamp(dot(_358, _394), 0.0, 1.0);
        float _439 = (((_435 * _433) - _435) * _435) + 1.0;
        float _447 = sqrt((((((-9.9999997473787516355514526367188e-06) - _398) * _433) + _399) * _399) + _433);
        float3 _462 = float3(fast::clamp(dot(_312, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _476 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _478 = _476.x;
        uint _489 = ((uint(_363.y * float(_476.y)) * _478) + uint(_363.x * float(_478))) * 8u;
        float3 _490 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _491 = -_490;
        float _493 = 6.0 - (_352 * 6.0);
        float _495 = fast::clamp(dot(_491, _358), 0.0, 1.0);
        float4 _499 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_495, _352), level(0.0));
        float3 _502 = mix(_499.xxx, _499.yyy, _312);
        float4 _505 = Fwd_RandomRotations.read(uint2(uint2(_368)), 0u);
        float _506 = _505.w;
        float _508 = fast::clamp(1.0 - _506, 0.0, 1.0);
        float _511 = fast::clamp(1.0 - (_506 * 1.5), 0.0, 1.0);
        float _512 = _508 * _508;
        float _514 = precise::max(_511 * _511, 0.300000011920928955078125);
        float _519 = fast::clamp((powr(_495 + _514, _352) - 1.0) + _514, 0.0, 1.0);
        float3 _523;
        float3 _526;
        _523 = ((mix(_312, _462, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _394), 0.0, 1.0), 5.0))) * ((_433 / (_439 * _439)) * (0.5 / ((_389 * _447) + (_399 * sqrt(((((-_389) * _433) + _389) * _389) + _433)))))) * _389) * _385;
        _526 = _385 * (_400 * ((mix(1.0, _411, (((_413 * _413) * _413) * _413) * _413) * mix(1.0, _411, _424)) * _405)).x;
        float3 _524;
        float3 _527;
        float _529;
        int _531;
        uint _533;
        uint _535;
        int _538;
        float _528 = 0.0;
        int _530 = -1;
        uint _532 = Fwd_TileLightMask._m0[_489];
        uint _534 = 0u;
        for (;;)
        {
            _538 = _530;
            _533 = _532;
            _535 = _534;
            int _539;
            uint _541;
            uint _542;
            for (;;)
            {
                if (_535 < 8u)
                {
                    _539 = int(spvFindLSB(_533 & uint((_538 < 31) ? (~((1 << ((_538 + 1) & 31)) - 1)) : 0)));
                    if (_539 >= 0)
                    {
                        _531 = _539;
                        break;
                    }
                    _542 = _535 + 1u;
                    _541 = Fwd_TileLightMask._m0[_542 + _489];
                    _538 = _539;
                    _533 = _541;
                    _535 = _542;
                    continue;
                }
                else
                {
                    _531 = _538;
                    break;
                }
            }
            uint _563 = uint(_531) + (_535 * 32u);
            int _566 = int(Fwd_TiledLightsShadeInfo._m0[_563].lightType);
            if ((_531 < 0) || (_566 > 4))
            {
                break;
            }
            if (((_566 == 1) && (_528 < 1.0)) && true)
            {
                float3 _589 = Fwd_TiledLightsShadeInfo._m0[_563].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _593 = dot(Fwd_TiledLightsShadeInfo._m0[_563].projectorMatrix[0u].xyz, _589);
                float _597 = dot(Fwd_TiledLightsShadeInfo._m0[_563].projectorMatrix[1u].xyz, _589);
                float _601 = dot(Fwd_TiledLightsShadeInfo._m0[_563].projectorMatrix[2u].xyz, _589);
                float3 _602 = float3(_593, _597, _601);
                float3 _713;
                float3 _714;
                float _715;
                if (((abs(_593) < 1.0) && (abs(_597) < 1.0)) && (abs(_601) < 1.0))
                {
                    float3 _613 = _602 * _602;
                    float3 _614 = _613.yzx;
                    float3 _615 = _613.zxy;
                    float3 _628 = (_602 * sqrt((float3(1.0) - ((_614 + _615) * 0.5)) + ((_614 * _615) * 0.3333333432674407958984375))) * 1.0;
                    float _634 = fast::clamp(fast::clamp(1.0 + dot(_628, -_628), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_563].attenuationParams)[1], 0.0, 1.0);
                    float _650 = (1.0 - _528) * (((_634 * _634) * (3.0 - (2.0 * _634))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_563].attenuationParams)[0]);
                    float _652 = float(Fwd_TiledLightsShadeInfo._m0[_563].resIndex & 65535u);
                    float4 _656 = float4(_358, _652);
                    float3 _666 = Fwd_TiledLightsShadeInfo._m0[_563].color.xyz * _650;
                    float3 _677 = fast::normalize(reflect(_490, _358));
                    float3 _683 = select((_589 + Fwd_TiledLightsShadeInfo._m0[_563].shadowMatrix[0u].xyz) / _677, (_589 + Fwd_TiledLightsShadeInfo._m0[_563].shadowMatrix[1u].xyz) / _677, _677 > float3(0.0));
                    float4 _696 = float4((-_589) + (_677 * precise::min(precise::min(_683.x, _683.y), _683.z)), _652);
                    float4 _700 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _696.xyz, uint(rint(_696.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_563].resIndex >> 24u) & 255u), _493)));
                    _713 = _523 + ((((float3(_700.xyz) * _502).xyz * _666) * _519) * Fwd_TiledLightsShadeInfo._m0[_563].color.w);
                    _714 = _526 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _656.xyz, uint(rint(_656.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_563].resIndex >> 16u) & 255u))).xyz).xyz * _666) * _512);
                    _715 = _528 + _650;
                }
                else
                {
                    _713 = _523;
                    _714 = _526;
                    _715 = _528;
                }
                _524 = _713;
                _527 = _714;
                _529 = _715;
            }
            else
            {
                _524 = _523;
                _527 = _526;
                _529 = _528;
            }
            _523 = _524;
            _526 = _527;
            _528 = _529;
            _530 = _531;
            _532 = _533;
            _534 = _535;
            continue;
        }
        float3 _719;
        float3 _721;
        _719 = _523;
        _721 = _526;
        uint _717;
        float3 _720;
        float3 _722;
        uint _724;
        int _726;
        uint _716 = _533;
        uint _723 = _535;
        int _725 = _531;
        for (;;)
        {
            if (_725 < 0)
            {
                break;
            }
            uint _786 = uint(_725) + (_723 * 32u);
            int _789 = int(Fwd_TiledLightsShadeInfo._m0[_786].lightType);
            float3 _800 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _801 = Fwd_TiledLightsShadeInfo._m0[_786].posRad.xyz - _800;
            float _804 = length(_801);
            if ((true && (_789 > 4)) && (_804 < Fwd_TiledLightsShadeInfo._m0[_786].posRad.w))
            {
                float3 _810 = fast::normalize(_801);
                float _819 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_786].posRad.w - _804) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_786].posRad.w), 0.0, 1.0);
                float _823 = 1.0 + (precise::max(_804 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_786].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_786].attenuationParams)[0]);
                float _826 = (_819 * _819) / (_823 * _823);
                float3 _827 = Fwd_TiledLightsShadeInfo._m0[_786].color.xyz * _826;
                float3 _924;
                bool _925;
                bool _926;
                if (_789 == 6)
                {
                    float3 _921;
                    bool _922;
                    bool _923;
                    if (_826 > 0.0)
                    {
                        float4 _885 = float4(_800, 1.0) * Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix;
                        float _886 = _885.w;
                        float2 _889 = _885.xy / float2(_886);
                        float _891 = _889.x;
                        float _892 = _889.y;
                        bool _898 = ((_886 < 0.0) || (precise::min(_891, _892) < 0.0)) || (precise::max(_891, _892) > 1.0);
                        float3 _915;
                        if (_898)
                        {
                            _915 = _827;
                        }
                        else
                        {
                            float3 _909 = float3(_891, _892, float(Fwd_TiledLightsShadeInfo._m0[_786].resIndex & 65535u));
                            _915 = _827 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _909.xy, uint(rint(_909.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_786].resIndex >> 16u) & 255u))).xxx;
                        }
                        _921 = _915;
                        _922 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_786].shadowParams)[0] > 0.0) ? true : false;
                        _923 = _898 ? true : false;
                    }
                    else
                    {
                        _921 = _827;
                        _922 = false;
                        _923 = false;
                    }
                    _924 = _921;
                    _925 = _922;
                    _926 = _923;
                }
                else
                {
                    bool _832 = _789 == 7;
                    bool _874;
                    if (_832)
                    {
                        float3 _835 = abs(_801);
                        float _836 = _835.x;
                        float _837 = _835.y;
                        float _839 = _835.z;
                        _874 = Fwd_TiledLightsShadeInfo._m0[_786].resIndex != uint((((int(_836 > _837) * int(_836 > _839)) * int(_801.x == _836)) + ((int(_836 <= _837) * int(_837 > _839)) * (2 + int(_801.y == _837)))) + ((int(_836 <= _839) * int(_837 <= _839)) * (4 + int(_801.z == _839))));
                    }
                    else
                    {
                        _874 = false;
                    }
                    _924 = _827;
                    _925 = _832 ? true : false;
                    _926 = _874;
                }
                float3 _1900;
                float3 _1901;
                if (!_926)
                {
                    float _941;
                    if (_925)
                    {
                        uint3 _936 = uint3(int3(_371, _372, int(Fwd_TiledLightsShadeInfo._m0[_786].shadowMaskIndex)));
                        _941 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_936.xy), uint(_936.z), 0u)).x;
                    }
                    else
                    {
                        _941 = 1.0;
                    }
                    float3 _942 = _924 * _941;
                    float _949 = fast::clamp(dot(_358, _810), 0.0, 1.0);
                    float3 _1893;
                    float3 _1894;
                    if (_789 == 8)
                    {
                        float _1005 = float(Fwd_TiledLightsShadeInfo._m0[_786].resIndex & 65535u);
                        float3 _1891;
                        float3 _1892;
                        do
                        {
                            float3 _1012 = float3(Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[0].z);
                            float3 _1016 = float3(Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[1].z);
                            float3 _1020 = float3(Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[2].z);
                            float3 _1024 = float3(Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[3].z);
                            uint _1026 = uint(Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[0].w);
                            bool _1028 = Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[1].w != 0.0;
                            bool _1030 = Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[2].w != 0.0;
                            float3 _1040 = _1012 - in.in_var_TEXCOORD3.xyz;
                            bool _1042 = dot(_1040, cross(_1016 - _1012, _1024 - _1012)) < 0.0;
                            bool _1043 = !_1028;
                            if (_1042 && _1043)
                            {
                                _1891 = float3(0.0);
                                _1892 = float3(0.0);
                                break;
                            }
                            float _1049 = fast::clamp(dot(_358, _491), 0.0, 1.0);
                            float2 _1054 = (float2(precise::max(_431, 0.0199999995529651641845703125), sqrt(1.0 - _1049)) * 0.984375) + float2(0.0078125);
                            float4 _1058 = LTCTex_1.sample(SampStateTrilinearClamp, _1054, level(0.0));
                            float4 _1062 = LTCTex_2.sample(SampStateTrilinearClamp, _1054, level(0.0));
                            float3x3 _1069 = float3x3(float3(_1058.x, 0.0, _1058.z), float3(0.0, 1.0, 0.0), float3(_1058.y, 0.0, _1058.w));
                            float3 _1072 = fast::normalize(_491 - (_358 * _1049));
                            float3 _1073 = cross(_358, _1072);
                            float3 _1881;
                            float3 _1882;
                            if (_1026 == 1u)
                            {
                                float3x3 _1571 = float3x3(_1072, _1073, _358);
                                float3x3 _1572 = _1571 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1573 = _1040 * _1572;
                                float3 _1574 = _1016 - in.in_var_TEXCOORD3.xyz;
                                float3 _1575 = _1574 * _1572;
                                float3 _1576 = _1020 - in.in_var_TEXCOORD3.xyz;
                                float3 _1578 = _1024 - in.in_var_TEXCOORD3.xyz;
                                float3 _1579 = _1578 * _1572;
                                float3 _1622;
                                if (_1030)
                                {
                                    float3 _1582 = _1575 - _1573;
                                    float3 _1583 = _1579 - _1573;
                                    float3 _1584 = cross(_1582, _1583);
                                    float _1585 = dot(_1584, _1584);
                                    float _1586 = dot(_1584, _1573);
                                    float3 _1590 = ((_1584 * _1586) / float3(_1585)) - _1573;
                                    float _1591 = dot(_1582, _1583);
                                    float _1593 = 1.0 / dot(_1582, _1582);
                                    float3 _1596 = _1583 - ((_1582 * _1591) * _1593);
                                    float _1599 = dot(_1596, _1590) / dot(_1596, _1596);
                                    float3 _1614 = float3(float2(0.125) + (float2((dot(_1582, _1590) * _1593) - ((_1591 * _1593) * _1599), _1599) * 0.75), _1005);
                                    _1622 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1614.xy, uint(rint(_1614.z)), level(log(2048.0 * (abs(_1586) / powr(_1585, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1622 = float3(1.0);
                                }
                                float3 _1623 = fast::normalize(_1573);
                                float3 _1624 = fast::normalize(_1575);
                                float3 _1625 = fast::normalize(_1576 * _1572);
                                float3 _1626 = fast::normalize(_1579);
                                float _1627 = dot(_1623, _1624);
                                float _1628 = abs(_1627);
                                float _1636 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1628)) * _1628)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1628) * _1628));
                                float _1647 = dot(_1624, _1625);
                                float _1648 = abs(_1647);
                                float _1656 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1648)) * _1648)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1648) * _1648));
                                float _1668 = dot(_1625, _1626);
                                float _1669 = abs(_1668);
                                float _1677 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1669)) * _1669)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1669) * _1669));
                                float _1689 = dot(_1626, _1623);
                                float _1690 = abs(_1689);
                                float _1698 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1690)) * _1690)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1690) * _1690));
                                float3 _1709 = (((cross(_1623, _1624) * ((_1627 > 0.0) ? _1636 : ((0.5 * rsqrt(precise::max(1.0 - (_1627 * _1627), 1.0000000116860974230803549289703e-07))) - _1636))) + (cross(_1624, _1625) * ((_1647 > 0.0) ? _1656 : ((0.5 * rsqrt(precise::max(1.0 - (_1647 * _1647), 1.0000000116860974230803549289703e-07))) - _1656)))) + (cross(_1625, _1626) * ((_1668 > 0.0) ? _1677 : ((0.5 * rsqrt(precise::max(1.0 - (_1668 * _1668), 1.0000000116860974230803549289703e-07))) - _1677)))) + (cross(_1626, _1623) * ((_1689 > 0.0) ? _1698 : ((0.5 * rsqrt(precise::max(1.0 - (_1689 * _1689), 1.0000000116860974230803549289703e-07))) - _1698)));
                                float _1710 = length(_1709);
                                float _1711 = _1709.z;
                                float3x3 _1728 = _1571 * _1069;
                                float3 _1729 = _1040 * _1728;
                                float3 _1730 = _1574 * _1728;
                                float3 _1732 = _1578 * _1728;
                                float3 _1775;
                                if (_1030)
                                {
                                    float3 _1735 = _1730 - _1729;
                                    float3 _1736 = _1732 - _1729;
                                    float3 _1737 = cross(_1735, _1736);
                                    float _1738 = dot(_1737, _1737);
                                    float _1739 = dot(_1737, _1729);
                                    float3 _1743 = ((_1737 * _1739) / float3(_1738)) - _1729;
                                    float _1744 = dot(_1735, _1736);
                                    float _1746 = 1.0 / dot(_1735, _1735);
                                    float3 _1749 = _1736 - ((_1735 * _1744) * _1746);
                                    float _1752 = dot(_1749, _1743) / dot(_1749, _1749);
                                    float3 _1767 = float3(float2(0.125) + (float2((dot(_1735, _1743) * _1746) - ((_1744 * _1746) * _1752), _1752) * 0.75), _1005);
                                    _1775 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1767.xy, uint(rint(_1767.z)), level(log(2048.0 * (abs(_1739) / powr(_1738, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1775 = float3(1.0);
                                }
                                float3 _1776 = fast::normalize(_1729);
                                float3 _1777 = fast::normalize(_1730);
                                float3 _1778 = fast::normalize(_1576 * _1728);
                                float3 _1779 = fast::normalize(_1732);
                                float _1780 = dot(_1776, _1777);
                                float _1781 = abs(_1780);
                                float _1789 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1781)) * _1781)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1781) * _1781));
                                float _1800 = dot(_1777, _1778);
                                float _1801 = abs(_1800);
                                float _1809 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1801)) * _1801)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1801) * _1801));
                                float _1821 = dot(_1778, _1779);
                                float _1822 = abs(_1821);
                                float _1830 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1822)) * _1822)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1822) * _1822));
                                float _1842 = dot(_1779, _1776);
                                float _1843 = abs(_1842);
                                float _1851 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1843)) * _1843)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1843) * _1843));
                                float3 _1862 = (((cross(_1776, _1777) * ((_1780 > 0.0) ? _1789 : ((0.5 * rsqrt(precise::max(1.0 - (_1780 * _1780), 1.0000000116860974230803549289703e-07))) - _1789))) + (cross(_1777, _1778) * ((_1800 > 0.0) ? _1809 : ((0.5 * rsqrt(precise::max(1.0 - (_1800 * _1800), 1.0000000116860974230803549289703e-07))) - _1809)))) + (cross(_1778, _1779) * ((_1821 > 0.0) ? _1830 : ((0.5 * rsqrt(precise::max(1.0 - (_1821 * _1821), 1.0000000116860974230803549289703e-07))) - _1830)))) + (cross(_1779, _1776) * ((_1842 > 0.0) ? _1851 : ((0.5 * rsqrt(precise::max(1.0 - (_1842 * _1842), 1.0000000116860974230803549289703e-07))) - _1851)));
                                float _1863 = length(_1862);
                                float _1864 = _1862.z;
                                _1881 = float3(_1710 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1042 ? (-_1711) : _1711) / _1710) * 0.5) + 0.5, _1710) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1622;
                                _1882 = float3(_1863 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1042 ? (-_1864) : _1864) / _1863) * 0.5) + 0.5, _1863) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1775;
                            }
                            else
                            {
                                float3 _1569;
                                float3 _1570;
                                if (_1026 == 2u)
                                {
                                    float3 _1092;
                                    float3 _1094;
                                    float3 _1096;
                                    float3 _1331;
                                    do
                                    {
                                        float3x3 _1085 = float3x3(_1072, _1073, _358);
                                        float3 _1086 = _1040 * _1085;
                                        float3 _1088 = (_1016 - in.in_var_TEXCOORD3.xyz) * _1085;
                                        float3 _1090 = (_1020 - in.in_var_TEXCOORD3.xyz) * _1085;
                                        _1092 = (_1086 + _1090) * 0.5;
                                        _1094 = (_1088 - _1090) * 0.5;
                                        _1096 = (_1088 - _1086) * 0.5;
                                        float3 _1097 = _1092 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1098 = _1094 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1099 = _1096 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1101 = dot(cross(_1098, _1099), _1097);
                                        bool _1102 = _1101 < 9.9999999747524270787835121154785e-07;
                                        if (_1043 && _1102)
                                        {
                                            _1331 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_1028 && _1102) && (_1101 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1331 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1112 = dot(_1098, _1098);
                                        float _1113 = dot(_1099, _1099);
                                        float _1114 = dot(_1098, _1099);
                                        float _1116 = _1112 * _1113;
                                        float _1169;
                                        float _1170;
                                        float3 _1171;
                                        float3 _1172;
                                        if ((abs(_1114) / sqrt(_1116)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1129 = _1112 + _1113;
                                            float _1134 = 2.0 * sqrt(((-_1114) * _1114) + _1116);
                                            float _1137 = 0.5 * sqrt(_1129 - _1134);
                                            float _1140 = 0.5 * sqrt(_1129 + _1134);
                                            float _1141 = _1137 + _1140;
                                            float _1142 = _1137 - _1140;
                                            float _1143 = _1141 * _1141;
                                            float _1144 = _1142 * _1142;
                                            float3 _1163;
                                            float3 _1164;
                                            if (_1112 > _1113)
                                            {
                                                float3 _1156 = _1098 * _1114;
                                                _1163 = _1156 + (_1099 * (_1144 - _1112));
                                                _1164 = _1156 + (_1099 * (_1143 - _1112));
                                            }
                                            else
                                            {
                                                float3 _1149 = _1099 * _1114;
                                                _1163 = _1149 + (_1098 * (_1144 - _1113));
                                                _1164 = _1149 + (_1098 * (_1143 - _1113));
                                            }
                                            _1169 = 1.0 / _1144;
                                            _1170 = 1.0 / _1143;
                                            _1171 = fast::normalize(_1163);
                                            _1172 = fast::normalize(_1164);
                                        }
                                        else
                                        {
                                            float _1123 = 1.0 / _1112;
                                            float _1124 = 1.0 / _1113;
                                            _1169 = _1124;
                                            _1170 = _1123;
                                            _1171 = _1099 * sqrt(_1124);
                                            _1172 = _1098 * sqrt(_1123);
                                        }
                                        float3 _1173 = cross(_1172, _1171);
                                        float3 _1179;
                                        if (dot(_1097, _1173) < 0.0)
                                        {
                                            _1179 = _1173 * (-1.0);
                                        }
                                        else
                                        {
                                            _1179 = _1173;
                                        }
                                        float _1180 = dot(_1179, _1097);
                                        float _1182 = dot(_1172, _1097) / _1180;
                                        float _1184 = dot(_1171, _1097) / _1180;
                                        float _1185 = _1180 * _1180;
                                        float _1186 = _1170 * _1185;
                                        float _1187 = _1169 * _1185;
                                        float _1188 = _1186 * _1187;
                                        float _1190 = 1.0 + (_1182 * _1182);
                                        float _1191 = _1184 * _1184;
                                        float4 _1201 = float4(_1188, ((_1188 * (_1190 + _1191)) - _1186) - _1187, (1.0 - (_1186 * _1190)) - (_1187 * (1.0 + _1191)), 1.0);
                                        float2 _1203 = _1201.yz * float2(0.3333333432674407958984375);
                                        float _1205 = _1203.y;
                                        float _1206 = _1203.x;
                                        float _1207 = -_1205;
                                        float _1209 = (_1207 * _1205) + _1206;
                                        float _1210 = -_1206;
                                        float _1212 = (_1210 * _1205) + _1188;
                                        float _1215 = dot(float2(_1205, _1210), float4(_1201.x, _1203.x, _1203.y, _1201.w).xy);
                                        float _1225 = sqrt(dot(float2(4.0 * _1209, -_1212), float3(_1209, _1212, _1215).zy));
                                        float _1228 = precise::atan2(_1225, -((((-2.0) * _1205) * _1209) + _1212)) * 0.3333333432674407958984375;
                                        float _1231 = 2.0 * sqrt(-_1209);
                                        float _1233 = _1231 * cos(_1228);
                                        float _1236 = _1231 * cos(_1228 + 2.0943334102630615234375);
                                        float _1241 = (((_1233 + _1236) > (2.0 * _1205)) ? _1233 : _1236) - _1205;
                                        float _1242 = -_1188;
                                        float _1244 = 2.0 * _1206;
                                        float _1250 = precise::atan2(_1188 * _1225, -((_1242 * _1212) + (_1244 * _1215))) * 0.3333333432674407958984375;
                                        float _1253 = 2.0 * sqrt(-_1215);
                                        float _1255 = _1253 * cos(_1250);
                                        float _1258 = _1253 * cos(_1250 + 2.0943334102630615234375);
                                        float _1262 = (((_1255 + _1258) < _1244) ? _1255 : _1258) + _1206;
                                        float _1265 = ((-_1241) * _1262) - _1242;
                                        float _1273 = _1242 / _1262;
                                        float _1274 = ((_1206 * _1265) - (_1205 * (_1241 * _1242))) / ((_1207 * _1265) + (_1206 * _1262));
                                        float3 _1275 = float3(_1273, _1274, _1241);
                                        float3 _1290;
                                        if ((_1273 < _1274) && (_1273 < _1241))
                                        {
                                            _1290 = _1275.yxz;
                                        }
                                        else
                                        {
                                            float3 _1288;
                                            if ((_1241 < _1273) && (_1241 < _1274))
                                            {
                                                _1288 = _1275.xzy;
                                            }
                                            else
                                            {
                                                _1288 = _1275;
                                            }
                                            _1290 = _1288;
                                        }
                                        float _1305 = -_1290.y;
                                        float _1307 = sqrt(_1305 / _1290.z);
                                        float _1309 = sqrt(_1305 / _1290.x);
                                        float _1317 = (_1307 * _1309) * rsqrt((1.0 + (_1307 * _1307)) * (1.0 + (_1309 * _1309)));
                                        _1331 = float3(_1317 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1186 * _1182) / (_1186 - _1290.y), (_1187 * _1184) / (_1187 - _1290.y), 1.0) * transpose(float3x3(_1172, _1171, _1179))).z * 0.5) + 0.5, _1317) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1568;
                                    do
                                    {
                                        float3 _1334 = _1092 * _1069;
                                        float3 _1335 = _1094 * _1069;
                                        float3 _1336 = _1096 * _1069;
                                        float _1338 = dot(cross(_1335, _1336), _1334);
                                        bool _1339 = _1338 < 9.9999999747524270787835121154785e-07;
                                        if (_1043 && _1339)
                                        {
                                            _1568 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_1028 && _1339) && (_1338 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1568 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1349 = dot(_1335, _1335);
                                        float _1350 = dot(_1336, _1336);
                                        float _1351 = dot(_1335, _1336);
                                        float _1353 = _1349 * _1350;
                                        float _1406;
                                        float _1407;
                                        float3 _1408;
                                        float3 _1409;
                                        if ((abs(_1351) / sqrt(_1353)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1366 = _1349 + _1350;
                                            float _1371 = 2.0 * sqrt(((-_1351) * _1351) + _1353);
                                            float _1374 = 0.5 * sqrt(_1366 - _1371);
                                            float _1377 = 0.5 * sqrt(_1366 + _1371);
                                            float _1378 = _1374 + _1377;
                                            float _1379 = _1374 - _1377;
                                            float _1380 = _1378 * _1378;
                                            float _1381 = _1379 * _1379;
                                            float3 _1400;
                                            float3 _1401;
                                            if (_1349 > _1350)
                                            {
                                                float3 _1393 = _1335 * _1351;
                                                _1400 = _1393 + (_1336 * (_1381 - _1349));
                                                _1401 = _1393 + (_1336 * (_1380 - _1349));
                                            }
                                            else
                                            {
                                                float3 _1386 = _1336 * _1351;
                                                _1400 = _1386 + (_1335 * (_1381 - _1350));
                                                _1401 = _1386 + (_1335 * (_1380 - _1350));
                                            }
                                            _1406 = 1.0 / _1381;
                                            _1407 = 1.0 / _1380;
                                            _1408 = fast::normalize(_1400);
                                            _1409 = fast::normalize(_1401);
                                        }
                                        else
                                        {
                                            float _1360 = 1.0 / _1349;
                                            float _1361 = 1.0 / _1350;
                                            _1406 = _1361;
                                            _1407 = _1360;
                                            _1408 = _1336 * sqrt(_1361);
                                            _1409 = _1335 * sqrt(_1360);
                                        }
                                        float3 _1410 = cross(_1409, _1408);
                                        float3 _1416;
                                        if (dot(_1334, _1410) < 0.0)
                                        {
                                            _1416 = _1410 * (-1.0);
                                        }
                                        else
                                        {
                                            _1416 = _1410;
                                        }
                                        float _1417 = dot(_1416, _1334);
                                        float _1419 = dot(_1409, _1334) / _1417;
                                        float _1421 = dot(_1408, _1334) / _1417;
                                        float _1422 = _1417 * _1417;
                                        float _1423 = _1407 * _1422;
                                        float _1424 = _1406 * _1422;
                                        float _1425 = _1423 * _1424;
                                        float _1427 = 1.0 + (_1419 * _1419);
                                        float _1428 = _1421 * _1421;
                                        float4 _1438 = float4(_1425, ((_1425 * (_1427 + _1428)) - _1423) - _1424, (1.0 - (_1423 * _1427)) - (_1424 * (1.0 + _1428)), 1.0);
                                        float2 _1440 = _1438.yz * float2(0.3333333432674407958984375);
                                        float _1442 = _1440.y;
                                        float _1443 = _1440.x;
                                        float _1444 = -_1442;
                                        float _1446 = (_1444 * _1442) + _1443;
                                        float _1447 = -_1443;
                                        float _1449 = (_1447 * _1442) + _1425;
                                        float _1452 = dot(float2(_1442, _1447), float4(_1438.x, _1440.x, _1440.y, _1438.w).xy);
                                        float _1462 = sqrt(dot(float2(4.0 * _1446, -_1449), float3(_1446, _1449, _1452).zy));
                                        float _1465 = precise::atan2(_1462, -((((-2.0) * _1442) * _1446) + _1449)) * 0.3333333432674407958984375;
                                        float _1468 = 2.0 * sqrt(-_1446);
                                        float _1470 = _1468 * cos(_1465);
                                        float _1473 = _1468 * cos(_1465 + 2.0943334102630615234375);
                                        float _1478 = (((_1470 + _1473) > (2.0 * _1442)) ? _1470 : _1473) - _1442;
                                        float _1479 = -_1425;
                                        float _1481 = 2.0 * _1443;
                                        float _1487 = precise::atan2(_1425 * _1462, -((_1479 * _1449) + (_1481 * _1452))) * 0.3333333432674407958984375;
                                        float _1490 = 2.0 * sqrt(-_1452);
                                        float _1492 = _1490 * cos(_1487);
                                        float _1495 = _1490 * cos(_1487 + 2.0943334102630615234375);
                                        float _1499 = (((_1492 + _1495) < _1481) ? _1492 : _1495) + _1443;
                                        float _1502 = ((-_1478) * _1499) - _1479;
                                        float _1510 = _1479 / _1499;
                                        float _1511 = ((_1443 * _1502) - (_1442 * (_1478 * _1479))) / ((_1444 * _1502) + (_1443 * _1499));
                                        float3 _1512 = float3(_1510, _1511, _1478);
                                        float3 _1527;
                                        if ((_1510 < _1511) && (_1510 < _1478))
                                        {
                                            _1527 = _1512.yxz;
                                        }
                                        else
                                        {
                                            float3 _1525;
                                            if ((_1478 < _1510) && (_1478 < _1511))
                                            {
                                                _1525 = _1512.xzy;
                                            }
                                            else
                                            {
                                                _1525 = _1512;
                                            }
                                            _1527 = _1525;
                                        }
                                        float _1542 = -_1527.y;
                                        float _1544 = sqrt(_1542 / _1527.z);
                                        float _1546 = sqrt(_1542 / _1527.x);
                                        float _1554 = (_1544 * _1546) * rsqrt((1.0 + (_1544 * _1544)) * (1.0 + (_1546 * _1546)));
                                        _1568 = float3(_1554 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1423 * _1419) / (_1423 - _1527.y), (_1424 * _1421) / (_1424 - _1527.y), 1.0) * transpose(float3x3(_1409, _1408, _1416))).z * 0.5) + 0.5, _1554) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1569 = _1331;
                                    _1570 = _1568;
                                }
                                else
                                {
                                    _1569 = float3(0.0);
                                    _1570 = float3(0.0);
                                }
                                _1881 = _1569;
                                _1882 = _1570;
                            }
                            _1891 = _1881;
                            _1892 = _1882 * (((_312 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_786].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _358), 0.0, 1.0)) * _1062.x) + ((float3(1.0) - _312) * _1062.y));
                            break;
                        } while(false);
                        _1893 = _1891;
                        _1894 = _1892;
                    }
                    else
                    {
                        float3 _955 = fast::normalize(_387 + _810);
                        float3 _958 = float3(_949);
                        float3 _959 = float3(fast::clamp(dot(_387, _955), 0.0, 1.0));
                        float3 _963 = _406 + (((_959 * 2.0) * _959) * _392);
                        float _964 = _963.x;
                        float3 _965 = float3(1.0) - _958;
                        float _966 = _965.x;
                        float3 _977;
                        _977.x = (_958 * ((mix(1.0, _964, (((_966 * _966) * _966) * _966) * _966) * mix(1.0, _964, _424)) * _405)).x;
                        float _979 = fast::clamp(dot(_358, _955), 0.0, 1.0);
                        float _983 = (((_979 * _433) - _979) * _979) + 1.0;
                        _1893 = _977;
                        _1894 = (mix(_312, _462, float3(powr(1.0 - fast::clamp(dot(_810, _955), 0.0, 1.0), 5.0))) * ((_433 / (_983 * _983)) * (0.5 / ((_949 * _447) + (_399 * sqrt(((((-_949) * _433) + _949) * _949) + _433)))))) * _949;
                    }
                    _1900 = _719 + (_1894 * _942);
                    _1901 = _721 + (_942 * _1893.x);
                }
                else
                {
                    _1900 = _719;
                    _1901 = _721;
                }
                _720 = _1900;
                _722 = _1901;
            }
            else
            {
                _720 = _719;
                _722 = _721;
            }
            _717 = _716;
            _724 = _723;
            int _1904;
            uint _1906;
            uint _1907;
            int _1903 = _725;
            for (;;)
            {
                if (_724 < 8u)
                {
                    _1904 = int(spvFindLSB(_717 & uint((_1903 < 31) ? (~((1 << ((_1903 + 1) & 31)) - 1)) : 0)));
                    if (_1904 >= 0)
                    {
                        _726 = _1904;
                        break;
                    }
                    _1907 = _724 + 1u;
                    _1906 = Fwd_TileLightMask._m0[_1907 + _489];
                    _1903 = _1904;
                    _717 = _1906;
                    _724 = _1907;
                    continue;
                }
                else
                {
                    _726 = _1903;
                    break;
                }
            }
            _716 = _717;
            _719 = _720;
            _721 = _722;
            _723 = _724;
            _725 = _726;
            continue;
        }
        float3 _737 = ((_721 * ((_302 + (_302 * _345.z)) * fast::clamp(1.0 - dot(_312, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _719) + _218;
        float4 _738 = float4(_737.x, _737.y, _737.z, float4(0.0).w);
        _738.w = 1.0;
        float _778 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1930;
        if (abs(_778) > 0.00999999977648258209228515625)
        {
            _1930 = (exp(_778 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _778;
        }
        else
        {
            _1930 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1931 = length(in.in_var_TEXCOORD3.xyz);
        float _1941 = fast::clamp((_1931 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1951 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1930 * (_1931 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1941 * (2.0 - _1941)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1955 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_177, _177, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1980 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1955 * (2.0 - _1955)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1931 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_490, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1951).xyz, _738.xyz, float3(fast::clamp(_1951, 0.0, 1.0)));
        _1982 = float4(_1980.x, _1980.y, _1980.z, _738.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1982;
    return out;
}

