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

constant float3 _167 = {};
constant float _168 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texture2d<float> LTCTex_1 [[texture(5)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(6)]], texture2d_array<float> Fwd_SpotTexArray [[texture(7)]], texture2d<float> Fwd_RandomRotations [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(10)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1875;
    do
    {
        float3 _184 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _186 = dot(_184, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _210;
        if (_186)
        {
            float4 _195 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _196 = _195.xyz;
            _210 = _184 * precise::max((_196 * powr(precise::max(dot(_196, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _195.w, float3(0.0)).xyz;
        }
        else
        {
            _210 = _184;
        }
        if (_186 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1875 = float4(_210.x, _210.y, _210.z, float4(0.0).w);
            break;
        }
        float4 _232 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _234 = PER_MATERIAL.MatSpecColor.w * _232.x;
        float4 _240 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _248 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
        float2 _253 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float3 _261 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
        float3 _263 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _265 = fast::clamp(dot(_248, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _267 = 1.0 - precise::min(_234, 1.0);
        float _268 = _267 * _267;
        float3 _270 = fast::normalize(_263 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _274 = abs(dot(_248, _263));
        float _275 = _274 + 9.9999997473787516355514526367188e-06;
        float3 _276 = float3(_265);
        float3 _278 = float3(fast::clamp(dot(_263, _270), 0.0, 1.0));
        float _281 = mix(1.0, 0.662251651287078857421875, _268);
        float3 _282 = float3(0.5 * _268);
        float3 _286 = _282 + (((_278 * 2.0) * _278) * _268);
        float _287 = _286.x;
        float3 _288 = float3(1.0) - _276;
        float _289 = _288.x;
        float3 _295 = float3(1.0) - precise::max(float3(_275), float3(0.100000001490116119384765625));
        float _296 = _295.x;
        float _300 = (((_296 * _296) * _296) * _296) * _296;
        float _306 = 1.0 - _234;
        float _307 = _306 * _306;
        float _308 = precise::max(_307, 0.001000000047497451305389404296875);
        float _309 = _308 * _308;
        float _311 = fast::clamp(dot(_248, _270), 0.0, 1.0);
        float _315 = (((_311 * _309) - _311) * _311) + 1.0;
        float _323 = sqrt((((((-9.9999997473787516355514526367188e-06) - _274) * _309) + _275) * _275) + _309);
        float3 _338 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _355 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _357 = _355.x;
        uint _368 = ((uint(_253.y * float(_355.y)) * _357) + uint(_253.x * float(_357))) * 8u;
        float3 _369 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _370 = -_369;
        float _372 = 6.0 - (_234 * 6.0);
        float _374 = fast::clamp(dot(_370, _248), 0.0, 1.0);
        float4 _378 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_374, _234), level(0.0));
        float3 _381 = mix(_378.xxx, _378.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float2 _382 = _253 * CBPerViewGlobal.CV_ScreenSize.xy;
        float4 _385 = Fwd_RandomRotations.read(uint2(uint2(_382)), 0u);
        float _386 = _385.w;
        float _388 = fast::clamp(1.0 - _386, 0.0, 1.0);
        float _391 = fast::clamp(1.0 - (_386 * 1.5), 0.0, 1.0);
        float _392 = _388 * _388;
        float _394 = precise::max(_391 * _391, 0.300000011920928955078125);
        float _399 = fast::clamp((powr(_374 + _394, _234) - 1.0) + _394, 0.0, 1.0);
        float3 _403;
        float3 _406;
        _403 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _338, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _270), 0.0, 1.0), 5.0))) * ((_309 / (_315 * _315)) * (0.5 / ((_265 * _323) + (_275 * sqrt(((((-_265) * _309) + _265) * _265) + _309)))))) * _265) * _261;
        _406 = _261 * (_276 * ((mix(1.0, _287, (((_289 * _289) * _289) * _289) * _289) * mix(1.0, _287, _300)) * _281)).x;
        float3 _404;
        float3 _407;
        float _409;
        int _411;
        uint _413;
        uint _415;
        int _418;
        float _408 = 0.0;
        int _410 = -1;
        uint _412 = Fwd_TileLightMask._m0[_368];
        uint _414 = 0u;
        for (;;)
        {
            _418 = _410;
            _413 = _412;
            _415 = _414;
            int _419;
            uint _421;
            uint _422;
            for (;;)
            {
                if (_415 < 8u)
                {
                    _419 = int(spvFindLSB(_413 & uint((_418 < 31) ? (~((1 << ((_418 + 1) & 31)) - 1)) : 0)));
                    if (_419 >= 0)
                    {
                        _411 = _419;
                        break;
                    }
                    _422 = _415 + 1u;
                    _421 = Fwd_TileLightMask._m0[_422 + _368];
                    _418 = _419;
                    _413 = _421;
                    _415 = _422;
                    continue;
                }
                else
                {
                    _411 = _418;
                    break;
                }
            }
            uint _443 = uint(_411) + (_415 * 32u);
            int _446 = int(Fwd_TiledLightsShadeInfo._m0[_443].lightType);
            if ((_411 < 0) || (_446 > 4))
            {
                break;
            }
            if (((_446 == 1) && (_408 < 1.0)) && true)
            {
                float3 _469 = Fwd_TiledLightsShadeInfo._m0[_443].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _473 = dot(Fwd_TiledLightsShadeInfo._m0[_443].projectorMatrix[0u].xyz, _469);
                float _477 = dot(Fwd_TiledLightsShadeInfo._m0[_443].projectorMatrix[1u].xyz, _469);
                float _481 = dot(Fwd_TiledLightsShadeInfo._m0[_443].projectorMatrix[2u].xyz, _469);
                float3 _482 = float3(_473, _477, _481);
                float3 _593;
                float3 _594;
                float _595;
                if (((abs(_473) < 1.0) && (abs(_477) < 1.0)) && (abs(_481) < 1.0))
                {
                    float3 _493 = _482 * _482;
                    float3 _494 = _493.yzx;
                    float3 _495 = _493.zxy;
                    float3 _508 = (_482 * sqrt((float3(1.0) - ((_494 + _495) * 0.5)) + ((_494 * _495) * 0.3333333432674407958984375))) * 1.0;
                    float _514 = fast::clamp(fast::clamp(1.0 + dot(_508, -_508), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_443].attenuationParams)[1], 0.0, 1.0);
                    float _530 = (1.0 - _408) * (((_514 * _514) * (3.0 - (2.0 * _514))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_443].attenuationParams)[0]);
                    float _532 = float(Fwd_TiledLightsShadeInfo._m0[_443].resIndex & 65535u);
                    float4 _536 = float4(_248, _532);
                    float3 _546 = Fwd_TiledLightsShadeInfo._m0[_443].color.xyz * _530;
                    float3 _557 = fast::normalize(reflect(_369, _248));
                    float3 _563 = select((_469 + Fwd_TiledLightsShadeInfo._m0[_443].shadowMatrix[0u].xyz) / _557, (_469 + Fwd_TiledLightsShadeInfo._m0[_443].shadowMatrix[1u].xyz) / _557, _557 > float3(0.0));
                    float4 _576 = float4((-_469) + (_557 * precise::min(precise::min(_563.x, _563.y), _563.z)), _532);
                    float4 _580 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _576.xyz, uint(rint(_576.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_443].resIndex >> 24u) & 255u), _372)));
                    _593 = _403 + ((((float3(_580.xyz) * _381).xyz * _546) * _399) * Fwd_TiledLightsShadeInfo._m0[_443].color.w);
                    _594 = _406 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _536.xyz, uint(rint(_536.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_443].resIndex >> 16u) & 255u))).xyz).xyz * _546) * _392);
                    _595 = _408 + _530;
                }
                else
                {
                    _593 = _403;
                    _594 = _406;
                    _595 = _408;
                }
                _404 = _593;
                _407 = _594;
                _409 = _595;
            }
            else
            {
                _404 = _403;
                _407 = _406;
                _409 = _408;
            }
            _403 = _404;
            _406 = _407;
            _408 = _409;
            _410 = _411;
            _412 = _413;
            _414 = _415;
            continue;
        }
        float3 _599;
        float3 _601;
        _599 = _403;
        _601 = _406;
        uint _597;
        float3 _600;
        float3 _602;
        uint _604;
        int _606;
        uint _596 = _413;
        uint _603 = _415;
        int _605 = _411;
        for (;;)
        {
            if (_605 < 0)
            {
                break;
            }
            uint _675 = uint(_605) + (_603 * 32u);
            int _678 = int(Fwd_TiledLightsShadeInfo._m0[_675].lightType);
            float3 _689 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _690 = Fwd_TiledLightsShadeInfo._m0[_675].posRad.xyz - _689;
            float _693 = length(_690);
            if ((true && (_678 > 4)) && (_693 < Fwd_TiledLightsShadeInfo._m0[_675].posRad.w))
            {
                float3 _699 = fast::normalize(_690);
                float _708 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_675].posRad.w - _693) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_675].posRad.w), 0.0, 1.0);
                float _712 = 1.0 + (precise::max(_693 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_675].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_675].attenuationParams)[0]);
                float _715 = (_708 * _708) / (_712 * _712);
                float3 _716 = Fwd_TiledLightsShadeInfo._m0[_675].color.xyz * _715;
                float3 _813;
                bool _814;
                bool _815;
                if (_678 == 6)
                {
                    float3 _810;
                    bool _811;
                    bool _812;
                    if (_715 > 0.0)
                    {
                        float4 _774 = float4(_689, 1.0) * Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix;
                        float _775 = _774.w;
                        float2 _778 = _774.xy / float2(_775);
                        float _780 = _778.x;
                        float _781 = _778.y;
                        bool _787 = ((_775 < 0.0) || (precise::min(_780, _781) < 0.0)) || (precise::max(_780, _781) > 1.0);
                        float3 _804;
                        if (_787)
                        {
                            _804 = _716;
                        }
                        else
                        {
                            float3 _798 = float3(_780, _781, float(Fwd_TiledLightsShadeInfo._m0[_675].resIndex & 65535u));
                            _804 = _716 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _798.xy, uint(rint(_798.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_675].resIndex >> 16u) & 255u))).xxx;
                        }
                        _810 = _804;
                        _811 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_675].shadowParams)[0] > 0.0) ? true : false;
                        _812 = _787 ? true : false;
                    }
                    else
                    {
                        _810 = _716;
                        _811 = false;
                        _812 = false;
                    }
                    _813 = _810;
                    _814 = _811;
                    _815 = _812;
                }
                else
                {
                    bool _721 = _678 == 7;
                    bool _763;
                    if (_721)
                    {
                        float3 _724 = abs(_690);
                        float _725 = _724.x;
                        float _726 = _724.y;
                        float _728 = _724.z;
                        _763 = Fwd_TiledLightsShadeInfo._m0[_675].resIndex != uint((((int(_725 > _726) * int(_725 > _728)) * int(_690.x == _725)) + ((int(_725 <= _726) * int(_726 > _728)) * (2 + int(_690.y == _726)))) + ((int(_725 <= _728) * int(_726 <= _728)) * (4 + int(_690.z == _728))));
                    }
                    else
                    {
                        _763 = false;
                    }
                    _813 = _716;
                    _814 = _721 ? true : false;
                    _815 = _763;
                }
                float3 _1793;
                float3 _1794;
                if (!_815)
                {
                    float _834;
                    if (_814)
                    {
                        uint3 _829 = uint3(int3(int(_382.x), int(_382.y), int(Fwd_TiledLightsShadeInfo._m0[_675].shadowMaskIndex)));
                        _834 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_829.xy), uint(_829.z), 0u)).x;
                    }
                    else
                    {
                        _834 = 1.0;
                    }
                    float3 _835 = _813 * _834;
                    float _842 = fast::clamp(dot(_248, _699), 0.0, 1.0);
                    float3 _1786;
                    float3 _1787;
                    if (_678 == 8)
                    {
                        float _898 = float(Fwd_TiledLightsShadeInfo._m0[_675].resIndex & 65535u);
                        float3 _1784;
                        float3 _1785;
                        do
                        {
                            float3 _905 = float3(Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[0].z);
                            float3 _909 = float3(Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[1].z);
                            float3 _913 = float3(Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[2].z);
                            float3 _917 = float3(Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[3].z);
                            uint _919 = uint(Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[0].w);
                            bool _921 = Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[1].w != 0.0;
                            bool _923 = Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[2].w != 0.0;
                            float3 _933 = _905 - in.in_var_TEXCOORD3.xyz;
                            bool _935 = dot(_933, cross(_909 - _905, _917 - _905)) < 0.0;
                            bool _936 = !_921;
                            if (_935 && _936)
                            {
                                _1784 = float3(0.0);
                                _1785 = float3(0.0);
                                break;
                            }
                            float _942 = fast::clamp(dot(_248, _370), 0.0, 1.0);
                            float2 _947 = (float2(precise::max(_307, 0.0199999995529651641845703125), sqrt(1.0 - _942)) * 0.984375) + float2(0.0078125);
                            float4 _951 = LTCTex_1.sample(SampStateTrilinearClamp, _947, level(0.0));
                            float4 _955 = LTCTex_2.sample(SampStateTrilinearClamp, _947, level(0.0));
                            float3x3 _962 = float3x3(float3(_951.x, 0.0, _951.z), float3(0.0, 1.0, 0.0), float3(_951.y, 0.0, _951.w));
                            float3 _965 = fast::normalize(_370 - (_248 * _942));
                            float3 _966 = cross(_248, _965);
                            float3 _1774;
                            float3 _1775;
                            if (_919 == 1u)
                            {
                                float3x3 _1464 = float3x3(_965, _966, _248);
                                float3x3 _1465 = _1464 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1466 = _933 * _1465;
                                float3 _1467 = _909 - in.in_var_TEXCOORD3.xyz;
                                float3 _1468 = _1467 * _1465;
                                float3 _1469 = _913 - in.in_var_TEXCOORD3.xyz;
                                float3 _1471 = _917 - in.in_var_TEXCOORD3.xyz;
                                float3 _1472 = _1471 * _1465;
                                float3 _1515;
                                if (_923)
                                {
                                    float3 _1475 = _1468 - _1466;
                                    float3 _1476 = _1472 - _1466;
                                    float3 _1477 = cross(_1475, _1476);
                                    float _1478 = dot(_1477, _1477);
                                    float _1479 = dot(_1477, _1466);
                                    float3 _1483 = ((_1477 * _1479) / float3(_1478)) - _1466;
                                    float _1484 = dot(_1475, _1476);
                                    float _1486 = 1.0 / dot(_1475, _1475);
                                    float3 _1489 = _1476 - ((_1475 * _1484) * _1486);
                                    float _1492 = dot(_1489, _1483) / dot(_1489, _1489);
                                    float3 _1507 = float3(float2(0.125) + (float2((dot(_1475, _1483) * _1486) - ((_1484 * _1486) * _1492), _1492) * 0.75), _898);
                                    _1515 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1507.xy, uint(rint(_1507.z)), level(log(2048.0 * (abs(_1479) / powr(_1478, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1515 = float3(1.0);
                                }
                                float3 _1516 = fast::normalize(_1466);
                                float3 _1517 = fast::normalize(_1468);
                                float3 _1518 = fast::normalize(_1469 * _1465);
                                float3 _1519 = fast::normalize(_1472);
                                float _1520 = dot(_1516, _1517);
                                float _1521 = abs(_1520);
                                float _1529 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1521)) * _1521)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1521) * _1521));
                                float _1540 = dot(_1517, _1518);
                                float _1541 = abs(_1540);
                                float _1549 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1541)) * _1541)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1541) * _1541));
                                float _1561 = dot(_1518, _1519);
                                float _1562 = abs(_1561);
                                float _1570 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1562)) * _1562)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1562) * _1562));
                                float _1582 = dot(_1519, _1516);
                                float _1583 = abs(_1582);
                                float _1591 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1583)) * _1583)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1583) * _1583));
                                float3 _1602 = (((cross(_1516, _1517) * ((_1520 > 0.0) ? _1529 : ((0.5 * rsqrt(precise::max(1.0 - (_1520 * _1520), 1.0000000116860974230803549289703e-07))) - _1529))) + (cross(_1517, _1518) * ((_1540 > 0.0) ? _1549 : ((0.5 * rsqrt(precise::max(1.0 - (_1540 * _1540), 1.0000000116860974230803549289703e-07))) - _1549)))) + (cross(_1518, _1519) * ((_1561 > 0.0) ? _1570 : ((0.5 * rsqrt(precise::max(1.0 - (_1561 * _1561), 1.0000000116860974230803549289703e-07))) - _1570)))) + (cross(_1519, _1516) * ((_1582 > 0.0) ? _1591 : ((0.5 * rsqrt(precise::max(1.0 - (_1582 * _1582), 1.0000000116860974230803549289703e-07))) - _1591)));
                                float _1603 = length(_1602);
                                float _1604 = _1602.z;
                                float3x3 _1621 = _1464 * _962;
                                float3 _1622 = _933 * _1621;
                                float3 _1623 = _1467 * _1621;
                                float3 _1625 = _1471 * _1621;
                                float3 _1668;
                                if (_923)
                                {
                                    float3 _1628 = _1623 - _1622;
                                    float3 _1629 = _1625 - _1622;
                                    float3 _1630 = cross(_1628, _1629);
                                    float _1631 = dot(_1630, _1630);
                                    float _1632 = dot(_1630, _1622);
                                    float3 _1636 = ((_1630 * _1632) / float3(_1631)) - _1622;
                                    float _1637 = dot(_1628, _1629);
                                    float _1639 = 1.0 / dot(_1628, _1628);
                                    float3 _1642 = _1629 - ((_1628 * _1637) * _1639);
                                    float _1645 = dot(_1642, _1636) / dot(_1642, _1642);
                                    float3 _1660 = float3(float2(0.125) + (float2((dot(_1628, _1636) * _1639) - ((_1637 * _1639) * _1645), _1645) * 0.75), _898);
                                    _1668 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1660.xy, uint(rint(_1660.z)), level(log(2048.0 * (abs(_1632) / powr(_1631, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1668 = float3(1.0);
                                }
                                float3 _1669 = fast::normalize(_1622);
                                float3 _1670 = fast::normalize(_1623);
                                float3 _1671 = fast::normalize(_1469 * _1621);
                                float3 _1672 = fast::normalize(_1625);
                                float _1673 = dot(_1669, _1670);
                                float _1674 = abs(_1673);
                                float _1682 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1674)) * _1674)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1674) * _1674));
                                float _1693 = dot(_1670, _1671);
                                float _1694 = abs(_1693);
                                float _1702 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1694)) * _1694)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1694) * _1694));
                                float _1714 = dot(_1671, _1672);
                                float _1715 = abs(_1714);
                                float _1723 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1715)) * _1715)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1715) * _1715));
                                float _1735 = dot(_1672, _1669);
                                float _1736 = abs(_1735);
                                float _1744 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1736)) * _1736)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1736) * _1736));
                                float3 _1755 = (((cross(_1669, _1670) * ((_1673 > 0.0) ? _1682 : ((0.5 * rsqrt(precise::max(1.0 - (_1673 * _1673), 1.0000000116860974230803549289703e-07))) - _1682))) + (cross(_1670, _1671) * ((_1693 > 0.0) ? _1702 : ((0.5 * rsqrt(precise::max(1.0 - (_1693 * _1693), 1.0000000116860974230803549289703e-07))) - _1702)))) + (cross(_1671, _1672) * ((_1714 > 0.0) ? _1723 : ((0.5 * rsqrt(precise::max(1.0 - (_1714 * _1714), 1.0000000116860974230803549289703e-07))) - _1723)))) + (cross(_1672, _1669) * ((_1735 > 0.0) ? _1744 : ((0.5 * rsqrt(precise::max(1.0 - (_1735 * _1735), 1.0000000116860974230803549289703e-07))) - _1744)));
                                float _1756 = length(_1755);
                                float _1757 = _1755.z;
                                _1774 = float3(_1603 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_935 ? (-_1604) : _1604) / _1603) * 0.5) + 0.5, _1603) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1515;
                                _1775 = float3(_1756 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_935 ? (-_1757) : _1757) / _1756) * 0.5) + 0.5, _1756) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1668;
                            }
                            else
                            {
                                float3 _1462;
                                float3 _1463;
                                if (_919 == 2u)
                                {
                                    float3 _985;
                                    float3 _987;
                                    float3 _989;
                                    float3 _1224;
                                    do
                                    {
                                        float3x3 _978 = float3x3(_965, _966, _248);
                                        float3 _979 = _933 * _978;
                                        float3 _981 = (_909 - in.in_var_TEXCOORD3.xyz) * _978;
                                        float3 _983 = (_913 - in.in_var_TEXCOORD3.xyz) * _978;
                                        _985 = (_979 + _983) * 0.5;
                                        _987 = (_981 - _983) * 0.5;
                                        _989 = (_981 - _979) * 0.5;
                                        float3 _990 = _985 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _991 = _987 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _992 = _989 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _994 = dot(cross(_991, _992), _990);
                                        bool _995 = _994 < 9.9999999747524270787835121154785e-07;
                                        if (_936 && _995)
                                        {
                                            _1224 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_921 && _995) && (_994 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1224 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1005 = dot(_991, _991);
                                        float _1006 = dot(_992, _992);
                                        float _1007 = dot(_991, _992);
                                        float _1009 = _1005 * _1006;
                                        float _1062;
                                        float _1063;
                                        float3 _1064;
                                        float3 _1065;
                                        if ((abs(_1007) / sqrt(_1009)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1022 = _1005 + _1006;
                                            float _1027 = 2.0 * sqrt(((-_1007) * _1007) + _1009);
                                            float _1030 = 0.5 * sqrt(_1022 - _1027);
                                            float _1033 = 0.5 * sqrt(_1022 + _1027);
                                            float _1034 = _1030 + _1033;
                                            float _1035 = _1030 - _1033;
                                            float _1036 = _1034 * _1034;
                                            float _1037 = _1035 * _1035;
                                            float3 _1056;
                                            float3 _1057;
                                            if (_1005 > _1006)
                                            {
                                                float3 _1049 = _991 * _1007;
                                                _1056 = _1049 + (_992 * (_1037 - _1005));
                                                _1057 = _1049 + (_992 * (_1036 - _1005));
                                            }
                                            else
                                            {
                                                float3 _1042 = _992 * _1007;
                                                _1056 = _1042 + (_991 * (_1037 - _1006));
                                                _1057 = _1042 + (_991 * (_1036 - _1006));
                                            }
                                            _1062 = 1.0 / _1037;
                                            _1063 = 1.0 / _1036;
                                            _1064 = fast::normalize(_1056);
                                            _1065 = fast::normalize(_1057);
                                        }
                                        else
                                        {
                                            float _1016 = 1.0 / _1005;
                                            float _1017 = 1.0 / _1006;
                                            _1062 = _1017;
                                            _1063 = _1016;
                                            _1064 = _992 * sqrt(_1017);
                                            _1065 = _991 * sqrt(_1016);
                                        }
                                        float3 _1066 = cross(_1065, _1064);
                                        float3 _1072;
                                        if (dot(_990, _1066) < 0.0)
                                        {
                                            _1072 = _1066 * (-1.0);
                                        }
                                        else
                                        {
                                            _1072 = _1066;
                                        }
                                        float _1073 = dot(_1072, _990);
                                        float _1075 = dot(_1065, _990) / _1073;
                                        float _1077 = dot(_1064, _990) / _1073;
                                        float _1078 = _1073 * _1073;
                                        float _1079 = _1063 * _1078;
                                        float _1080 = _1062 * _1078;
                                        float _1081 = _1079 * _1080;
                                        float _1083 = 1.0 + (_1075 * _1075);
                                        float _1084 = _1077 * _1077;
                                        float4 _1094 = float4(_1081, ((_1081 * (_1083 + _1084)) - _1079) - _1080, (1.0 - (_1079 * _1083)) - (_1080 * (1.0 + _1084)), 1.0);
                                        float2 _1096 = _1094.yz * float2(0.3333333432674407958984375);
                                        float _1098 = _1096.y;
                                        float _1099 = _1096.x;
                                        float _1100 = -_1098;
                                        float _1102 = (_1100 * _1098) + _1099;
                                        float _1103 = -_1099;
                                        float _1105 = (_1103 * _1098) + _1081;
                                        float _1108 = dot(float2(_1098, _1103), float4(_1094.x, _1096.x, _1096.y, _1094.w).xy);
                                        float _1118 = sqrt(dot(float2(4.0 * _1102, -_1105), float3(_1102, _1105, _1108).zy));
                                        float _1121 = precise::atan2(_1118, -((((-2.0) * _1098) * _1102) + _1105)) * 0.3333333432674407958984375;
                                        float _1124 = 2.0 * sqrt(-_1102);
                                        float _1126 = _1124 * cos(_1121);
                                        float _1129 = _1124 * cos(_1121 + 2.0943334102630615234375);
                                        float _1134 = (((_1126 + _1129) > (2.0 * _1098)) ? _1126 : _1129) - _1098;
                                        float _1135 = -_1081;
                                        float _1137 = 2.0 * _1099;
                                        float _1143 = precise::atan2(_1081 * _1118, -((_1135 * _1105) + (_1137 * _1108))) * 0.3333333432674407958984375;
                                        float _1146 = 2.0 * sqrt(-_1108);
                                        float _1148 = _1146 * cos(_1143);
                                        float _1151 = _1146 * cos(_1143 + 2.0943334102630615234375);
                                        float _1155 = (((_1148 + _1151) < _1137) ? _1148 : _1151) + _1099;
                                        float _1158 = ((-_1134) * _1155) - _1135;
                                        float _1166 = _1135 / _1155;
                                        float _1167 = ((_1099 * _1158) - (_1098 * (_1134 * _1135))) / ((_1100 * _1158) + (_1099 * _1155));
                                        float3 _1168 = float3(_1166, _1167, _1134);
                                        float3 _1183;
                                        if ((_1166 < _1167) && (_1166 < _1134))
                                        {
                                            _1183 = _1168.yxz;
                                        }
                                        else
                                        {
                                            float3 _1181;
                                            if ((_1134 < _1166) && (_1134 < _1167))
                                            {
                                                _1181 = _1168.xzy;
                                            }
                                            else
                                            {
                                                _1181 = _1168;
                                            }
                                            _1183 = _1181;
                                        }
                                        float _1198 = -_1183.y;
                                        float _1200 = sqrt(_1198 / _1183.z);
                                        float _1202 = sqrt(_1198 / _1183.x);
                                        float _1210 = (_1200 * _1202) * rsqrt((1.0 + (_1200 * _1200)) * (1.0 + (_1202 * _1202)));
                                        _1224 = float3(_1210 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1079 * _1075) / (_1079 - _1183.y), (_1080 * _1077) / (_1080 - _1183.y), 1.0) * transpose(float3x3(_1065, _1064, _1072))).z * 0.5) + 0.5, _1210) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1461;
                                    do
                                    {
                                        float3 _1227 = _985 * _962;
                                        float3 _1228 = _987 * _962;
                                        float3 _1229 = _989 * _962;
                                        float _1231 = dot(cross(_1228, _1229), _1227);
                                        bool _1232 = _1231 < 9.9999999747524270787835121154785e-07;
                                        if (_936 && _1232)
                                        {
                                            _1461 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_921 && _1232) && (_1231 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1461 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1242 = dot(_1228, _1228);
                                        float _1243 = dot(_1229, _1229);
                                        float _1244 = dot(_1228, _1229);
                                        float _1246 = _1242 * _1243;
                                        float _1299;
                                        float _1300;
                                        float3 _1301;
                                        float3 _1302;
                                        if ((abs(_1244) / sqrt(_1246)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1259 = _1242 + _1243;
                                            float _1264 = 2.0 * sqrt(((-_1244) * _1244) + _1246);
                                            float _1267 = 0.5 * sqrt(_1259 - _1264);
                                            float _1270 = 0.5 * sqrt(_1259 + _1264);
                                            float _1271 = _1267 + _1270;
                                            float _1272 = _1267 - _1270;
                                            float _1273 = _1271 * _1271;
                                            float _1274 = _1272 * _1272;
                                            float3 _1293;
                                            float3 _1294;
                                            if (_1242 > _1243)
                                            {
                                                float3 _1286 = _1228 * _1244;
                                                _1293 = _1286 + (_1229 * (_1274 - _1242));
                                                _1294 = _1286 + (_1229 * (_1273 - _1242));
                                            }
                                            else
                                            {
                                                float3 _1279 = _1229 * _1244;
                                                _1293 = _1279 + (_1228 * (_1274 - _1243));
                                                _1294 = _1279 + (_1228 * (_1273 - _1243));
                                            }
                                            _1299 = 1.0 / _1274;
                                            _1300 = 1.0 / _1273;
                                            _1301 = fast::normalize(_1293);
                                            _1302 = fast::normalize(_1294);
                                        }
                                        else
                                        {
                                            float _1253 = 1.0 / _1242;
                                            float _1254 = 1.0 / _1243;
                                            _1299 = _1254;
                                            _1300 = _1253;
                                            _1301 = _1229 * sqrt(_1254);
                                            _1302 = _1228 * sqrt(_1253);
                                        }
                                        float3 _1303 = cross(_1302, _1301);
                                        float3 _1309;
                                        if (dot(_1227, _1303) < 0.0)
                                        {
                                            _1309 = _1303 * (-1.0);
                                        }
                                        else
                                        {
                                            _1309 = _1303;
                                        }
                                        float _1310 = dot(_1309, _1227);
                                        float _1312 = dot(_1302, _1227) / _1310;
                                        float _1314 = dot(_1301, _1227) / _1310;
                                        float _1315 = _1310 * _1310;
                                        float _1316 = _1300 * _1315;
                                        float _1317 = _1299 * _1315;
                                        float _1318 = _1316 * _1317;
                                        float _1320 = 1.0 + (_1312 * _1312);
                                        float _1321 = _1314 * _1314;
                                        float4 _1331 = float4(_1318, ((_1318 * (_1320 + _1321)) - _1316) - _1317, (1.0 - (_1316 * _1320)) - (_1317 * (1.0 + _1321)), 1.0);
                                        float2 _1333 = _1331.yz * float2(0.3333333432674407958984375);
                                        float _1337 = -_1333.y;
                                        float _1339 = (_1337 * _1333.y) + _1333.x;
                                        float _1340 = -_1333.x;
                                        float _1342 = (_1340 * _1333.y) + _1318;
                                        float _1345 = dot(float2(_1333.y, _1340), float4(_1331.x, _1333.x, _1333.y, _1331.w).xy);
                                        float _1355 = sqrt(dot(float2(4.0 * _1339, -_1342), float3(_1339, _1342, _1345).zy));
                                        float _1358 = precise::atan2(_1355, -((((-2.0) * _1333.y) * _1339) + _1342)) * 0.3333333432674407958984375;
                                        float _1361 = 2.0 * sqrt(-_1339);
                                        float _1363 = _1361 * cos(_1358);
                                        float _1366 = _1361 * cos(_1358 + 2.0943334102630615234375);
                                        float _1371 = (((_1363 + _1366) > (2.0 * _1333.y)) ? _1363 : _1366) - _1333.y;
                                        float _1372 = -_1318;
                                        float _1374 = 2.0 * _1333.x;
                                        float _1380 = precise::atan2(_1318 * _1355, -((_1372 * _1342) + (_1374 * _1345))) * 0.3333333432674407958984375;
                                        float _1383 = 2.0 * sqrt(-_1345);
                                        float _1385 = _1383 * cos(_1380);
                                        float _1388 = _1383 * cos(_1380 + 2.0943334102630615234375);
                                        float _1392 = (((_1385 + _1388) < _1374) ? _1385 : _1388) + _1333.x;
                                        float _1395 = ((-_1371) * _1392) - _1372;
                                        float _1403 = _1372 / _1392;
                                        float _1404 = ((_1333.x * _1395) - (_1333.y * (_1371 * _1372))) / ((_1337 * _1395) + (_1333.x * _1392));
                                        float3 _1405 = float3(_1403, _1404, _1371);
                                        float3 _1420;
                                        if ((_1403 < _1404) && (_1403 < _1371))
                                        {
                                            _1420 = _1405.yxz;
                                        }
                                        else
                                        {
                                            float3 _1418;
                                            if ((_1371 < _1403) && (_1371 < _1404))
                                            {
                                                _1418 = _1405.xzy;
                                            }
                                            else
                                            {
                                                _1418 = _1405;
                                            }
                                            _1420 = _1418;
                                        }
                                        float _1435 = -_1420.y;
                                        float _1437 = sqrt(_1435 / _1420.z);
                                        float _1439 = sqrt(_1435 / _1420.x);
                                        float _1447 = (_1437 * _1439) * rsqrt((1.0 + (_1437 * _1437)) * (1.0 + (_1439 * _1439)));
                                        _1461 = float3(_1447 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1316 * _1312) / (_1316 - _1420.y), (_1317 * _1314) / (_1317 - _1420.y), 1.0) * transpose(float3x3(_1302, _1301, _1309))).z * 0.5) + 0.5, _1447) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1462 = _1224;
                                    _1463 = _1461;
                                }
                                else
                                {
                                    _1462 = float3(0.0);
                                    _1463 = float3(0.0);
                                }
                                _1774 = _1462;
                                _1775 = _1463;
                            }
                            _1784 = _1774;
                            _1785 = _1775 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_675].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _248), 0.0, 1.0)) * _955.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _955.y));
                            break;
                        } while(false);
                        _1786 = _1784;
                        _1787 = _1785;
                    }
                    else
                    {
                        float3 _848 = fast::normalize(_263 + _699);
                        float3 _851 = float3(_842);
                        float3 _852 = float3(fast::clamp(dot(_263, _848), 0.0, 1.0));
                        float3 _856 = _282 + (((_852 * 2.0) * _852) * _268);
                        float _857 = _856.x;
                        float3 _858 = float3(1.0) - _851;
                        float _859 = _858.x;
                        float3 _870;
                        _870.x = (_851 * ((mix(1.0, _857, (((_859 * _859) * _859) * _859) * _859) * mix(1.0, _857, _300)) * _281)).x;
                        float _872 = fast::clamp(dot(_248, _848), 0.0, 1.0);
                        float _876 = (((_872 * _309) - _872) * _872) + 1.0;
                        _1786 = _870;
                        _1787 = (mix(PER_MATERIAL.MatSpecColor.xyz, _338, float3(powr(1.0 - fast::clamp(dot(_699, _848), 0.0, 1.0), 5.0))) * ((_309 / (_876 * _876)) * (0.5 / ((_842 * _323) + (_275 * sqrt(((((-_842) * _309) + _842) * _842) + _309)))))) * _842;
                    }
                    _1793 = _599 + (_1787 * _835);
                    _1794 = _601 + (_835 * _1786.x);
                }
                else
                {
                    _1793 = _599;
                    _1794 = _601;
                }
                _600 = _1793;
                _602 = _1794;
            }
            else
            {
                _600 = _599;
                _602 = _601;
            }
            _597 = _596;
            _604 = _603;
            int _1797;
            uint _1799;
            uint _1800;
            int _1796 = _605;
            for (;;)
            {
                if (_604 < 8u)
                {
                    _1797 = int(spvFindLSB(_597 & uint((_1796 < 31) ? (~((1 << ((_1796 + 1) & 31)) - 1)) : 0)));
                    if (_1797 >= 0)
                    {
                        _606 = _1797;
                        break;
                    }
                    _1800 = _604 + 1u;
                    _1799 = Fwd_TileLightMask._m0[_1800 + _368];
                    _1796 = _1797;
                    _597 = _1799;
                    _604 = _1800;
                    continue;
                }
                else
                {
                    _606 = _1796;
                    break;
                }
            }
            _596 = _597;
            _599 = _600;
            _601 = _602;
            _603 = _604;
            _605 = _606;
            continue;
        }
        float3 _617 = ((_601 * (((PER_MATERIAL.MatDifColor.xyz * _240.xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _599) + _210;
        float4 _618 = float4(_617.x, _617.y, _617.z, float4(0.0).w);
        _618.w = (PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * in.in_var_COLOR0.w;
        float _667 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1823;
        if (abs(_667) > 0.00999999977648258209228515625)
        {
            _1823 = (exp(_667 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _667;
        }
        else
        {
            _1823 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1824 = length(in.in_var_TEXCOORD3.xyz);
        float _1834 = fast::clamp((_1824 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1844 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1823 * (_1824 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1834 * (2.0 - _1834)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1848 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_168, _168, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1873 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1848 * (2.0 - _1848)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1824 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_369, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1844).xyz, _618.xyz, float3(fast::clamp(_1844, 0.0, 1.0)));
        _1875 = float4(_1873.x, _1873.y, _1873.z, _618.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1875;
    return out;
}

