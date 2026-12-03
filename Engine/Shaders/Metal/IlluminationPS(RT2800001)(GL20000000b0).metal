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

constant float3 _174 = {};
constant float3 _175 = {};
constant float _176 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> LTCTex_2 [[texture(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> detailTex [[texture(5)]], texture2d<float> Bump2Tex [[texture(6)]], texture2d<float> smoothnessTex [[texture(7)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(8)]], texture2d<float> BlendTex [[texture(9)]], texture2d<float> LTCTex_1 [[texture(10)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(11)]], texture2d_array<float> Fwd_SpotTexArray [[texture(12)]], texture2d<float> smoothness2Tex [[texture(13)]], texture2d<float> Fwd_RandomRotations [[texture(14)]], texture2d<float> diffuseTex [[texture(15)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(16)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1978;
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
            _1978 = float4(_218.x, _218.y, _218.z, float4(0.0).w);
            break;
        }
        float4 _237 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _238 = float3(_237.y, _237.x, _174.z);
        float2 _239 = _237.yx;
        _238.z = sqrt(fast::clamp(1.0 + dot(_239, -_239), 0.0, 1.0));
        float4 _252 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float4 _260 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _277 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
        float _283 = fast::clamp(powr((in.in_var_COLOR0.w * _277.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
        float2 _287 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float4 _290 = Diffuse2Tex.sample(ssMaterialAnisoHigh, _287);
        float3 _295 = float3(_283);
        float4 _300 = smoothness2Tex.sample(ssMaterialTrilinear, _287);
        float _302 = mix(PER_MATERIAL.MatSpecColor.w * _252.x, _300.x, _283);
        float3 _306 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _295);
        float4 _310 = Bump2Tex.sample(ssMaterialAnisoHigh, _287);
        float3 _311 = float3(_310.y, _310.x, _174.z);
        float2 _312 = _310.yx;
        _311.z = sqrt(fast::clamp(1.0 + dot(_312, -_312), 0.0, 1.0));
        float3 _319 = mix(_238, _311, _295);
        float3 _321 = mix(PER_MATERIAL.MatDifColor.xyz * _260.xyz, float3(_290.xyz), _295) * in.in_var_COLOR0.xyz;
        float4 _336 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _341 = ((_336.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _344 = _319.xy + _341.xy;
        float _348 = _302 + (_302 * _341.w);
        float3 _354 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_344.x, _344.y, _319.z));
        float2 _359 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _364 = _359 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _367 = int(_364.x);
        int _368 = int(_364.y);
        int3 _370 = int4(_367, _368, 0, 0).xyz;
        float3 _381 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_370.xy), uint(_370.z), 0).x);
        float3 _383 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _385 = fast::clamp(dot(_354, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _387 = 1.0 - precise::min(_348, 1.0);
        float _388 = _387 * _387;
        float3 _390 = fast::normalize(_383 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _394 = abs(dot(_354, _383));
        float _395 = _394 + 9.9999997473787516355514526367188e-06;
        float3 _396 = float3(_385);
        float3 _398 = float3(fast::clamp(dot(_383, _390), 0.0, 1.0));
        float _401 = mix(1.0, 0.662251651287078857421875, _388);
        float3 _402 = float3(0.5 * _388);
        float3 _406 = _402 + (((_398 * 2.0) * _398) * _388);
        float _407 = _406.x;
        float3 _408 = float3(1.0) - _396;
        float _409 = _408.x;
        float3 _415 = float3(1.0) - precise::max(float3(_395), float3(0.100000001490116119384765625));
        float _416 = _415.x;
        float _420 = (((_416 * _416) * _416) * _416) * _416;
        float _426 = 1.0 - _348;
        float _427 = _426 * _426;
        float _428 = precise::max(_427, 0.001000000047497451305389404296875);
        float _429 = _428 * _428;
        float _431 = fast::clamp(dot(_354, _390), 0.0, 1.0);
        float _435 = (((_431 * _429) - _431) * _431) + 1.0;
        float _443 = sqrt((((((-9.9999997473787516355514526367188e-06) - _394) * _429) + _395) * _395) + _429);
        float3 _458 = float3(fast::clamp(dot(_306, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _472 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _474 = _472.x;
        uint _485 = ((uint(_359.y * float(_472.y)) * _474) + uint(_359.x * float(_474))) * 8u;
        float3 _486 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _487 = -_486;
        float _489 = 6.0 - (_348 * 6.0);
        float _491 = fast::clamp(dot(_487, _354), 0.0, 1.0);
        float4 _495 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_491, _348), level(0.0));
        float3 _498 = mix(_495.xxx, _495.yyy, _306);
        float4 _501 = Fwd_RandomRotations.read(uint2(uint2(_364)), 0u);
        float _502 = _501.w;
        float _504 = fast::clamp(1.0 - _502, 0.0, 1.0);
        float _507 = fast::clamp(1.0 - (_502 * 1.5), 0.0, 1.0);
        float _508 = _504 * _504;
        float _510 = precise::max(_507 * _507, 0.300000011920928955078125);
        float _515 = fast::clamp((powr(_491 + _510, _348) - 1.0) + _510, 0.0, 1.0);
        float3 _519;
        float3 _522;
        _519 = ((mix(_306, _458, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _390), 0.0, 1.0), 5.0))) * ((_429 / (_435 * _435)) * (0.5 / ((_385 * _443) + (_395 * sqrt(((((-_385) * _429) + _385) * _385) + _429)))))) * _385) * _381;
        _522 = _381 * (_396 * ((mix(1.0, _407, (((_409 * _409) * _409) * _409) * _409) * mix(1.0, _407, _420)) * _401)).x;
        float3 _520;
        float3 _523;
        float _525;
        int _527;
        uint _529;
        uint _531;
        int _534;
        float _524 = 0.0;
        int _526 = -1;
        uint _528 = Fwd_TileLightMask._m0[_485];
        uint _530 = 0u;
        for (;;)
        {
            _534 = _526;
            _529 = _528;
            _531 = _530;
            int _535;
            uint _537;
            uint _538;
            for (;;)
            {
                if (_531 < 8u)
                {
                    _535 = int(spvFindLSB(_529 & uint((_534 < 31) ? (~((1 << ((_534 + 1) & 31)) - 1)) : 0)));
                    if (_535 >= 0)
                    {
                        _527 = _535;
                        break;
                    }
                    _538 = _531 + 1u;
                    _537 = Fwd_TileLightMask._m0[_538 + _485];
                    _534 = _535;
                    _529 = _537;
                    _531 = _538;
                    continue;
                }
                else
                {
                    _527 = _534;
                    break;
                }
            }
            uint _559 = uint(_527) + (_531 * 32u);
            int _562 = int(Fwd_TiledLightsShadeInfo._m0[_559].lightType);
            if ((_527 < 0) || (_562 > 4))
            {
                break;
            }
            if (((_562 == 1) && (_524 < 1.0)) && true)
            {
                float3 _585 = Fwd_TiledLightsShadeInfo._m0[_559].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _589 = dot(Fwd_TiledLightsShadeInfo._m0[_559].projectorMatrix[0u].xyz, _585);
                float _593 = dot(Fwd_TiledLightsShadeInfo._m0[_559].projectorMatrix[1u].xyz, _585);
                float _597 = dot(Fwd_TiledLightsShadeInfo._m0[_559].projectorMatrix[2u].xyz, _585);
                float3 _598 = float3(_589, _593, _597);
                float3 _709;
                float3 _710;
                float _711;
                if (((abs(_589) < 1.0) && (abs(_593) < 1.0)) && (abs(_597) < 1.0))
                {
                    float3 _609 = _598 * _598;
                    float3 _610 = _609.yzx;
                    float3 _611 = _609.zxy;
                    float3 _624 = (_598 * sqrt((float3(1.0) - ((_610 + _611) * 0.5)) + ((_610 * _611) * 0.3333333432674407958984375))) * 1.0;
                    float _630 = fast::clamp(fast::clamp(1.0 + dot(_624, -_624), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_559].attenuationParams)[1], 0.0, 1.0);
                    float _646 = (1.0 - _524) * (((_630 * _630) * (3.0 - (2.0 * _630))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_559].attenuationParams)[0]);
                    float _648 = float(Fwd_TiledLightsShadeInfo._m0[_559].resIndex & 65535u);
                    float4 _652 = float4(_354, _648);
                    float3 _662 = Fwd_TiledLightsShadeInfo._m0[_559].color.xyz * _646;
                    float3 _673 = fast::normalize(reflect(_486, _354));
                    float3 _679 = select((_585 + Fwd_TiledLightsShadeInfo._m0[_559].shadowMatrix[0u].xyz) / _673, (_585 + Fwd_TiledLightsShadeInfo._m0[_559].shadowMatrix[1u].xyz) / _673, _673 > float3(0.0));
                    float4 _692 = float4((-_585) + (_673 * precise::min(precise::min(_679.x, _679.y), _679.z)), _648);
                    float4 _696 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _692.xyz, uint(rint(_692.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_559].resIndex >> 24u) & 255u), _489)));
                    _709 = _519 + ((((float3(_696.xyz) * _498).xyz * _662) * _515) * Fwd_TiledLightsShadeInfo._m0[_559].color.w);
                    _710 = _522 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _652.xyz, uint(rint(_652.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_559].resIndex >> 16u) & 255u))).xyz).xyz * _662) * _508);
                    _711 = _524 + _646;
                }
                else
                {
                    _709 = _519;
                    _710 = _522;
                    _711 = _524;
                }
                _520 = _709;
                _523 = _710;
                _525 = _711;
            }
            else
            {
                _520 = _519;
                _523 = _522;
                _525 = _524;
            }
            _519 = _520;
            _522 = _523;
            _524 = _525;
            _526 = _527;
            _528 = _529;
            _530 = _531;
            continue;
        }
        float3 _715;
        float3 _717;
        _715 = _519;
        _717 = _522;
        uint _713;
        float3 _716;
        float3 _718;
        uint _720;
        int _722;
        uint _712 = _529;
        uint _719 = _531;
        int _721 = _527;
        for (;;)
        {
            if (_721 < 0)
            {
                break;
            }
            uint _782 = uint(_721) + (_719 * 32u);
            int _785 = int(Fwd_TiledLightsShadeInfo._m0[_782].lightType);
            float3 _796 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _797 = Fwd_TiledLightsShadeInfo._m0[_782].posRad.xyz - _796;
            float _800 = length(_797);
            if ((true && (_785 > 4)) && (_800 < Fwd_TiledLightsShadeInfo._m0[_782].posRad.w))
            {
                float3 _806 = fast::normalize(_797);
                float _815 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_782].posRad.w - _800) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_782].posRad.w), 0.0, 1.0);
                float _819 = 1.0 + (precise::max(_800 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_782].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_782].attenuationParams)[0]);
                float _822 = (_815 * _815) / (_819 * _819);
                float3 _823 = Fwd_TiledLightsShadeInfo._m0[_782].color.xyz * _822;
                float3 _920;
                bool _921;
                bool _922;
                if (_785 == 6)
                {
                    float3 _917;
                    bool _918;
                    bool _919;
                    if (_822 > 0.0)
                    {
                        float4 _881 = float4(_796, 1.0) * Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix;
                        float _882 = _881.w;
                        float2 _885 = _881.xy / float2(_882);
                        float _887 = _885.x;
                        float _888 = _885.y;
                        bool _894 = ((_882 < 0.0) || (precise::min(_887, _888) < 0.0)) || (precise::max(_887, _888) > 1.0);
                        float3 _911;
                        if (_894)
                        {
                            _911 = _823;
                        }
                        else
                        {
                            float3 _905 = float3(_887, _888, float(Fwd_TiledLightsShadeInfo._m0[_782].resIndex & 65535u));
                            _911 = _823 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _905.xy, uint(rint(_905.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_782].resIndex >> 16u) & 255u))).xxx;
                        }
                        _917 = _911;
                        _918 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_782].shadowParams)[0] > 0.0) ? true : false;
                        _919 = _894 ? true : false;
                    }
                    else
                    {
                        _917 = _823;
                        _918 = false;
                        _919 = false;
                    }
                    _920 = _917;
                    _921 = _918;
                    _922 = _919;
                }
                else
                {
                    bool _828 = _785 == 7;
                    bool _870;
                    if (_828)
                    {
                        float3 _831 = abs(_797);
                        float _832 = _831.x;
                        float _833 = _831.y;
                        float _835 = _831.z;
                        _870 = Fwd_TiledLightsShadeInfo._m0[_782].resIndex != uint((((int(_832 > _833) * int(_832 > _835)) * int(_797.x == _832)) + ((int(_832 <= _833) * int(_833 > _835)) * (2 + int(_797.y == _833)))) + ((int(_832 <= _835) * int(_833 <= _835)) * (4 + int(_797.z == _835))));
                    }
                    else
                    {
                        _870 = false;
                    }
                    _920 = _823;
                    _921 = _828 ? true : false;
                    _922 = _870;
                }
                float3 _1896;
                float3 _1897;
                if (!_922)
                {
                    float _937;
                    if (_921)
                    {
                        uint3 _932 = uint3(int3(_367, _368, int(Fwd_TiledLightsShadeInfo._m0[_782].shadowMaskIndex)));
                        _937 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_932.xy), uint(_932.z), 0u)).x;
                    }
                    else
                    {
                        _937 = 1.0;
                    }
                    float3 _938 = _920 * _937;
                    float _945 = fast::clamp(dot(_354, _806), 0.0, 1.0);
                    float3 _1889;
                    float3 _1890;
                    if (_785 == 8)
                    {
                        float _1001 = float(Fwd_TiledLightsShadeInfo._m0[_782].resIndex & 65535u);
                        float3 _1887;
                        float3 _1888;
                        do
                        {
                            float3 _1008 = float3(Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[0].z);
                            float3 _1012 = float3(Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[1].z);
                            float3 _1016 = float3(Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[2].z);
                            float3 _1020 = float3(Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[3].z);
                            uint _1022 = uint(Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[0].w);
                            bool _1024 = Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[1].w != 0.0;
                            bool _1026 = Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[2].w != 0.0;
                            float3 _1036 = _1008 - in.in_var_TEXCOORD3.xyz;
                            bool _1038 = dot(_1036, cross(_1012 - _1008, _1020 - _1008)) < 0.0;
                            bool _1039 = !_1024;
                            if (_1038 && _1039)
                            {
                                _1887 = float3(0.0);
                                _1888 = float3(0.0);
                                break;
                            }
                            float _1045 = fast::clamp(dot(_354, _487), 0.0, 1.0);
                            float2 _1050 = (float2(precise::max(_427, 0.0199999995529651641845703125), sqrt(1.0 - _1045)) * 0.984375) + float2(0.0078125);
                            float4 _1054 = LTCTex_1.sample(SampStateTrilinearClamp, _1050, level(0.0));
                            float4 _1058 = LTCTex_2.sample(SampStateTrilinearClamp, _1050, level(0.0));
                            float3x3 _1065 = float3x3(float3(_1054.x, 0.0, _1054.z), float3(0.0, 1.0, 0.0), float3(_1054.y, 0.0, _1054.w));
                            float3 _1068 = fast::normalize(_487 - (_354 * _1045));
                            float3 _1069 = cross(_354, _1068);
                            float3 _1877;
                            float3 _1878;
                            if (_1022 == 1u)
                            {
                                float3x3 _1567 = float3x3(_1068, _1069, _354);
                                float3x3 _1568 = _1567 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1569 = _1036 * _1568;
                                float3 _1570 = _1012 - in.in_var_TEXCOORD3.xyz;
                                float3 _1571 = _1570 * _1568;
                                float3 _1572 = _1016 - in.in_var_TEXCOORD3.xyz;
                                float3 _1574 = _1020 - in.in_var_TEXCOORD3.xyz;
                                float3 _1575 = _1574 * _1568;
                                float3 _1618;
                                if (_1026)
                                {
                                    float3 _1578 = _1571 - _1569;
                                    float3 _1579 = _1575 - _1569;
                                    float3 _1580 = cross(_1578, _1579);
                                    float _1581 = dot(_1580, _1580);
                                    float _1582 = dot(_1580, _1569);
                                    float3 _1586 = ((_1580 * _1582) / float3(_1581)) - _1569;
                                    float _1587 = dot(_1578, _1579);
                                    float _1589 = 1.0 / dot(_1578, _1578);
                                    float3 _1592 = _1579 - ((_1578 * _1587) * _1589);
                                    float _1595 = dot(_1592, _1586) / dot(_1592, _1592);
                                    float3 _1610 = float3(float2(0.125) + (float2((dot(_1578, _1586) * _1589) - ((_1587 * _1589) * _1595), _1595) * 0.75), _1001);
                                    _1618 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1610.xy, uint(rint(_1610.z)), level(log(2048.0 * (abs(_1582) / powr(_1581, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1618 = float3(1.0);
                                }
                                float3 _1619 = fast::normalize(_1569);
                                float3 _1620 = fast::normalize(_1571);
                                float3 _1621 = fast::normalize(_1572 * _1568);
                                float3 _1622 = fast::normalize(_1575);
                                float _1623 = dot(_1619, _1620);
                                float _1624 = abs(_1623);
                                float _1632 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1624)) * _1624)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1624) * _1624));
                                float _1643 = dot(_1620, _1621);
                                float _1644 = abs(_1643);
                                float _1652 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1644)) * _1644)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1644) * _1644));
                                float _1664 = dot(_1621, _1622);
                                float _1665 = abs(_1664);
                                float _1673 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1665)) * _1665)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1665) * _1665));
                                float _1685 = dot(_1622, _1619);
                                float _1686 = abs(_1685);
                                float _1694 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1686)) * _1686)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1686) * _1686));
                                float3 _1705 = (((cross(_1619, _1620) * ((_1623 > 0.0) ? _1632 : ((0.5 * rsqrt(precise::max(1.0 - (_1623 * _1623), 1.0000000116860974230803549289703e-07))) - _1632))) + (cross(_1620, _1621) * ((_1643 > 0.0) ? _1652 : ((0.5 * rsqrt(precise::max(1.0 - (_1643 * _1643), 1.0000000116860974230803549289703e-07))) - _1652)))) + (cross(_1621, _1622) * ((_1664 > 0.0) ? _1673 : ((0.5 * rsqrt(precise::max(1.0 - (_1664 * _1664), 1.0000000116860974230803549289703e-07))) - _1673)))) + (cross(_1622, _1619) * ((_1685 > 0.0) ? _1694 : ((0.5 * rsqrt(precise::max(1.0 - (_1685 * _1685), 1.0000000116860974230803549289703e-07))) - _1694)));
                                float _1706 = length(_1705);
                                float _1707 = _1705.z;
                                float3x3 _1724 = _1567 * _1065;
                                float3 _1725 = _1036 * _1724;
                                float3 _1726 = _1570 * _1724;
                                float3 _1728 = _1574 * _1724;
                                float3 _1771;
                                if (_1026)
                                {
                                    float3 _1731 = _1726 - _1725;
                                    float3 _1732 = _1728 - _1725;
                                    float3 _1733 = cross(_1731, _1732);
                                    float _1734 = dot(_1733, _1733);
                                    float _1735 = dot(_1733, _1725);
                                    float3 _1739 = ((_1733 * _1735) / float3(_1734)) - _1725;
                                    float _1740 = dot(_1731, _1732);
                                    float _1742 = 1.0 / dot(_1731, _1731);
                                    float3 _1745 = _1732 - ((_1731 * _1740) * _1742);
                                    float _1748 = dot(_1745, _1739) / dot(_1745, _1745);
                                    float3 _1763 = float3(float2(0.125) + (float2((dot(_1731, _1739) * _1742) - ((_1740 * _1742) * _1748), _1748) * 0.75), _1001);
                                    _1771 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1763.xy, uint(rint(_1763.z)), level(log(2048.0 * (abs(_1735) / powr(_1734, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1771 = float3(1.0);
                                }
                                float3 _1772 = fast::normalize(_1725);
                                float3 _1773 = fast::normalize(_1726);
                                float3 _1774 = fast::normalize(_1572 * _1724);
                                float3 _1775 = fast::normalize(_1728);
                                float _1776 = dot(_1772, _1773);
                                float _1777 = abs(_1776);
                                float _1785 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1777)) * _1777)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1777) * _1777));
                                float _1796 = dot(_1773, _1774);
                                float _1797 = abs(_1796);
                                float _1805 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1797)) * _1797)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1797) * _1797));
                                float _1817 = dot(_1774, _1775);
                                float _1818 = abs(_1817);
                                float _1826 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1818)) * _1818)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1818) * _1818));
                                float _1838 = dot(_1775, _1772);
                                float _1839 = abs(_1838);
                                float _1847 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1839)) * _1839)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1839) * _1839));
                                float3 _1858 = (((cross(_1772, _1773) * ((_1776 > 0.0) ? _1785 : ((0.5 * rsqrt(precise::max(1.0 - (_1776 * _1776), 1.0000000116860974230803549289703e-07))) - _1785))) + (cross(_1773, _1774) * ((_1796 > 0.0) ? _1805 : ((0.5 * rsqrt(precise::max(1.0 - (_1796 * _1796), 1.0000000116860974230803549289703e-07))) - _1805)))) + (cross(_1774, _1775) * ((_1817 > 0.0) ? _1826 : ((0.5 * rsqrt(precise::max(1.0 - (_1817 * _1817), 1.0000000116860974230803549289703e-07))) - _1826)))) + (cross(_1775, _1772) * ((_1838 > 0.0) ? _1847 : ((0.5 * rsqrt(precise::max(1.0 - (_1838 * _1838), 1.0000000116860974230803549289703e-07))) - _1847)));
                                float _1859 = length(_1858);
                                float _1860 = _1858.z;
                                _1877 = float3(_1706 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1038 ? (-_1707) : _1707) / _1706) * 0.5) + 0.5, _1706) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1618;
                                _1878 = float3(_1859 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1038 ? (-_1860) : _1860) / _1859) * 0.5) + 0.5, _1859) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1771;
                            }
                            else
                            {
                                float3 _1565;
                                float3 _1566;
                                if (_1022 == 2u)
                                {
                                    float3 _1088;
                                    float3 _1090;
                                    float3 _1092;
                                    float3 _1327;
                                    do
                                    {
                                        float3x3 _1081 = float3x3(_1068, _1069, _354);
                                        float3 _1082 = _1036 * _1081;
                                        float3 _1084 = (_1012 - in.in_var_TEXCOORD3.xyz) * _1081;
                                        float3 _1086 = (_1016 - in.in_var_TEXCOORD3.xyz) * _1081;
                                        _1088 = (_1082 + _1086) * 0.5;
                                        _1090 = (_1084 - _1086) * 0.5;
                                        _1092 = (_1084 - _1082) * 0.5;
                                        float3 _1093 = _1088 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1094 = _1090 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1095 = _1092 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1097 = dot(cross(_1094, _1095), _1093);
                                        bool _1098 = _1097 < 9.9999999747524270787835121154785e-07;
                                        if (_1039 && _1098)
                                        {
                                            _1327 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_1024 && _1098) && (_1097 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1327 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1108 = dot(_1094, _1094);
                                        float _1109 = dot(_1095, _1095);
                                        float _1110 = dot(_1094, _1095);
                                        float _1112 = _1108 * _1109;
                                        float _1165;
                                        float _1166;
                                        float3 _1167;
                                        float3 _1168;
                                        if ((abs(_1110) / sqrt(_1112)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1125 = _1108 + _1109;
                                            float _1130 = 2.0 * sqrt(((-_1110) * _1110) + _1112);
                                            float _1133 = 0.5 * sqrt(_1125 - _1130);
                                            float _1136 = 0.5 * sqrt(_1125 + _1130);
                                            float _1137 = _1133 + _1136;
                                            float _1138 = _1133 - _1136;
                                            float _1139 = _1137 * _1137;
                                            float _1140 = _1138 * _1138;
                                            float3 _1159;
                                            float3 _1160;
                                            if (_1108 > _1109)
                                            {
                                                float3 _1152 = _1094 * _1110;
                                                _1159 = _1152 + (_1095 * (_1140 - _1108));
                                                _1160 = _1152 + (_1095 * (_1139 - _1108));
                                            }
                                            else
                                            {
                                                float3 _1145 = _1095 * _1110;
                                                _1159 = _1145 + (_1094 * (_1140 - _1109));
                                                _1160 = _1145 + (_1094 * (_1139 - _1109));
                                            }
                                            _1165 = 1.0 / _1140;
                                            _1166 = 1.0 / _1139;
                                            _1167 = fast::normalize(_1159);
                                            _1168 = fast::normalize(_1160);
                                        }
                                        else
                                        {
                                            float _1119 = 1.0 / _1108;
                                            float _1120 = 1.0 / _1109;
                                            _1165 = _1120;
                                            _1166 = _1119;
                                            _1167 = _1095 * sqrt(_1120);
                                            _1168 = _1094 * sqrt(_1119);
                                        }
                                        float3 _1169 = cross(_1168, _1167);
                                        float3 _1175;
                                        if (dot(_1093, _1169) < 0.0)
                                        {
                                            _1175 = _1169 * (-1.0);
                                        }
                                        else
                                        {
                                            _1175 = _1169;
                                        }
                                        float _1176 = dot(_1175, _1093);
                                        float _1178 = dot(_1168, _1093) / _1176;
                                        float _1180 = dot(_1167, _1093) / _1176;
                                        float _1181 = _1176 * _1176;
                                        float _1182 = _1166 * _1181;
                                        float _1183 = _1165 * _1181;
                                        float _1184 = _1182 * _1183;
                                        float _1186 = 1.0 + (_1178 * _1178);
                                        float _1187 = _1180 * _1180;
                                        float4 _1197 = float4(_1184, ((_1184 * (_1186 + _1187)) - _1182) - _1183, (1.0 - (_1182 * _1186)) - (_1183 * (1.0 + _1187)), 1.0);
                                        float2 _1199 = _1197.yz * float2(0.3333333432674407958984375);
                                        float _1201 = _1199.y;
                                        float _1202 = _1199.x;
                                        float _1203 = -_1201;
                                        float _1205 = (_1203 * _1201) + _1202;
                                        float _1206 = -_1202;
                                        float _1208 = (_1206 * _1201) + _1184;
                                        float _1211 = dot(float2(_1201, _1206), float4(_1197.x, _1199.x, _1199.y, _1197.w).xy);
                                        float _1221 = sqrt(dot(float2(4.0 * _1205, -_1208), float3(_1205, _1208, _1211).zy));
                                        float _1224 = precise::atan2(_1221, -((((-2.0) * _1201) * _1205) + _1208)) * 0.3333333432674407958984375;
                                        float _1227 = 2.0 * sqrt(-_1205);
                                        float _1229 = _1227 * cos(_1224);
                                        float _1232 = _1227 * cos(_1224 + 2.0943334102630615234375);
                                        float _1237 = (((_1229 + _1232) > (2.0 * _1201)) ? _1229 : _1232) - _1201;
                                        float _1238 = -_1184;
                                        float _1240 = 2.0 * _1202;
                                        float _1246 = precise::atan2(_1184 * _1221, -((_1238 * _1208) + (_1240 * _1211))) * 0.3333333432674407958984375;
                                        float _1249 = 2.0 * sqrt(-_1211);
                                        float _1251 = _1249 * cos(_1246);
                                        float _1254 = _1249 * cos(_1246 + 2.0943334102630615234375);
                                        float _1258 = (((_1251 + _1254) < _1240) ? _1251 : _1254) + _1202;
                                        float _1261 = ((-_1237) * _1258) - _1238;
                                        float _1269 = _1238 / _1258;
                                        float _1270 = ((_1202 * _1261) - (_1201 * (_1237 * _1238))) / ((_1203 * _1261) + (_1202 * _1258));
                                        float3 _1271 = float3(_1269, _1270, _1237);
                                        float3 _1286;
                                        if ((_1269 < _1270) && (_1269 < _1237))
                                        {
                                            _1286 = _1271.yxz;
                                        }
                                        else
                                        {
                                            float3 _1284;
                                            if ((_1237 < _1269) && (_1237 < _1270))
                                            {
                                                _1284 = _1271.xzy;
                                            }
                                            else
                                            {
                                                _1284 = _1271;
                                            }
                                            _1286 = _1284;
                                        }
                                        float _1301 = -_1286.y;
                                        float _1303 = sqrt(_1301 / _1286.z);
                                        float _1305 = sqrt(_1301 / _1286.x);
                                        float _1313 = (_1303 * _1305) * rsqrt((1.0 + (_1303 * _1303)) * (1.0 + (_1305 * _1305)));
                                        _1327 = float3(_1313 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1182 * _1178) / (_1182 - _1286.y), (_1183 * _1180) / (_1183 - _1286.y), 1.0) * transpose(float3x3(_1168, _1167, _1175))).z * 0.5) + 0.5, _1313) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1564;
                                    do
                                    {
                                        float3 _1330 = _1088 * _1065;
                                        float3 _1331 = _1090 * _1065;
                                        float3 _1332 = _1092 * _1065;
                                        float _1334 = dot(cross(_1331, _1332), _1330);
                                        bool _1335 = _1334 < 9.9999999747524270787835121154785e-07;
                                        if (_1039 && _1335)
                                        {
                                            _1564 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_1024 && _1335) && (_1334 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1564 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1345 = dot(_1331, _1331);
                                        float _1346 = dot(_1332, _1332);
                                        float _1347 = dot(_1331, _1332);
                                        float _1349 = _1345 * _1346;
                                        float _1402;
                                        float _1403;
                                        float3 _1404;
                                        float3 _1405;
                                        if ((abs(_1347) / sqrt(_1349)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1362 = _1345 + _1346;
                                            float _1367 = 2.0 * sqrt(((-_1347) * _1347) + _1349);
                                            float _1370 = 0.5 * sqrt(_1362 - _1367);
                                            float _1373 = 0.5 * sqrt(_1362 + _1367);
                                            float _1374 = _1370 + _1373;
                                            float _1375 = _1370 - _1373;
                                            float _1376 = _1374 * _1374;
                                            float _1377 = _1375 * _1375;
                                            float3 _1396;
                                            float3 _1397;
                                            if (_1345 > _1346)
                                            {
                                                float3 _1389 = _1331 * _1347;
                                                _1396 = _1389 + (_1332 * (_1377 - _1345));
                                                _1397 = _1389 + (_1332 * (_1376 - _1345));
                                            }
                                            else
                                            {
                                                float3 _1382 = _1332 * _1347;
                                                _1396 = _1382 + (_1331 * (_1377 - _1346));
                                                _1397 = _1382 + (_1331 * (_1376 - _1346));
                                            }
                                            _1402 = 1.0 / _1377;
                                            _1403 = 1.0 / _1376;
                                            _1404 = fast::normalize(_1396);
                                            _1405 = fast::normalize(_1397);
                                        }
                                        else
                                        {
                                            float _1356 = 1.0 / _1345;
                                            float _1357 = 1.0 / _1346;
                                            _1402 = _1357;
                                            _1403 = _1356;
                                            _1404 = _1332 * sqrt(_1357);
                                            _1405 = _1331 * sqrt(_1356);
                                        }
                                        float3 _1406 = cross(_1405, _1404);
                                        float3 _1412;
                                        if (dot(_1330, _1406) < 0.0)
                                        {
                                            _1412 = _1406 * (-1.0);
                                        }
                                        else
                                        {
                                            _1412 = _1406;
                                        }
                                        float _1413 = dot(_1412, _1330);
                                        float _1415 = dot(_1405, _1330) / _1413;
                                        float _1417 = dot(_1404, _1330) / _1413;
                                        float _1418 = _1413 * _1413;
                                        float _1419 = _1403 * _1418;
                                        float _1420 = _1402 * _1418;
                                        float _1421 = _1419 * _1420;
                                        float _1423 = 1.0 + (_1415 * _1415);
                                        float _1424 = _1417 * _1417;
                                        float4 _1434 = float4(_1421, ((_1421 * (_1423 + _1424)) - _1419) - _1420, (1.0 - (_1419 * _1423)) - (_1420 * (1.0 + _1424)), 1.0);
                                        float2 _1436 = _1434.yz * float2(0.3333333432674407958984375);
                                        float _1438 = _1436.y;
                                        float _1439 = _1436.x;
                                        float _1440 = -_1438;
                                        float _1442 = (_1440 * _1438) + _1439;
                                        float _1443 = -_1439;
                                        float _1445 = (_1443 * _1438) + _1421;
                                        float _1448 = dot(float2(_1438, _1443), float4(_1434.x, _1436.x, _1436.y, _1434.w).xy);
                                        float _1458 = sqrt(dot(float2(4.0 * _1442, -_1445), float3(_1442, _1445, _1448).zy));
                                        float _1461 = precise::atan2(_1458, -((((-2.0) * _1438) * _1442) + _1445)) * 0.3333333432674407958984375;
                                        float _1464 = 2.0 * sqrt(-_1442);
                                        float _1466 = _1464 * cos(_1461);
                                        float _1469 = _1464 * cos(_1461 + 2.0943334102630615234375);
                                        float _1474 = (((_1466 + _1469) > (2.0 * _1438)) ? _1466 : _1469) - _1438;
                                        float _1475 = -_1421;
                                        float _1477 = 2.0 * _1439;
                                        float _1483 = precise::atan2(_1421 * _1458, -((_1475 * _1445) + (_1477 * _1448))) * 0.3333333432674407958984375;
                                        float _1486 = 2.0 * sqrt(-_1448);
                                        float _1488 = _1486 * cos(_1483);
                                        float _1491 = _1486 * cos(_1483 + 2.0943334102630615234375);
                                        float _1495 = (((_1488 + _1491) < _1477) ? _1488 : _1491) + _1439;
                                        float _1498 = ((-_1474) * _1495) - _1475;
                                        float _1506 = _1475 / _1495;
                                        float _1507 = ((_1439 * _1498) - (_1438 * (_1474 * _1475))) / ((_1440 * _1498) + (_1439 * _1495));
                                        float3 _1508 = float3(_1506, _1507, _1474);
                                        float3 _1523;
                                        if ((_1506 < _1507) && (_1506 < _1474))
                                        {
                                            _1523 = _1508.yxz;
                                        }
                                        else
                                        {
                                            float3 _1521;
                                            if ((_1474 < _1506) && (_1474 < _1507))
                                            {
                                                _1521 = _1508.xzy;
                                            }
                                            else
                                            {
                                                _1521 = _1508;
                                            }
                                            _1523 = _1521;
                                        }
                                        float _1538 = -_1523.y;
                                        float _1540 = sqrt(_1538 / _1523.z);
                                        float _1542 = sqrt(_1538 / _1523.x);
                                        float _1550 = (_1540 * _1542) * rsqrt((1.0 + (_1540 * _1540)) * (1.0 + (_1542 * _1542)));
                                        _1564 = float3(_1550 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1419 * _1415) / (_1419 - _1523.y), (_1420 * _1417) / (_1420 - _1523.y), 1.0) * transpose(float3x3(_1405, _1404, _1412))).z * 0.5) + 0.5, _1550) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1565 = _1327;
                                    _1566 = _1564;
                                }
                                else
                                {
                                    _1565 = float3(0.0);
                                    _1566 = float3(0.0);
                                }
                                _1877 = _1565;
                                _1878 = _1566;
                            }
                            _1887 = _1877;
                            _1888 = _1878 * (((_306 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_782].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _354), 0.0, 1.0)) * _1058.x) + ((float3(1.0) - _306) * _1058.y));
                            break;
                        } while(false);
                        _1889 = _1887;
                        _1890 = _1888;
                    }
                    else
                    {
                        float3 _951 = fast::normalize(_383 + _806);
                        float3 _954 = float3(_945);
                        float3 _955 = float3(fast::clamp(dot(_383, _951), 0.0, 1.0));
                        float3 _959 = _402 + (((_955 * 2.0) * _955) * _388);
                        float _960 = _959.x;
                        float3 _961 = float3(1.0) - _954;
                        float _962 = _961.x;
                        float3 _973;
                        _973.x = (_954 * ((mix(1.0, _960, (((_962 * _962) * _962) * _962) * _962) * mix(1.0, _960, _420)) * _401)).x;
                        float _975 = fast::clamp(dot(_354, _951), 0.0, 1.0);
                        float _979 = (((_975 * _429) - _975) * _975) + 1.0;
                        _1889 = _973;
                        _1890 = (mix(_306, _458, float3(powr(1.0 - fast::clamp(dot(_806, _951), 0.0, 1.0), 5.0))) * ((_429 / (_979 * _979)) * (0.5 / ((_945 * _443) + (_395 * sqrt(((((-_945) * _429) + _945) * _945) + _429)))))) * _945;
                    }
                    _1896 = _715 + (_1890 * _938);
                    _1897 = _717 + (_938 * _1889.x);
                }
                else
                {
                    _1896 = _715;
                    _1897 = _717;
                }
                _716 = _1896;
                _718 = _1897;
            }
            else
            {
                _716 = _715;
                _718 = _717;
            }
            _713 = _712;
            _720 = _719;
            int _1900;
            uint _1902;
            uint _1903;
            int _1899 = _721;
            for (;;)
            {
                if (_720 < 8u)
                {
                    _1900 = int(spvFindLSB(_713 & uint((_1899 < 31) ? (~((1 << ((_1899 + 1) & 31)) - 1)) : 0)));
                    if (_1900 >= 0)
                    {
                        _722 = _1900;
                        break;
                    }
                    _1903 = _720 + 1u;
                    _1902 = Fwd_TileLightMask._m0[_1903 + _485];
                    _1899 = _1900;
                    _713 = _1902;
                    _720 = _1903;
                    continue;
                }
                else
                {
                    _722 = _1899;
                    break;
                }
            }
            _712 = _713;
            _715 = _716;
            _717 = _718;
            _719 = _720;
            _721 = _722;
            continue;
        }
        float3 _733 = ((_717 * ((_321 + (_321 * _341.z)) * fast::clamp(1.0 - dot(_306, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _715) + _218;
        float4 _734 = float4(_733.x, _733.y, _733.z, float4(0.0).w);
        _734.w = 1.0;
        float _774 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1926;
        if (abs(_774) > 0.00999999977648258209228515625)
        {
            _1926 = (exp(_774 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _774;
        }
        else
        {
            _1926 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1927 = length(in.in_var_TEXCOORD3.xyz);
        float _1937 = fast::clamp((_1927 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1947 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1926 * (_1927 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1937 * (2.0 - _1937)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1951 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_176, _176, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1976 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1951 * (2.0 - _1951)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1927 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_486, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1947).xyz, _734.xyz, float3(fast::clamp(_1947, 0.0, 1.0)));
        _1978 = float4(_1976.x, _1976.y, _1976.z, _734.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1978;
    return out;
}

