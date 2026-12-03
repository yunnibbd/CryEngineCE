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
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texture2d<float> LTCTex_1 [[texture(5)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(6)]], texture2d_array<float> Fwd_SpotTexArray [[texture(7)]], texture2d<float> Fwd_RandomRotations [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(10)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1869;
    do
    {
        float3 _183 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _185 = dot(_183, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _209;
        if (_185)
        {
            float4 _194 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _195 = _194.xyz;
            _209 = _183 * precise::max((_195 * powr(precise::max(dot(_195, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _194.w, float3(0.0)).xyz;
        }
        else
        {
            _209 = _183;
        }
        if (_185 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1869 = float4(_209.x, _209.y, _209.z, float4(0.0).w);
            break;
        }
        float4 _231 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _233 = PER_MATERIAL.MatSpecColor.w * _231.x;
        float4 _239 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _245 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
        float2 _250 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _255 = _250 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _258 = int(_255.x);
        int _259 = int(_255.y);
        int3 _261 = int4(_258, _259, 0, 0).xyz;
        float3 _272 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_261.xy), uint(_261.z), 0).x);
        float3 _274 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _276 = fast::clamp(dot(_245, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _278 = 1.0 - precise::min(_233, 1.0);
        float _279 = _278 * _278;
        float3 _281 = fast::normalize(_274 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _285 = abs(dot(_245, _274));
        float _286 = _285 + 9.9999997473787516355514526367188e-06;
        float3 _287 = float3(_276);
        float3 _289 = float3(fast::clamp(dot(_274, _281), 0.0, 1.0));
        float _292 = mix(1.0, 0.662251651287078857421875, _279);
        float3 _293 = float3(0.5 * _279);
        float3 _297 = _293 + (((_289 * 2.0) * _289) * _279);
        float _298 = _297.x;
        float3 _299 = float3(1.0) - _287;
        float _300 = _299.x;
        float3 _306 = float3(1.0) - precise::max(float3(_286), float3(0.100000001490116119384765625));
        float _307 = _306.x;
        float _311 = (((_307 * _307) * _307) * _307) * _307;
        float _317 = 1.0 - _233;
        float _318 = _317 * _317;
        float _319 = precise::max(_318, 0.001000000047497451305389404296875);
        float _320 = _319 * _319;
        float _322 = fast::clamp(dot(_245, _281), 0.0, 1.0);
        float _326 = (((_322 * _320) - _322) * _322) + 1.0;
        float _334 = sqrt((((((-9.9999997473787516355514526367188e-06) - _285) * _320) + _286) * _286) + _320);
        float3 _349 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _363 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _365 = _363.x;
        uint _376 = ((uint(_250.y * float(_363.y)) * _365) + uint(_250.x * float(_365))) * 8u;
        float3 _377 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _378 = -_377;
        float _380 = 6.0 - (_233 * 6.0);
        float _382 = fast::clamp(dot(_378, _245), 0.0, 1.0);
        float4 _386 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_382, _233), level(0.0));
        float3 _389 = mix(_386.xxx, _386.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _392 = Fwd_RandomRotations.read(uint2(uint2(_255)), 0u);
        float _393 = _392.w;
        float _395 = fast::clamp(1.0 - _393, 0.0, 1.0);
        float _398 = fast::clamp(1.0 - (_393 * 1.5), 0.0, 1.0);
        float _399 = _395 * _395;
        float _401 = precise::max(_398 * _398, 0.300000011920928955078125);
        float _406 = fast::clamp((powr(_382 + _401, _233) - 1.0) + _401, 0.0, 1.0);
        float3 _410;
        float3 _413;
        _410 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _349, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _281), 0.0, 1.0), 5.0))) * ((_320 / (_326 * _326)) * (0.5 / ((_276 * _334) + (_286 * sqrt(((((-_276) * _320) + _276) * _276) + _320)))))) * _276) * _272;
        _413 = _272 * (_287 * ((mix(1.0, _298, (((_300 * _300) * _300) * _300) * _300) * mix(1.0, _298, _311)) * _292)).x;
        float3 _411;
        float3 _414;
        float _416;
        int _418;
        uint _420;
        uint _422;
        int _425;
        float _415 = 0.0;
        int _417 = -1;
        uint _419 = Fwd_TileLightMask._m0[_376];
        uint _421 = 0u;
        for (;;)
        {
            _425 = _417;
            _420 = _419;
            _422 = _421;
            int _426;
            uint _428;
            uint _429;
            for (;;)
            {
                if (_422 < 8u)
                {
                    _426 = int(spvFindLSB(_420 & uint((_425 < 31) ? (~((1 << ((_425 + 1) & 31)) - 1)) : 0)));
                    if (_426 >= 0)
                    {
                        _418 = _426;
                        break;
                    }
                    _429 = _422 + 1u;
                    _428 = Fwd_TileLightMask._m0[_429 + _376];
                    _425 = _426;
                    _420 = _428;
                    _422 = _429;
                    continue;
                }
                else
                {
                    _418 = _425;
                    break;
                }
            }
            uint _450 = uint(_418) + (_422 * 32u);
            int _453 = int(Fwd_TiledLightsShadeInfo._m0[_450].lightType);
            if ((_418 < 0) || (_453 > 4))
            {
                break;
            }
            if (((_453 == 1) && (_415 < 1.0)) && true)
            {
                float3 _476 = Fwd_TiledLightsShadeInfo._m0[_450].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _480 = dot(Fwd_TiledLightsShadeInfo._m0[_450].projectorMatrix[0u].xyz, _476);
                float _484 = dot(Fwd_TiledLightsShadeInfo._m0[_450].projectorMatrix[1u].xyz, _476);
                float _488 = dot(Fwd_TiledLightsShadeInfo._m0[_450].projectorMatrix[2u].xyz, _476);
                float3 _489 = float3(_480, _484, _488);
                float3 _600;
                float3 _601;
                float _602;
                if (((abs(_480) < 1.0) && (abs(_484) < 1.0)) && (abs(_488) < 1.0))
                {
                    float3 _500 = _489 * _489;
                    float3 _501 = _500.yzx;
                    float3 _502 = _500.zxy;
                    float3 _515 = (_489 * sqrt((float3(1.0) - ((_501 + _502) * 0.5)) + ((_501 * _502) * 0.3333333432674407958984375))) * 1.0;
                    float _521 = fast::clamp(fast::clamp(1.0 + dot(_515, -_515), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_450].attenuationParams)[1], 0.0, 1.0);
                    float _537 = (1.0 - _415) * (((_521 * _521) * (3.0 - (2.0 * _521))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_450].attenuationParams)[0]);
                    float _539 = float(Fwd_TiledLightsShadeInfo._m0[_450].resIndex & 65535u);
                    float4 _543 = float4(_245, _539);
                    float3 _553 = Fwd_TiledLightsShadeInfo._m0[_450].color.xyz * _537;
                    float3 _564 = fast::normalize(reflect(_377, _245));
                    float3 _570 = select((_476 + Fwd_TiledLightsShadeInfo._m0[_450].shadowMatrix[0u].xyz) / _564, (_476 + Fwd_TiledLightsShadeInfo._m0[_450].shadowMatrix[1u].xyz) / _564, _564 > float3(0.0));
                    float4 _583 = float4((-_476) + (_564 * precise::min(precise::min(_570.x, _570.y), _570.z)), _539);
                    float4 _587 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _583.xyz, uint(rint(_583.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_450].resIndex >> 24u) & 255u), _380)));
                    _600 = _410 + ((((float3(_587.xyz) * _389).xyz * _553) * _406) * Fwd_TiledLightsShadeInfo._m0[_450].color.w);
                    _601 = _413 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _543.xyz, uint(rint(_543.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_450].resIndex >> 16u) & 255u))).xyz).xyz * _553) * _399);
                    _602 = _415 + _537;
                }
                else
                {
                    _600 = _410;
                    _601 = _413;
                    _602 = _415;
                }
                _411 = _600;
                _414 = _601;
                _416 = _602;
            }
            else
            {
                _411 = _410;
                _414 = _413;
                _416 = _415;
            }
            _410 = _411;
            _413 = _414;
            _415 = _416;
            _417 = _418;
            _419 = _420;
            _421 = _422;
            continue;
        }
        float3 _606;
        float3 _608;
        _606 = _410;
        _608 = _413;
        uint _604;
        float3 _607;
        float3 _609;
        uint _611;
        int _613;
        uint _603 = _420;
        uint _610 = _422;
        int _612 = _418;
        for (;;)
        {
            if (_612 < 0)
            {
                break;
            }
            uint _673 = uint(_612) + (_610 * 32u);
            int _676 = int(Fwd_TiledLightsShadeInfo._m0[_673].lightType);
            float3 _687 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _688 = Fwd_TiledLightsShadeInfo._m0[_673].posRad.xyz - _687;
            float _691 = length(_688);
            if ((true && (_676 > 4)) && (_691 < Fwd_TiledLightsShadeInfo._m0[_673].posRad.w))
            {
                float3 _697 = fast::normalize(_688);
                float _706 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_673].posRad.w - _691) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_673].posRad.w), 0.0, 1.0);
                float _710 = 1.0 + (precise::max(_691 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_673].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_673].attenuationParams)[0]);
                float _713 = (_706 * _706) / (_710 * _710);
                float3 _714 = Fwd_TiledLightsShadeInfo._m0[_673].color.xyz * _713;
                float3 _811;
                bool _812;
                bool _813;
                if (_676 == 6)
                {
                    float3 _808;
                    bool _809;
                    bool _810;
                    if (_713 > 0.0)
                    {
                        float4 _772 = float4(_687, 1.0) * Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix;
                        float _773 = _772.w;
                        float2 _776 = _772.xy / float2(_773);
                        float _778 = _776.x;
                        float _779 = _776.y;
                        bool _785 = ((_773 < 0.0) || (precise::min(_778, _779) < 0.0)) || (precise::max(_778, _779) > 1.0);
                        float3 _802;
                        if (_785)
                        {
                            _802 = _714;
                        }
                        else
                        {
                            float3 _796 = float3(_778, _779, float(Fwd_TiledLightsShadeInfo._m0[_673].resIndex & 65535u));
                            _802 = _714 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _796.xy, uint(rint(_796.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_673].resIndex >> 16u) & 255u))).xxx;
                        }
                        _808 = _802;
                        _809 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_673].shadowParams)[0] > 0.0) ? true : false;
                        _810 = _785 ? true : false;
                    }
                    else
                    {
                        _808 = _714;
                        _809 = false;
                        _810 = false;
                    }
                    _811 = _808;
                    _812 = _809;
                    _813 = _810;
                }
                else
                {
                    bool _719 = _676 == 7;
                    bool _761;
                    if (_719)
                    {
                        float3 _722 = abs(_688);
                        float _723 = _722.x;
                        float _724 = _722.y;
                        float _726 = _722.z;
                        _761 = Fwd_TiledLightsShadeInfo._m0[_673].resIndex != uint((((int(_723 > _724) * int(_723 > _726)) * int(_688.x == _723)) + ((int(_723 <= _724) * int(_724 > _726)) * (2 + int(_688.y == _724)))) + ((int(_723 <= _726) * int(_724 <= _726)) * (4 + int(_688.z == _726))));
                    }
                    else
                    {
                        _761 = false;
                    }
                    _811 = _714;
                    _812 = _719 ? true : false;
                    _813 = _761;
                }
                float3 _1787;
                float3 _1788;
                if (!_813)
                {
                    float _828;
                    if (_812)
                    {
                        uint3 _823 = uint3(int3(_258, _259, int(Fwd_TiledLightsShadeInfo._m0[_673].shadowMaskIndex)));
                        _828 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_823.xy), uint(_823.z), 0u)).x;
                    }
                    else
                    {
                        _828 = 1.0;
                    }
                    float3 _829 = _811 * _828;
                    float _836 = fast::clamp(dot(_245, _697), 0.0, 1.0);
                    float3 _1780;
                    float3 _1781;
                    if (_676 == 8)
                    {
                        float _892 = float(Fwd_TiledLightsShadeInfo._m0[_673].resIndex & 65535u);
                        float3 _1778;
                        float3 _1779;
                        do
                        {
                            float3 _899 = float3(Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[0].z);
                            float3 _903 = float3(Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[1].z);
                            float3 _907 = float3(Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[2].z);
                            float3 _911 = float3(Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[3].z);
                            uint _913 = uint(Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[0].w);
                            bool _915 = Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[1].w != 0.0;
                            bool _917 = Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[2].w != 0.0;
                            float3 _927 = _899 - in.in_var_TEXCOORD3.xyz;
                            bool _929 = dot(_927, cross(_903 - _899, _911 - _899)) < 0.0;
                            bool _930 = !_915;
                            if (_929 && _930)
                            {
                                _1778 = float3(0.0);
                                _1779 = float3(0.0);
                                break;
                            }
                            float _936 = fast::clamp(dot(_245, _378), 0.0, 1.0);
                            float2 _941 = (float2(precise::max(_318, 0.0199999995529651641845703125), sqrt(1.0 - _936)) * 0.984375) + float2(0.0078125);
                            float4 _945 = LTCTex_1.sample(SampStateTrilinearClamp, _941, level(0.0));
                            float4 _949 = LTCTex_2.sample(SampStateTrilinearClamp, _941, level(0.0));
                            float3x3 _956 = float3x3(float3(_945.x, 0.0, _945.z), float3(0.0, 1.0, 0.0), float3(_945.y, 0.0, _945.w));
                            float3 _959 = fast::normalize(_378 - (_245 * _936));
                            float3 _960 = cross(_245, _959);
                            float3 _1768;
                            float3 _1769;
                            if (_913 == 1u)
                            {
                                float3x3 _1458 = float3x3(_959, _960, _245);
                                float3x3 _1459 = _1458 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1460 = _927 * _1459;
                                float3 _1461 = _903 - in.in_var_TEXCOORD3.xyz;
                                float3 _1462 = _1461 * _1459;
                                float3 _1463 = _907 - in.in_var_TEXCOORD3.xyz;
                                float3 _1465 = _911 - in.in_var_TEXCOORD3.xyz;
                                float3 _1466 = _1465 * _1459;
                                float3 _1509;
                                if (_917)
                                {
                                    float3 _1469 = _1462 - _1460;
                                    float3 _1470 = _1466 - _1460;
                                    float3 _1471 = cross(_1469, _1470);
                                    float _1472 = dot(_1471, _1471);
                                    float _1473 = dot(_1471, _1460);
                                    float3 _1477 = ((_1471 * _1473) / float3(_1472)) - _1460;
                                    float _1478 = dot(_1469, _1470);
                                    float _1480 = 1.0 / dot(_1469, _1469);
                                    float3 _1483 = _1470 - ((_1469 * _1478) * _1480);
                                    float _1486 = dot(_1483, _1477) / dot(_1483, _1483);
                                    float3 _1501 = float3(float2(0.125) + (float2((dot(_1469, _1477) * _1480) - ((_1478 * _1480) * _1486), _1486) * 0.75), _892);
                                    _1509 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1501.xy, uint(rint(_1501.z)), level(log(2048.0 * (abs(_1473) / powr(_1472, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1509 = float3(1.0);
                                }
                                float3 _1510 = fast::normalize(_1460);
                                float3 _1511 = fast::normalize(_1462);
                                float3 _1512 = fast::normalize(_1463 * _1459);
                                float3 _1513 = fast::normalize(_1466);
                                float _1514 = dot(_1510, _1511);
                                float _1515 = abs(_1514);
                                float _1523 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1515)) * _1515)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1515) * _1515));
                                float _1534 = dot(_1511, _1512);
                                float _1535 = abs(_1534);
                                float _1543 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1535)) * _1535)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1535) * _1535));
                                float _1555 = dot(_1512, _1513);
                                float _1556 = abs(_1555);
                                float _1564 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1556)) * _1556)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1556) * _1556));
                                float _1576 = dot(_1513, _1510);
                                float _1577 = abs(_1576);
                                float _1585 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1577)) * _1577)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1577) * _1577));
                                float3 _1596 = (((cross(_1510, _1511) * ((_1514 > 0.0) ? _1523 : ((0.5 * rsqrt(precise::max(1.0 - (_1514 * _1514), 1.0000000116860974230803549289703e-07))) - _1523))) + (cross(_1511, _1512) * ((_1534 > 0.0) ? _1543 : ((0.5 * rsqrt(precise::max(1.0 - (_1534 * _1534), 1.0000000116860974230803549289703e-07))) - _1543)))) + (cross(_1512, _1513) * ((_1555 > 0.0) ? _1564 : ((0.5 * rsqrt(precise::max(1.0 - (_1555 * _1555), 1.0000000116860974230803549289703e-07))) - _1564)))) + (cross(_1513, _1510) * ((_1576 > 0.0) ? _1585 : ((0.5 * rsqrt(precise::max(1.0 - (_1576 * _1576), 1.0000000116860974230803549289703e-07))) - _1585)));
                                float _1597 = length(_1596);
                                float _1598 = _1596.z;
                                float3x3 _1615 = _1458 * _956;
                                float3 _1616 = _927 * _1615;
                                float3 _1617 = _1461 * _1615;
                                float3 _1619 = _1465 * _1615;
                                float3 _1662;
                                if (_917)
                                {
                                    float3 _1622 = _1617 - _1616;
                                    float3 _1623 = _1619 - _1616;
                                    float3 _1624 = cross(_1622, _1623);
                                    float _1625 = dot(_1624, _1624);
                                    float _1626 = dot(_1624, _1616);
                                    float3 _1630 = ((_1624 * _1626) / float3(_1625)) - _1616;
                                    float _1631 = dot(_1622, _1623);
                                    float _1633 = 1.0 / dot(_1622, _1622);
                                    float3 _1636 = _1623 - ((_1622 * _1631) * _1633);
                                    float _1639 = dot(_1636, _1630) / dot(_1636, _1636);
                                    float3 _1654 = float3(float2(0.125) + (float2((dot(_1622, _1630) * _1633) - ((_1631 * _1633) * _1639), _1639) * 0.75), _892);
                                    _1662 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1654.xy, uint(rint(_1654.z)), level(log(2048.0 * (abs(_1626) / powr(_1625, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1662 = float3(1.0);
                                }
                                float3 _1663 = fast::normalize(_1616);
                                float3 _1664 = fast::normalize(_1617);
                                float3 _1665 = fast::normalize(_1463 * _1615);
                                float3 _1666 = fast::normalize(_1619);
                                float _1667 = dot(_1663, _1664);
                                float _1668 = abs(_1667);
                                float _1676 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1668)) * _1668)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1668) * _1668));
                                float _1687 = dot(_1664, _1665);
                                float _1688 = abs(_1687);
                                float _1696 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1688)) * _1688)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1688) * _1688));
                                float _1708 = dot(_1665, _1666);
                                float _1709 = abs(_1708);
                                float _1717 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1709)) * _1709)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1709) * _1709));
                                float _1729 = dot(_1666, _1663);
                                float _1730 = abs(_1729);
                                float _1738 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1730)) * _1730)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1730) * _1730));
                                float3 _1749 = (((cross(_1663, _1664) * ((_1667 > 0.0) ? _1676 : ((0.5 * rsqrt(precise::max(1.0 - (_1667 * _1667), 1.0000000116860974230803549289703e-07))) - _1676))) + (cross(_1664, _1665) * ((_1687 > 0.0) ? _1696 : ((0.5 * rsqrt(precise::max(1.0 - (_1687 * _1687), 1.0000000116860974230803549289703e-07))) - _1696)))) + (cross(_1665, _1666) * ((_1708 > 0.0) ? _1717 : ((0.5 * rsqrt(precise::max(1.0 - (_1708 * _1708), 1.0000000116860974230803549289703e-07))) - _1717)))) + (cross(_1666, _1663) * ((_1729 > 0.0) ? _1738 : ((0.5 * rsqrt(precise::max(1.0 - (_1729 * _1729), 1.0000000116860974230803549289703e-07))) - _1738)));
                                float _1750 = length(_1749);
                                float _1751 = _1749.z;
                                _1768 = float3(_1597 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_929 ? (-_1598) : _1598) / _1597) * 0.5) + 0.5, _1597) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1509;
                                _1769 = float3(_1750 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_929 ? (-_1751) : _1751) / _1750) * 0.5) + 0.5, _1750) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1662;
                            }
                            else
                            {
                                float3 _1456;
                                float3 _1457;
                                if (_913 == 2u)
                                {
                                    float3 _979;
                                    float3 _981;
                                    float3 _983;
                                    float3 _1218;
                                    do
                                    {
                                        float3x3 _972 = float3x3(_959, _960, _245);
                                        float3 _973 = _927 * _972;
                                        float3 _975 = (_903 - in.in_var_TEXCOORD3.xyz) * _972;
                                        float3 _977 = (_907 - in.in_var_TEXCOORD3.xyz) * _972;
                                        _979 = (_973 + _977) * 0.5;
                                        _981 = (_975 - _977) * 0.5;
                                        _983 = (_975 - _973) * 0.5;
                                        float3 _984 = _979 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _985 = _981 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _986 = _983 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _988 = dot(cross(_985, _986), _984);
                                        bool _989 = _988 < 9.9999999747524270787835121154785e-07;
                                        if (_930 && _989)
                                        {
                                            _1218 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_915 && _989) && (_988 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1218 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _999 = dot(_985, _985);
                                        float _1000 = dot(_986, _986);
                                        float _1001 = dot(_985, _986);
                                        float _1003 = _999 * _1000;
                                        float _1056;
                                        float _1057;
                                        float3 _1058;
                                        float3 _1059;
                                        if ((abs(_1001) / sqrt(_1003)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1016 = _999 + _1000;
                                            float _1021 = 2.0 * sqrt(((-_1001) * _1001) + _1003);
                                            float _1024 = 0.5 * sqrt(_1016 - _1021);
                                            float _1027 = 0.5 * sqrt(_1016 + _1021);
                                            float _1028 = _1024 + _1027;
                                            float _1029 = _1024 - _1027;
                                            float _1030 = _1028 * _1028;
                                            float _1031 = _1029 * _1029;
                                            float3 _1050;
                                            float3 _1051;
                                            if (_999 > _1000)
                                            {
                                                float3 _1043 = _985 * _1001;
                                                _1050 = _1043 + (_986 * (_1031 - _999));
                                                _1051 = _1043 + (_986 * (_1030 - _999));
                                            }
                                            else
                                            {
                                                float3 _1036 = _986 * _1001;
                                                _1050 = _1036 + (_985 * (_1031 - _1000));
                                                _1051 = _1036 + (_985 * (_1030 - _1000));
                                            }
                                            _1056 = 1.0 / _1031;
                                            _1057 = 1.0 / _1030;
                                            _1058 = fast::normalize(_1050);
                                            _1059 = fast::normalize(_1051);
                                        }
                                        else
                                        {
                                            float _1010 = 1.0 / _999;
                                            float _1011 = 1.0 / _1000;
                                            _1056 = _1011;
                                            _1057 = _1010;
                                            _1058 = _986 * sqrt(_1011);
                                            _1059 = _985 * sqrt(_1010);
                                        }
                                        float3 _1060 = cross(_1059, _1058);
                                        float3 _1066;
                                        if (dot(_984, _1060) < 0.0)
                                        {
                                            _1066 = _1060 * (-1.0);
                                        }
                                        else
                                        {
                                            _1066 = _1060;
                                        }
                                        float _1067 = dot(_1066, _984);
                                        float _1069 = dot(_1059, _984) / _1067;
                                        float _1071 = dot(_1058, _984) / _1067;
                                        float _1072 = _1067 * _1067;
                                        float _1073 = _1057 * _1072;
                                        float _1074 = _1056 * _1072;
                                        float _1075 = _1073 * _1074;
                                        float _1077 = 1.0 + (_1069 * _1069);
                                        float _1078 = _1071 * _1071;
                                        float4 _1088 = float4(_1075, ((_1075 * (_1077 + _1078)) - _1073) - _1074, (1.0 - (_1073 * _1077)) - (_1074 * (1.0 + _1078)), 1.0);
                                        float2 _1090 = _1088.yz * float2(0.3333333432674407958984375);
                                        float _1092 = _1090.y;
                                        float _1093 = _1090.x;
                                        float _1094 = -_1092;
                                        float _1096 = (_1094 * _1092) + _1093;
                                        float _1097 = -_1093;
                                        float _1099 = (_1097 * _1092) + _1075;
                                        float _1102 = dot(float2(_1092, _1097), float4(_1088.x, _1090.x, _1090.y, _1088.w).xy);
                                        float _1112 = sqrt(dot(float2(4.0 * _1096, -_1099), float3(_1096, _1099, _1102).zy));
                                        float _1115 = precise::atan2(_1112, -((((-2.0) * _1092) * _1096) + _1099)) * 0.3333333432674407958984375;
                                        float _1118 = 2.0 * sqrt(-_1096);
                                        float _1120 = _1118 * cos(_1115);
                                        float _1123 = _1118 * cos(_1115 + 2.0943334102630615234375);
                                        float _1128 = (((_1120 + _1123) > (2.0 * _1092)) ? _1120 : _1123) - _1092;
                                        float _1129 = -_1075;
                                        float _1131 = 2.0 * _1093;
                                        float _1137 = precise::atan2(_1075 * _1112, -((_1129 * _1099) + (_1131 * _1102))) * 0.3333333432674407958984375;
                                        float _1140 = 2.0 * sqrt(-_1102);
                                        float _1142 = _1140 * cos(_1137);
                                        float _1145 = _1140 * cos(_1137 + 2.0943334102630615234375);
                                        float _1149 = (((_1142 + _1145) < _1131) ? _1142 : _1145) + _1093;
                                        float _1152 = ((-_1128) * _1149) - _1129;
                                        float _1160 = _1129 / _1149;
                                        float _1161 = ((_1093 * _1152) - (_1092 * (_1128 * _1129))) / ((_1094 * _1152) + (_1093 * _1149));
                                        float3 _1162 = float3(_1160, _1161, _1128);
                                        float3 _1177;
                                        if ((_1160 < _1161) && (_1160 < _1128))
                                        {
                                            _1177 = _1162.yxz;
                                        }
                                        else
                                        {
                                            float3 _1175;
                                            if ((_1128 < _1160) && (_1128 < _1161))
                                            {
                                                _1175 = _1162.xzy;
                                            }
                                            else
                                            {
                                                _1175 = _1162;
                                            }
                                            _1177 = _1175;
                                        }
                                        float _1192 = -_1177.y;
                                        float _1194 = sqrt(_1192 / _1177.z);
                                        float _1196 = sqrt(_1192 / _1177.x);
                                        float _1204 = (_1194 * _1196) * rsqrt((1.0 + (_1194 * _1194)) * (1.0 + (_1196 * _1196)));
                                        _1218 = float3(_1204 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1073 * _1069) / (_1073 - _1177.y), (_1074 * _1071) / (_1074 - _1177.y), 1.0) * transpose(float3x3(_1059, _1058, _1066))).z * 0.5) + 0.5, _1204) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1455;
                                    do
                                    {
                                        float3 _1221 = _979 * _956;
                                        float3 _1222 = _981 * _956;
                                        float3 _1223 = _983 * _956;
                                        float _1225 = dot(cross(_1222, _1223), _1221);
                                        bool _1226 = _1225 < 9.9999999747524270787835121154785e-07;
                                        if (_930 && _1226)
                                        {
                                            _1455 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_915 && _1226) && (_1225 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1455 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1236 = dot(_1222, _1222);
                                        float _1237 = dot(_1223, _1223);
                                        float _1238 = dot(_1222, _1223);
                                        float _1240 = _1236 * _1237;
                                        float _1293;
                                        float _1294;
                                        float3 _1295;
                                        float3 _1296;
                                        if ((abs(_1238) / sqrt(_1240)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1253 = _1236 + _1237;
                                            float _1258 = 2.0 * sqrt(((-_1238) * _1238) + _1240);
                                            float _1261 = 0.5 * sqrt(_1253 - _1258);
                                            float _1264 = 0.5 * sqrt(_1253 + _1258);
                                            float _1265 = _1261 + _1264;
                                            float _1266 = _1261 - _1264;
                                            float _1267 = _1265 * _1265;
                                            float _1268 = _1266 * _1266;
                                            float3 _1287;
                                            float3 _1288;
                                            if (_1236 > _1237)
                                            {
                                                float3 _1280 = _1222 * _1238;
                                                _1287 = _1280 + (_1223 * (_1268 - _1236));
                                                _1288 = _1280 + (_1223 * (_1267 - _1236));
                                            }
                                            else
                                            {
                                                float3 _1273 = _1223 * _1238;
                                                _1287 = _1273 + (_1222 * (_1268 - _1237));
                                                _1288 = _1273 + (_1222 * (_1267 - _1237));
                                            }
                                            _1293 = 1.0 / _1268;
                                            _1294 = 1.0 / _1267;
                                            _1295 = fast::normalize(_1287);
                                            _1296 = fast::normalize(_1288);
                                        }
                                        else
                                        {
                                            float _1247 = 1.0 / _1236;
                                            float _1248 = 1.0 / _1237;
                                            _1293 = _1248;
                                            _1294 = _1247;
                                            _1295 = _1223 * sqrt(_1248);
                                            _1296 = _1222 * sqrt(_1247);
                                        }
                                        float3 _1297 = cross(_1296, _1295);
                                        float3 _1303;
                                        if (dot(_1221, _1297) < 0.0)
                                        {
                                            _1303 = _1297 * (-1.0);
                                        }
                                        else
                                        {
                                            _1303 = _1297;
                                        }
                                        float _1304 = dot(_1303, _1221);
                                        float _1306 = dot(_1296, _1221) / _1304;
                                        float _1308 = dot(_1295, _1221) / _1304;
                                        float _1309 = _1304 * _1304;
                                        float _1310 = _1294 * _1309;
                                        float _1311 = _1293 * _1309;
                                        float _1312 = _1310 * _1311;
                                        float _1314 = 1.0 + (_1306 * _1306);
                                        float _1315 = _1308 * _1308;
                                        float4 _1325 = float4(_1312, ((_1312 * (_1314 + _1315)) - _1310) - _1311, (1.0 - (_1310 * _1314)) - (_1311 * (1.0 + _1315)), 1.0);
                                        float2 _1327 = _1325.yz * float2(0.3333333432674407958984375);
                                        float _1331 = -_1327.y;
                                        float _1333 = (_1331 * _1327.y) + _1327.x;
                                        float _1334 = -_1327.x;
                                        float _1336 = (_1334 * _1327.y) + _1312;
                                        float _1339 = dot(float2(_1327.y, _1334), float4(_1325.x, _1327.x, _1327.y, _1325.w).xy);
                                        float _1349 = sqrt(dot(float2(4.0 * _1333, -_1336), float3(_1333, _1336, _1339).zy));
                                        float _1352 = precise::atan2(_1349, -((((-2.0) * _1327.y) * _1333) + _1336)) * 0.3333333432674407958984375;
                                        float _1355 = 2.0 * sqrt(-_1333);
                                        float _1357 = _1355 * cos(_1352);
                                        float _1360 = _1355 * cos(_1352 + 2.0943334102630615234375);
                                        float _1365 = (((_1357 + _1360) > (2.0 * _1327.y)) ? _1357 : _1360) - _1327.y;
                                        float _1366 = -_1312;
                                        float _1368 = 2.0 * _1327.x;
                                        float _1374 = precise::atan2(_1312 * _1349, -((_1366 * _1336) + (_1368 * _1339))) * 0.3333333432674407958984375;
                                        float _1377 = 2.0 * sqrt(-_1339);
                                        float _1379 = _1377 * cos(_1374);
                                        float _1382 = _1377 * cos(_1374 + 2.0943334102630615234375);
                                        float _1386 = (((_1379 + _1382) < _1368) ? _1379 : _1382) + _1327.x;
                                        float _1389 = ((-_1365) * _1386) - _1366;
                                        float _1397 = _1366 / _1386;
                                        float _1398 = ((_1327.x * _1389) - (_1327.y * (_1365 * _1366))) / ((_1331 * _1389) + (_1327.x * _1386));
                                        float3 _1399 = float3(_1397, _1398, _1365);
                                        float3 _1414;
                                        if ((_1397 < _1398) && (_1397 < _1365))
                                        {
                                            _1414 = _1399.yxz;
                                        }
                                        else
                                        {
                                            float3 _1412;
                                            if ((_1365 < _1397) && (_1365 < _1398))
                                            {
                                                _1412 = _1399.xzy;
                                            }
                                            else
                                            {
                                                _1412 = _1399;
                                            }
                                            _1414 = _1412;
                                        }
                                        float _1429 = -_1414.y;
                                        float _1431 = sqrt(_1429 / _1414.z);
                                        float _1433 = sqrt(_1429 / _1414.x);
                                        float _1441 = (_1431 * _1433) * rsqrt((1.0 + (_1431 * _1431)) * (1.0 + (_1433 * _1433)));
                                        _1455 = float3(_1441 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1310 * _1306) / (_1310 - _1414.y), (_1311 * _1308) / (_1311 - _1414.y), 1.0) * transpose(float3x3(_1296, _1295, _1303))).z * 0.5) + 0.5, _1441) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1456 = _1218;
                                    _1457 = _1455;
                                }
                                else
                                {
                                    _1456 = float3(0.0);
                                    _1457 = float3(0.0);
                                }
                                _1768 = _1456;
                                _1769 = _1457;
                            }
                            _1778 = _1768;
                            _1779 = _1769 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_673].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _245), 0.0, 1.0)) * _949.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _949.y));
                            break;
                        } while(false);
                        _1780 = _1778;
                        _1781 = _1779;
                    }
                    else
                    {
                        float3 _842 = fast::normalize(_274 + _697);
                        float3 _845 = float3(_836);
                        float3 _846 = float3(fast::clamp(dot(_274, _842), 0.0, 1.0));
                        float3 _850 = _293 + (((_846 * 2.0) * _846) * _279);
                        float _851 = _850.x;
                        float3 _852 = float3(1.0) - _845;
                        float _853 = _852.x;
                        float3 _864;
                        _864.x = (_845 * ((mix(1.0, _851, (((_853 * _853) * _853) * _853) * _853) * mix(1.0, _851, _311)) * _292)).x;
                        float _866 = fast::clamp(dot(_245, _842), 0.0, 1.0);
                        float _870 = (((_866 * _320) - _866) * _866) + 1.0;
                        _1780 = _864;
                        _1781 = (mix(PER_MATERIAL.MatSpecColor.xyz, _349, float3(powr(1.0 - fast::clamp(dot(_697, _842), 0.0, 1.0), 5.0))) * ((_320 / (_870 * _870)) * (0.5 / ((_836 * _334) + (_286 * sqrt(((((-_836) * _320) + _836) * _836) + _320)))))) * _836;
                    }
                    _1787 = _606 + (_1781 * _829);
                    _1788 = _608 + (_829 * _1780.x);
                }
                else
                {
                    _1787 = _606;
                    _1788 = _608;
                }
                _607 = _1787;
                _609 = _1788;
            }
            else
            {
                _607 = _606;
                _609 = _608;
            }
            _604 = _603;
            _611 = _610;
            int _1791;
            uint _1793;
            uint _1794;
            int _1790 = _612;
            for (;;)
            {
                if (_611 < 8u)
                {
                    _1791 = int(spvFindLSB(_604 & uint((_1790 < 31) ? (~((1 << ((_1790 + 1) & 31)) - 1)) : 0)));
                    if (_1791 >= 0)
                    {
                        _613 = _1791;
                        break;
                    }
                    _1794 = _611 + 1u;
                    _1793 = Fwd_TileLightMask._m0[_1794 + _376];
                    _1790 = _1791;
                    _604 = _1793;
                    _611 = _1794;
                    continue;
                }
                else
                {
                    _613 = _1790;
                    break;
                }
            }
            _603 = _604;
            _606 = _607;
            _608 = _609;
            _610 = _611;
            _612 = _613;
            continue;
        }
        float3 _624 = ((_608 * ((PER_MATERIAL.MatDifColor.xyz * _239.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _606) + _209;
        float4 _625 = float4(_624.x, _624.y, _624.z, float4(0.0).w);
        _625.w = 1.0;
        float _665 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1817;
        if (abs(_665) > 0.00999999977648258209228515625)
        {
            _1817 = (exp(_665 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _665;
        }
        else
        {
            _1817 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1818 = length(in.in_var_TEXCOORD3.xyz);
        float _1828 = fast::clamp((_1818 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1838 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1817 * (_1818 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1828 * (2.0 - _1828)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1842 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_168, _168, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1867 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1842 * (2.0 - _1842)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1818 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_377, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1838).xyz, _625.xyz, float3(fast::clamp(_1838, 0.0, 1.0)));
        _1869 = float4(_1867.x, _1867.y, _1867.z, _625.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1869;
    return out;
}

