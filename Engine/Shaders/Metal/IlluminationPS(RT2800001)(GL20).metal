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

constant float3 _168 = {};
constant float3 _169 = {};
constant float _170 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1884;
    do
    {
        float3 _185 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _187 = dot(_185, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _211;
        if (_187)
        {
            float4 _196 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _197 = _196.xyz;
            _211 = _185 * precise::max((_197 * powr(precise::max(dot(_197, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _196.w, float3(0.0)).xyz;
        }
        else
        {
            _211 = _185;
        }
        if (_187 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1884 = float4(_211.x, _211.y, _211.z, float4(0.0).w);
            break;
        }
        float4 _230 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _231 = float3(_230.y, _230.x, _168.z);
        float2 _232 = _230.yx;
        _231.z = sqrt(fast::clamp(1.0 + dot(_232, -_232), 0.0, 1.0));
        float4 _245 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _247 = PER_MATERIAL.MatSpecColor.w * _245.x;
        float4 _253 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _260 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _231);
        float2 _265 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _270 = _265 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _273 = int(_270.x);
        int _274 = int(_270.y);
        int3 _276 = int4(_273, _274, 0, 0).xyz;
        float3 _287 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_276.xy), uint(_276.z), 0).x);
        float3 _289 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _291 = fast::clamp(dot(_260, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _293 = 1.0 - precise::min(_247, 1.0);
        float _294 = _293 * _293;
        float3 _296 = fast::normalize(_289 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _300 = abs(dot(_260, _289));
        float _301 = _300 + 9.9999997473787516355514526367188e-06;
        float3 _302 = float3(_291);
        float3 _304 = float3(fast::clamp(dot(_289, _296), 0.0, 1.0));
        float _307 = mix(1.0, 0.662251651287078857421875, _294);
        float3 _308 = float3(0.5 * _294);
        float3 _312 = _308 + (((_304 * 2.0) * _304) * _294);
        float _313 = _312.x;
        float3 _314 = float3(1.0) - _302;
        float _315 = _314.x;
        float3 _321 = float3(1.0) - precise::max(float3(_301), float3(0.100000001490116119384765625));
        float _322 = _321.x;
        float _326 = (((_322 * _322) * _322) * _322) * _322;
        float _332 = 1.0 - _247;
        float _333 = _332 * _332;
        float _334 = precise::max(_333, 0.001000000047497451305389404296875);
        float _335 = _334 * _334;
        float _337 = fast::clamp(dot(_260, _296), 0.0, 1.0);
        float _341 = (((_337 * _335) - _337) * _337) + 1.0;
        float _349 = sqrt((((((-9.9999997473787516355514526367188e-06) - _300) * _335) + _301) * _301) + _335);
        float3 _364 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _378 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _380 = _378.x;
        uint _391 = ((uint(_265.y * float(_378.y)) * _380) + uint(_265.x * float(_380))) * 8u;
        float3 _392 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _393 = -_392;
        float _395 = 6.0 - (_247 * 6.0);
        float _397 = fast::clamp(dot(_393, _260), 0.0, 1.0);
        float4 _401 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_397, _247), level(0.0));
        float3 _404 = mix(_401.xxx, _401.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _407 = Fwd_RandomRotations.read(uint2(uint2(_270)), 0u);
        float _408 = _407.w;
        float _410 = fast::clamp(1.0 - _408, 0.0, 1.0);
        float _413 = fast::clamp(1.0 - (_408 * 1.5), 0.0, 1.0);
        float _414 = _410 * _410;
        float _416 = precise::max(_413 * _413, 0.300000011920928955078125);
        float _421 = fast::clamp((powr(_397 + _416, _247) - 1.0) + _416, 0.0, 1.0);
        float3 _425;
        float3 _428;
        _425 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _364, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _296), 0.0, 1.0), 5.0))) * ((_335 / (_341 * _341)) * (0.5 / ((_291 * _349) + (_301 * sqrt(((((-_291) * _335) + _291) * _291) + _335)))))) * _291) * _287;
        _428 = _287 * (_302 * ((mix(1.0, _313, (((_315 * _315) * _315) * _315) * _315) * mix(1.0, _313, _326)) * _307)).x;
        float3 _426;
        float3 _429;
        float _431;
        int _433;
        uint _435;
        uint _437;
        int _440;
        float _430 = 0.0;
        int _432 = -1;
        uint _434 = Fwd_TileLightMask._m0[_391];
        uint _436 = 0u;
        for (;;)
        {
            _440 = _432;
            _435 = _434;
            _437 = _436;
            int _441;
            uint _443;
            uint _444;
            for (;;)
            {
                if (_437 < 8u)
                {
                    _441 = int(spvFindLSB(_435 & uint((_440 < 31) ? (~((1 << ((_440 + 1) & 31)) - 1)) : 0)));
                    if (_441 >= 0)
                    {
                        _433 = _441;
                        break;
                    }
                    _444 = _437 + 1u;
                    _443 = Fwd_TileLightMask._m0[_444 + _391];
                    _440 = _441;
                    _435 = _443;
                    _437 = _444;
                    continue;
                }
                else
                {
                    _433 = _440;
                    break;
                }
            }
            uint _465 = uint(_433) + (_437 * 32u);
            int _468 = int(Fwd_TiledLightsShadeInfo._m0[_465].lightType);
            if ((_433 < 0) || (_468 > 4))
            {
                break;
            }
            if (((_468 == 1) && (_430 < 1.0)) && true)
            {
                float3 _491 = Fwd_TiledLightsShadeInfo._m0[_465].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _495 = dot(Fwd_TiledLightsShadeInfo._m0[_465].projectorMatrix[0u].xyz, _491);
                float _499 = dot(Fwd_TiledLightsShadeInfo._m0[_465].projectorMatrix[1u].xyz, _491);
                float _503 = dot(Fwd_TiledLightsShadeInfo._m0[_465].projectorMatrix[2u].xyz, _491);
                float3 _504 = float3(_495, _499, _503);
                float3 _615;
                float3 _616;
                float _617;
                if (((abs(_495) < 1.0) && (abs(_499) < 1.0)) && (abs(_503) < 1.0))
                {
                    float3 _515 = _504 * _504;
                    float3 _516 = _515.yzx;
                    float3 _517 = _515.zxy;
                    float3 _530 = (_504 * sqrt((float3(1.0) - ((_516 + _517) * 0.5)) + ((_516 * _517) * 0.3333333432674407958984375))) * 1.0;
                    float _536 = fast::clamp(fast::clamp(1.0 + dot(_530, -_530), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_465].attenuationParams)[1], 0.0, 1.0);
                    float _552 = (1.0 - _430) * (((_536 * _536) * (3.0 - (2.0 * _536))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_465].attenuationParams)[0]);
                    float _554 = float(Fwd_TiledLightsShadeInfo._m0[_465].resIndex & 65535u);
                    float4 _558 = float4(_260, _554);
                    float3 _568 = Fwd_TiledLightsShadeInfo._m0[_465].color.xyz * _552;
                    float3 _579 = fast::normalize(reflect(_392, _260));
                    float3 _585 = select((_491 + Fwd_TiledLightsShadeInfo._m0[_465].shadowMatrix[0u].xyz) / _579, (_491 + Fwd_TiledLightsShadeInfo._m0[_465].shadowMatrix[1u].xyz) / _579, _579 > float3(0.0));
                    float4 _598 = float4((-_491) + (_579 * precise::min(precise::min(_585.x, _585.y), _585.z)), _554);
                    float4 _602 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _598.xyz, uint(rint(_598.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_465].resIndex >> 24u) & 255u), _395)));
                    _615 = _425 + ((((float3(_602.xyz) * _404).xyz * _568) * _421) * Fwd_TiledLightsShadeInfo._m0[_465].color.w);
                    _616 = _428 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _558.xyz, uint(rint(_558.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_465].resIndex >> 16u) & 255u))).xyz).xyz * _568) * _414);
                    _617 = _430 + _552;
                }
                else
                {
                    _615 = _425;
                    _616 = _428;
                    _617 = _430;
                }
                _426 = _615;
                _429 = _616;
                _431 = _617;
            }
            else
            {
                _426 = _425;
                _429 = _428;
                _431 = _430;
            }
            _425 = _426;
            _428 = _429;
            _430 = _431;
            _432 = _433;
            _434 = _435;
            _436 = _437;
            continue;
        }
        float3 _621;
        float3 _623;
        _621 = _425;
        _623 = _428;
        uint _619;
        float3 _622;
        float3 _624;
        uint _626;
        int _628;
        uint _618 = _435;
        uint _625 = _437;
        int _627 = _433;
        for (;;)
        {
            if (_627 < 0)
            {
                break;
            }
            uint _688 = uint(_627) + (_625 * 32u);
            int _691 = int(Fwd_TiledLightsShadeInfo._m0[_688].lightType);
            float3 _702 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _703 = Fwd_TiledLightsShadeInfo._m0[_688].posRad.xyz - _702;
            float _706 = length(_703);
            if ((true && (_691 > 4)) && (_706 < Fwd_TiledLightsShadeInfo._m0[_688].posRad.w))
            {
                float3 _712 = fast::normalize(_703);
                float _721 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_688].posRad.w - _706) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_688].posRad.w), 0.0, 1.0);
                float _725 = 1.0 + (precise::max(_706 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_688].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_688].attenuationParams)[0]);
                float _728 = (_721 * _721) / (_725 * _725);
                float3 _729 = Fwd_TiledLightsShadeInfo._m0[_688].color.xyz * _728;
                float3 _826;
                bool _827;
                bool _828;
                if (_691 == 6)
                {
                    float3 _823;
                    bool _824;
                    bool _825;
                    if (_728 > 0.0)
                    {
                        float4 _787 = float4(_702, 1.0) * Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix;
                        float _788 = _787.w;
                        float2 _791 = _787.xy / float2(_788);
                        float _793 = _791.x;
                        float _794 = _791.y;
                        bool _800 = ((_788 < 0.0) || (precise::min(_793, _794) < 0.0)) || (precise::max(_793, _794) > 1.0);
                        float3 _817;
                        if (_800)
                        {
                            _817 = _729;
                        }
                        else
                        {
                            float3 _811 = float3(_793, _794, float(Fwd_TiledLightsShadeInfo._m0[_688].resIndex & 65535u));
                            _817 = _729 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _811.xy, uint(rint(_811.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_688].resIndex >> 16u) & 255u))).xxx;
                        }
                        _823 = _817;
                        _824 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_688].shadowParams)[0] > 0.0) ? true : false;
                        _825 = _800 ? true : false;
                    }
                    else
                    {
                        _823 = _729;
                        _824 = false;
                        _825 = false;
                    }
                    _826 = _823;
                    _827 = _824;
                    _828 = _825;
                }
                else
                {
                    bool _734 = _691 == 7;
                    bool _776;
                    if (_734)
                    {
                        float3 _737 = abs(_703);
                        float _738 = _737.x;
                        float _739 = _737.y;
                        float _741 = _737.z;
                        _776 = Fwd_TiledLightsShadeInfo._m0[_688].resIndex != uint((((int(_738 > _739) * int(_738 > _741)) * int(_703.x == _738)) + ((int(_738 <= _739) * int(_739 > _741)) * (2 + int(_703.y == _739)))) + ((int(_738 <= _741) * int(_739 <= _741)) * (4 + int(_703.z == _741))));
                    }
                    else
                    {
                        _776 = false;
                    }
                    _826 = _729;
                    _827 = _734 ? true : false;
                    _828 = _776;
                }
                float3 _1802;
                float3 _1803;
                if (!_828)
                {
                    float _843;
                    if (_827)
                    {
                        uint3 _838 = uint3(int3(_273, _274, int(Fwd_TiledLightsShadeInfo._m0[_688].shadowMaskIndex)));
                        _843 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_838.xy), uint(_838.z), 0u)).x;
                    }
                    else
                    {
                        _843 = 1.0;
                    }
                    float3 _844 = _826 * _843;
                    float _851 = fast::clamp(dot(_260, _712), 0.0, 1.0);
                    float3 _1795;
                    float3 _1796;
                    if (_691 == 8)
                    {
                        float _907 = float(Fwd_TiledLightsShadeInfo._m0[_688].resIndex & 65535u);
                        float3 _1793;
                        float3 _1794;
                        do
                        {
                            float3 _914 = float3(Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[0].z);
                            float3 _918 = float3(Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[1].z);
                            float3 _922 = float3(Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[2].z);
                            float3 _926 = float3(Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[3].z);
                            uint _928 = uint(Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[0].w);
                            bool _930 = Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[1].w != 0.0;
                            bool _932 = Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[2].w != 0.0;
                            float3 _942 = _914 - in.in_var_TEXCOORD3.xyz;
                            bool _944 = dot(_942, cross(_918 - _914, _926 - _914)) < 0.0;
                            bool _945 = !_930;
                            if (_944 && _945)
                            {
                                _1793 = float3(0.0);
                                _1794 = float3(0.0);
                                break;
                            }
                            float _951 = fast::clamp(dot(_260, _393), 0.0, 1.0);
                            float2 _956 = (float2(precise::max(_333, 0.0199999995529651641845703125), sqrt(1.0 - _951)) * 0.984375) + float2(0.0078125);
                            float4 _960 = LTCTex_1.sample(SampStateTrilinearClamp, _956, level(0.0));
                            float4 _964 = LTCTex_2.sample(SampStateTrilinearClamp, _956, level(0.0));
                            float3x3 _971 = float3x3(float3(_960.x, 0.0, _960.z), float3(0.0, 1.0, 0.0), float3(_960.y, 0.0, _960.w));
                            float3 _974 = fast::normalize(_393 - (_260 * _951));
                            float3 _975 = cross(_260, _974);
                            float3 _1783;
                            float3 _1784;
                            if (_928 == 1u)
                            {
                                float3x3 _1473 = float3x3(_974, _975, _260);
                                float3x3 _1474 = _1473 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1475 = _942 * _1474;
                                float3 _1476 = _918 - in.in_var_TEXCOORD3.xyz;
                                float3 _1477 = _1476 * _1474;
                                float3 _1478 = _922 - in.in_var_TEXCOORD3.xyz;
                                float3 _1480 = _926 - in.in_var_TEXCOORD3.xyz;
                                float3 _1481 = _1480 * _1474;
                                float3 _1524;
                                if (_932)
                                {
                                    float3 _1484 = _1477 - _1475;
                                    float3 _1485 = _1481 - _1475;
                                    float3 _1486 = cross(_1484, _1485);
                                    float _1487 = dot(_1486, _1486);
                                    float _1488 = dot(_1486, _1475);
                                    float3 _1492 = ((_1486 * _1488) / float3(_1487)) - _1475;
                                    float _1493 = dot(_1484, _1485);
                                    float _1495 = 1.0 / dot(_1484, _1484);
                                    float3 _1498 = _1485 - ((_1484 * _1493) * _1495);
                                    float _1501 = dot(_1498, _1492) / dot(_1498, _1498);
                                    float3 _1516 = float3(float2(0.125) + (float2((dot(_1484, _1492) * _1495) - ((_1493 * _1495) * _1501), _1501) * 0.75), _907);
                                    _1524 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1516.xy, uint(rint(_1516.z)), level(log(2048.0 * (abs(_1488) / powr(_1487, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1524 = float3(1.0);
                                }
                                float3 _1525 = fast::normalize(_1475);
                                float3 _1526 = fast::normalize(_1477);
                                float3 _1527 = fast::normalize(_1478 * _1474);
                                float3 _1528 = fast::normalize(_1481);
                                float _1529 = dot(_1525, _1526);
                                float _1530 = abs(_1529);
                                float _1538 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1530)) * _1530)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1530) * _1530));
                                float _1549 = dot(_1526, _1527);
                                float _1550 = abs(_1549);
                                float _1558 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1550)) * _1550)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1550) * _1550));
                                float _1570 = dot(_1527, _1528);
                                float _1571 = abs(_1570);
                                float _1579 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1571)) * _1571)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1571) * _1571));
                                float _1591 = dot(_1528, _1525);
                                float _1592 = abs(_1591);
                                float _1600 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1592)) * _1592)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1592) * _1592));
                                float3 _1611 = (((cross(_1525, _1526) * ((_1529 > 0.0) ? _1538 : ((0.5 * rsqrt(precise::max(1.0 - (_1529 * _1529), 1.0000000116860974230803549289703e-07))) - _1538))) + (cross(_1526, _1527) * ((_1549 > 0.0) ? _1558 : ((0.5 * rsqrt(precise::max(1.0 - (_1549 * _1549), 1.0000000116860974230803549289703e-07))) - _1558)))) + (cross(_1527, _1528) * ((_1570 > 0.0) ? _1579 : ((0.5 * rsqrt(precise::max(1.0 - (_1570 * _1570), 1.0000000116860974230803549289703e-07))) - _1579)))) + (cross(_1528, _1525) * ((_1591 > 0.0) ? _1600 : ((0.5 * rsqrt(precise::max(1.0 - (_1591 * _1591), 1.0000000116860974230803549289703e-07))) - _1600)));
                                float _1612 = length(_1611);
                                float3x3 _1630 = _1473 * _971;
                                float3 _1631 = _942 * _1630;
                                float3 _1632 = _1476 * _1630;
                                float3 _1634 = _1480 * _1630;
                                float3 _1677;
                                if (_932)
                                {
                                    float3 _1637 = _1632 - _1631;
                                    float3 _1638 = _1634 - _1631;
                                    float3 _1639 = cross(_1637, _1638);
                                    float _1640 = dot(_1639, _1639);
                                    float _1641 = dot(_1639, _1631);
                                    float3 _1645 = ((_1639 * _1641) / float3(_1640)) - _1631;
                                    float _1646 = dot(_1637, _1638);
                                    float _1648 = 1.0 / dot(_1637, _1637);
                                    float3 _1651 = _1638 - ((_1637 * _1646) * _1648);
                                    float _1654 = dot(_1651, _1645) / dot(_1651, _1651);
                                    float3 _1669 = float3(float2(0.125) + (float2((dot(_1637, _1645) * _1648) - ((_1646 * _1648) * _1654), _1654) * 0.75), _907);
                                    _1677 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1669.xy, uint(rint(_1669.z)), level(log(2048.0 * (abs(_1641) / powr(_1640, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1677 = float3(1.0);
                                }
                                float3 _1678 = fast::normalize(_1631);
                                float3 _1679 = fast::normalize(_1632);
                                float3 _1680 = fast::normalize(_1478 * _1630);
                                float3 _1681 = fast::normalize(_1634);
                                float _1682 = dot(_1678, _1679);
                                float _1683 = abs(_1682);
                                float _1691 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1683)) * _1683)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1683) * _1683));
                                float _1702 = dot(_1679, _1680);
                                float _1703 = abs(_1702);
                                float _1711 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1703)) * _1703)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1703) * _1703));
                                float _1723 = dot(_1680, _1681);
                                float _1724 = abs(_1723);
                                float _1732 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1724)) * _1724)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1724) * _1724));
                                float _1744 = dot(_1681, _1678);
                                float _1745 = abs(_1744);
                                float _1753 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1745)) * _1745)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1745) * _1745));
                                float3 _1764 = (((cross(_1678, _1679) * ((_1682 > 0.0) ? _1691 : ((0.5 * rsqrt(precise::max(1.0 - (_1682 * _1682), 1.0000000116860974230803549289703e-07))) - _1691))) + (cross(_1679, _1680) * ((_1702 > 0.0) ? _1711 : ((0.5 * rsqrt(precise::max(1.0 - (_1702 * _1702), 1.0000000116860974230803549289703e-07))) - _1711)))) + (cross(_1680, _1681) * ((_1723 > 0.0) ? _1732 : ((0.5 * rsqrt(precise::max(1.0 - (_1723 * _1723), 1.0000000116860974230803549289703e-07))) - _1732)))) + (cross(_1681, _1678) * ((_1744 > 0.0) ? _1753 : ((0.5 * rsqrt(precise::max(1.0 - (_1744 * _1744), 1.0000000116860974230803549289703e-07))) - _1753)));
                                float _1765 = length(_1764);
                                float _1766 = _1764.z;
                                _1783 = float3(_1612 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_944 ? (-_1611.z) : _1611.z) / _1612) * 0.5) + 0.5, _1612) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1524;
                                _1784 = float3(_1765 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_944 ? (-_1766) : _1766) / _1765) * 0.5) + 0.5, _1765) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1677;
                            }
                            else
                            {
                                float3 _1471;
                                float3 _1472;
                                if (_928 == 2u)
                                {
                                    float3 _994;
                                    float3 _996;
                                    float3 _998;
                                    float3 _1233;
                                    do
                                    {
                                        float3x3 _987 = float3x3(_974, _975, _260);
                                        float3 _988 = _942 * _987;
                                        float3 _990 = (_918 - in.in_var_TEXCOORD3.xyz) * _987;
                                        float3 _992 = (_922 - in.in_var_TEXCOORD3.xyz) * _987;
                                        _994 = (_988 + _992) * 0.5;
                                        _996 = (_990 - _992) * 0.5;
                                        _998 = (_990 - _988) * 0.5;
                                        float3 _999 = _994 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1000 = _996 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1001 = _998 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1003 = dot(cross(_1000, _1001), _999);
                                        bool _1004 = _1003 < 9.9999999747524270787835121154785e-07;
                                        if (_945 && _1004)
                                        {
                                            _1233 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_930 && _1004) && (_1003 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1233 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1014 = dot(_1000, _1000);
                                        float _1015 = dot(_1001, _1001);
                                        float _1016 = dot(_1000, _1001);
                                        float _1018 = _1014 * _1015;
                                        float _1071;
                                        float _1072;
                                        float3 _1073;
                                        float3 _1074;
                                        if ((abs(_1016) / sqrt(_1018)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1031 = _1014 + _1015;
                                            float _1036 = 2.0 * sqrt(((-_1016) * _1016) + _1018);
                                            float _1039 = 0.5 * sqrt(_1031 - _1036);
                                            float _1042 = 0.5 * sqrt(_1031 + _1036);
                                            float _1043 = _1039 + _1042;
                                            float _1044 = _1039 - _1042;
                                            float _1045 = _1043 * _1043;
                                            float _1046 = _1044 * _1044;
                                            float3 _1065;
                                            float3 _1066;
                                            if (_1014 > _1015)
                                            {
                                                float3 _1058 = _1000 * _1016;
                                                _1065 = _1058 + (_1001 * (_1046 - _1014));
                                                _1066 = _1058 + (_1001 * (_1045 - _1014));
                                            }
                                            else
                                            {
                                                float3 _1051 = _1001 * _1016;
                                                _1065 = _1051 + (_1000 * (_1046 - _1015));
                                                _1066 = _1051 + (_1000 * (_1045 - _1015));
                                            }
                                            _1071 = 1.0 / _1046;
                                            _1072 = 1.0 / _1045;
                                            _1073 = fast::normalize(_1065);
                                            _1074 = fast::normalize(_1066);
                                        }
                                        else
                                        {
                                            float _1025 = 1.0 / _1014;
                                            float _1026 = 1.0 / _1015;
                                            _1071 = _1026;
                                            _1072 = _1025;
                                            _1073 = _1001 * sqrt(_1026);
                                            _1074 = _1000 * sqrt(_1025);
                                        }
                                        float3 _1075 = cross(_1074, _1073);
                                        float3 _1081;
                                        if (dot(_999, _1075) < 0.0)
                                        {
                                            _1081 = _1075 * (-1.0);
                                        }
                                        else
                                        {
                                            _1081 = _1075;
                                        }
                                        float _1082 = dot(_1081, _999);
                                        float _1084 = dot(_1074, _999) / _1082;
                                        float _1086 = dot(_1073, _999) / _1082;
                                        float _1087 = _1082 * _1082;
                                        float _1088 = _1072 * _1087;
                                        float _1089 = _1071 * _1087;
                                        float _1090 = _1088 * _1089;
                                        float _1092 = 1.0 + (_1084 * _1084);
                                        float _1093 = _1086 * _1086;
                                        float4 _1103 = float4(_1090, ((_1090 * (_1092 + _1093)) - _1088) - _1089, (1.0 - (_1088 * _1092)) - (_1089 * (1.0 + _1093)), 1.0);
                                        float2 _1105 = _1103.yz * float2(0.3333333432674407958984375);
                                        float _1107 = _1105.y;
                                        float _1108 = _1105.x;
                                        float _1109 = -_1107;
                                        float _1111 = (_1109 * _1107) + _1108;
                                        float _1112 = -_1108;
                                        float _1114 = (_1112 * _1107) + _1090;
                                        float _1117 = dot(float2(_1107, _1112), float4(_1103.x, _1105.x, _1105.y, _1103.w).xy);
                                        float _1127 = sqrt(dot(float2(4.0 * _1111, -_1114), float3(_1111, _1114, _1117).zy));
                                        float _1130 = precise::atan2(_1127, -((((-2.0) * _1107) * _1111) + _1114)) * 0.3333333432674407958984375;
                                        float _1133 = 2.0 * sqrt(-_1111);
                                        float _1135 = _1133 * cos(_1130);
                                        float _1138 = _1133 * cos(_1130 + 2.0943334102630615234375);
                                        float _1143 = (((_1135 + _1138) > (2.0 * _1107)) ? _1135 : _1138) - _1107;
                                        float _1144 = -_1090;
                                        float _1146 = 2.0 * _1108;
                                        float _1152 = precise::atan2(_1090 * _1127, -((_1144 * _1114) + (_1146 * _1117))) * 0.3333333432674407958984375;
                                        float _1155 = 2.0 * sqrt(-_1117);
                                        float _1157 = _1155 * cos(_1152);
                                        float _1160 = _1155 * cos(_1152 + 2.0943334102630615234375);
                                        float _1164 = (((_1157 + _1160) < _1146) ? _1157 : _1160) + _1108;
                                        float _1167 = ((-_1143) * _1164) - _1144;
                                        float _1175 = _1144 / _1164;
                                        float _1176 = ((_1108 * _1167) - (_1107 * (_1143 * _1144))) / ((_1109 * _1167) + (_1108 * _1164));
                                        float3 _1177 = float3(_1175, _1176, _1143);
                                        float3 _1192;
                                        if ((_1175 < _1176) && (_1175 < _1143))
                                        {
                                            _1192 = _1177.yxz;
                                        }
                                        else
                                        {
                                            float3 _1190;
                                            if ((_1143 < _1175) && (_1143 < _1176))
                                            {
                                                _1190 = _1177.xzy;
                                            }
                                            else
                                            {
                                                _1190 = _1177;
                                            }
                                            _1192 = _1190;
                                        }
                                        float _1207 = -_1192.y;
                                        float _1209 = sqrt(_1207 / _1192.z);
                                        float _1211 = sqrt(_1207 / _1192.x);
                                        float _1219 = (_1209 * _1211) * rsqrt((1.0 + (_1209 * _1209)) * (1.0 + (_1211 * _1211)));
                                        _1233 = float3(_1219 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1088 * _1084) / (_1088 - _1192.y), (_1089 * _1086) / (_1089 - _1192.y), 1.0) * transpose(float3x3(_1074, _1073, _1081))).z * 0.5) + 0.5, _1219) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1470;
                                    do
                                    {
                                        float3 _1236 = _994 * _971;
                                        float3 _1237 = _996 * _971;
                                        float3 _1238 = _998 * _971;
                                        float _1240 = dot(cross(_1237, _1238), _1236);
                                        bool _1241 = _1240 < 9.9999999747524270787835121154785e-07;
                                        if (_945 && _1241)
                                        {
                                            _1470 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_930 && _1241) && (_1240 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1470 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1251 = dot(_1237, _1237);
                                        float _1252 = dot(_1238, _1238);
                                        float _1253 = dot(_1237, _1238);
                                        float _1255 = _1251 * _1252;
                                        float _1308;
                                        float _1309;
                                        float3 _1310;
                                        float3 _1311;
                                        if ((abs(_1253) / sqrt(_1255)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1268 = _1251 + _1252;
                                            float _1273 = 2.0 * sqrt(((-_1253) * _1253) + _1255);
                                            float _1276 = 0.5 * sqrt(_1268 - _1273);
                                            float _1279 = 0.5 * sqrt(_1268 + _1273);
                                            float _1280 = _1276 + _1279;
                                            float _1281 = _1276 - _1279;
                                            float _1282 = _1280 * _1280;
                                            float _1283 = _1281 * _1281;
                                            float3 _1302;
                                            float3 _1303;
                                            if (_1251 > _1252)
                                            {
                                                float3 _1295 = _1237 * _1253;
                                                _1302 = _1295 + (_1238 * (_1283 - _1251));
                                                _1303 = _1295 + (_1238 * (_1282 - _1251));
                                            }
                                            else
                                            {
                                                float3 _1288 = _1238 * _1253;
                                                _1302 = _1288 + (_1237 * (_1283 - _1252));
                                                _1303 = _1288 + (_1237 * (_1282 - _1252));
                                            }
                                            _1308 = 1.0 / _1283;
                                            _1309 = 1.0 / _1282;
                                            _1310 = fast::normalize(_1302);
                                            _1311 = fast::normalize(_1303);
                                        }
                                        else
                                        {
                                            float _1262 = 1.0 / _1251;
                                            float _1263 = 1.0 / _1252;
                                            _1308 = _1263;
                                            _1309 = _1262;
                                            _1310 = _1238 * sqrt(_1263);
                                            _1311 = _1237 * sqrt(_1262);
                                        }
                                        float3 _1312 = cross(_1311, _1310);
                                        float3 _1318;
                                        if (dot(_1236, _1312) < 0.0)
                                        {
                                            _1318 = _1312 * (-1.0);
                                        }
                                        else
                                        {
                                            _1318 = _1312;
                                        }
                                        float _1319 = dot(_1318, _1236);
                                        float _1321 = dot(_1311, _1236) / _1319;
                                        float _1323 = dot(_1310, _1236) / _1319;
                                        float _1324 = _1319 * _1319;
                                        float _1325 = _1309 * _1324;
                                        float _1326 = _1308 * _1324;
                                        float _1327 = _1325 * _1326;
                                        float _1329 = 1.0 + (_1321 * _1321);
                                        float _1330 = _1323 * _1323;
                                        float4 _1340 = float4(_1327, ((_1327 * (_1329 + _1330)) - _1325) - _1326, (1.0 - (_1325 * _1329)) - (_1326 * (1.0 + _1330)), 1.0);
                                        float2 _1342 = _1340.yz * float2(0.3333333432674407958984375);
                                        float _1344 = _1342.y;
                                        float _1345 = _1342.x;
                                        float _1346 = -_1344;
                                        float _1348 = (_1346 * _1344) + _1345;
                                        float _1349 = -_1345;
                                        float _1351 = (_1349 * _1344) + _1327;
                                        float _1354 = dot(float2(_1344, _1349), float4(_1340.x, _1342.x, _1342.y, _1340.w).xy);
                                        float _1364 = sqrt(dot(float2(4.0 * _1348, -_1351), float3(_1348, _1351, _1354).zy));
                                        float _1367 = precise::atan2(_1364, -((((-2.0) * _1344) * _1348) + _1351)) * 0.3333333432674407958984375;
                                        float _1370 = 2.0 * sqrt(-_1348);
                                        float _1372 = _1370 * cos(_1367);
                                        float _1375 = _1370 * cos(_1367 + 2.0943334102630615234375);
                                        float _1380 = (((_1372 + _1375) > (2.0 * _1344)) ? _1372 : _1375) - _1344;
                                        float _1381 = -_1327;
                                        float _1383 = 2.0 * _1345;
                                        float _1389 = precise::atan2(_1327 * _1364, -((_1381 * _1351) + (_1383 * _1354))) * 0.3333333432674407958984375;
                                        float _1392 = 2.0 * sqrt(-_1354);
                                        float _1394 = _1392 * cos(_1389);
                                        float _1397 = _1392 * cos(_1389 + 2.0943334102630615234375);
                                        float _1401 = (((_1394 + _1397) < _1383) ? _1394 : _1397) + _1345;
                                        float _1404 = ((-_1380) * _1401) - _1381;
                                        float _1412 = _1381 / _1401;
                                        float _1413 = ((_1345 * _1404) - (_1344 * (_1380 * _1381))) / ((_1346 * _1404) + (_1345 * _1401));
                                        float3 _1414 = float3(_1412, _1413, _1380);
                                        float3 _1429;
                                        if ((_1412 < _1413) && (_1412 < _1380))
                                        {
                                            _1429 = _1414.yxz;
                                        }
                                        else
                                        {
                                            float3 _1427;
                                            if ((_1380 < _1412) && (_1380 < _1413))
                                            {
                                                _1427 = _1414.xzy;
                                            }
                                            else
                                            {
                                                _1427 = _1414;
                                            }
                                            _1429 = _1427;
                                        }
                                        float _1444 = -_1429.y;
                                        float _1446 = sqrt(_1444 / _1429.z);
                                        float _1448 = sqrt(_1444 / _1429.x);
                                        float _1456 = (_1446 * _1448) * rsqrt((1.0 + (_1446 * _1446)) * (1.0 + (_1448 * _1448)));
                                        _1470 = float3(_1456 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1325 * _1321) / (_1325 - _1429.y), (_1326 * _1323) / (_1326 - _1429.y), 1.0) * transpose(float3x3(_1311, _1310, _1318))).z * 0.5) + 0.5, _1456) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1471 = _1233;
                                    _1472 = _1470;
                                }
                                else
                                {
                                    _1471 = float3(0.0);
                                    _1472 = float3(0.0);
                                }
                                _1783 = _1471;
                                _1784 = _1472;
                            }
                            _1793 = _1783;
                            _1794 = _1784 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_688].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _260), 0.0, 1.0)) * _964.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _964.y));
                            break;
                        } while(false);
                        _1795 = _1793;
                        _1796 = _1794;
                    }
                    else
                    {
                        float3 _857 = fast::normalize(_289 + _712);
                        float3 _860 = float3(_851);
                        float3 _861 = float3(fast::clamp(dot(_289, _857), 0.0, 1.0));
                        float3 _865 = _308 + (((_861 * 2.0) * _861) * _294);
                        float _866 = _865.x;
                        float3 _867 = float3(1.0) - _860;
                        float _868 = _867.x;
                        float3 _879;
                        _879.x = (_860 * ((mix(1.0, _866, (((_868 * _868) * _868) * _868) * _868) * mix(1.0, _866, _326)) * _307)).x;
                        float _881 = fast::clamp(dot(_260, _857), 0.0, 1.0);
                        float _885 = (((_881 * _335) - _881) * _881) + 1.0;
                        _1795 = _879;
                        _1796 = (mix(PER_MATERIAL.MatSpecColor.xyz, _364, float3(powr(1.0 - fast::clamp(dot(_712, _857), 0.0, 1.0), 5.0))) * ((_335 / (_885 * _885)) * (0.5 / ((_851 * _349) + (_301 * sqrt(((((-_851) * _335) + _851) * _851) + _335)))))) * _851;
                    }
                    _1802 = _621 + (_1796 * _844);
                    _1803 = _623 + (_844 * _1795.x);
                }
                else
                {
                    _1802 = _621;
                    _1803 = _623;
                }
                _622 = _1802;
                _624 = _1803;
            }
            else
            {
                _622 = _621;
                _624 = _623;
            }
            _619 = _618;
            _626 = _625;
            int _1806;
            uint _1808;
            uint _1809;
            int _1805 = _627;
            for (;;)
            {
                if (_626 < 8u)
                {
                    _1806 = int(spvFindLSB(_619 & uint((_1805 < 31) ? (~((1 << ((_1805 + 1) & 31)) - 1)) : 0)));
                    if (_1806 >= 0)
                    {
                        _628 = _1806;
                        break;
                    }
                    _1809 = _626 + 1u;
                    _1808 = Fwd_TileLightMask._m0[_1809 + _391];
                    _1805 = _1806;
                    _619 = _1808;
                    _626 = _1809;
                    continue;
                }
                else
                {
                    _628 = _1805;
                    break;
                }
            }
            _618 = _619;
            _621 = _622;
            _623 = _624;
            _625 = _626;
            _627 = _628;
            continue;
        }
        float3 _639 = ((_623 * ((PER_MATERIAL.MatDifColor.xyz * _253.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _621) + _211;
        float4 _640 = float4(_639.x, _639.y, _639.z, float4(0.0).w);
        _640.w = 1.0;
        float _680 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
        float _1832;
        if (abs(_680) > 0.00999999977648258209228515625)
        {
            _1832 = (exp(_680 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _680;
        }
        else
        {
            _1832 = CBPerPassForward.cbFog.vfParams.w;
        }
        float _1833 = length(in.in_var_TEXCOORD3.xyz);
        float _1843 = fast::clamp((_1833 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
        float _1853 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_1832 * (_1833 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_1843 * (2.0 - _1843)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
        float _1857 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_170, _170, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
        float3 _1882 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_1857 * (2.0 - _1857)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_1833 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_392, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _1853).xyz, _640.xyz, float3(fast::clamp(_1853, 0.0, 1.0)));
        _1884 = float4(_1882.x, _1882.y, _1882.z, _640.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1884;
    return out;
}

