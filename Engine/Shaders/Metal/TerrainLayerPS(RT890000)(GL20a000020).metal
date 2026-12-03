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
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float4 _0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias;
    float _0SelfShadowStrength_1_2_3;
    float4 _0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade;
    float3 _0_1_2NormalMapBumpiness_3;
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

constant float _171 = {};
constant float3 _172 = {};
constant float3 _173 = {};

struct TerrainLayerPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TerrainLayerPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
    float4 in_var_TEXCOORD6_centroid [[user(locn6)]];
};

fragment TerrainLayerPS_out TerrainLayerPS(TerrainLayerPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> LTCTex_2 [[texture(0)]], texture2d_array<float> Fwd_SunShadowMask [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texture2d<float> LTCTex_1 [[texture(5)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(6)]], texture2d_array<float> Fwd_SpotTexArray [[texture(7)]], texture2d<float> terrainBaseTex [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texture2d<float> heightTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialBilinearClamp [[sampler(3)]], sampler ssMaterialAnisoHigh [[sampler(4)]])
{
    TerrainLayerPS_out out = {};
    uint2 _195 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _197 = float(_195.x);
    float _199 = float(_195.y);
    float2 _200 = float2(_197, _199);
    float3x3 _207 = float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz);
    float3 _210 = fast::normalize((in.in_var_TEXCOORD2.xyz * _207) * float3((float2(1.0) / _200) * precise::min(_197, _199), 1.0));
    float2 _212 = in.in_var_TEXCOORD3.xy * _200;
    float2 _217 = abs(dfdx(_212)) + abs(dfdy(_212));
    float2 _229 = (float2(_210.xy) * (PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.z * in.in_var_TEXCOORD5.w)) / float2(_210.z * (-15.0));
    float2 _233 = in.in_var_TEXCOORD3.xy - (_229 * ((1.0 - PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.w) * 15.0));
    float2 _239 = _233 + _229;
    float4 _249;
    float _252;
    float _254;
    float _254_copy;
    float _258;
    _249 = float4(_239, 0.0, log2(precise::max(_217.x, _217.y)));
    _252 = 0.933333337306976318359375;
    _254 = heightTex.sample(ssMaterialTrilinear, _239).x;
    _258 = heightTex.sample(ssMaterialTrilinear, _233).x;
    float4 _250;
    float _253;
    float _255;
    for (int _256 = 0; _256 < 15; _249 = _250, _252 = _253, _254_copy = _254, _254 = _255, _256++, _258 = _254_copy)
    {
        if (_254 >= _252)
        {
            break;
        }
        _253 = _252 - 0.066666670143604278564453125;
        float2 _266 = _249.xy + _229;
        _250 = float4(_266.x, _266.y, _249.z, _249.w);
        _255 = heightTex.sample(ssMaterialTrilinear, _266.xy, level(_249.w)).x;
    }
    float _273 = _252 + 0.066666670143604278564453125;
    float _274 = _252 - _254;
    float _275 = _273 - _258;
    float2 _276 = _229 * 15.0;
    float4 _282 = float4(_276, _276 + _233);
    float4 _284;
    _284 = _249;
    float4 _285;
    float _288;
    float _290;
    float _292;
    float _294;
    float _296;
    float _287 = _252;
    float _289 = _273;
    float _291 = _275;
    float _293 = _274;
    float _295 = 1.0;
    int _297 = 0;
    for (; _297 < 10; _284 = _285, _287 = _288, _289 = _290, _291 = _292, _293 = _294, _295 = _296, _297++)
    {
        if (abs(_295) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _310 = ((_289 * _293) - (_287 * _291)) / (_293 - _291);
        float2 _315 = (_282.xy * (-_310)) + _282.zw;
        _285 = float4(_315.x, _315.y, _284.z, _284.w);
        _296 = _310 - heightTex.sample(ssMaterialTrilinear, _315.xy, level(_284.w)).x;
        bool _323 = _296 < 0.0;
        _288 = _323 ? _310 : _287;
        _290 = _323 ? _289 : _310;
        _292 = _323 ? _291 : _296;
        _294 = _323 ? _296 : _293;
    }
    float2 _327 = float3(_284.xy, _171).xy;
    float4 _331 = diffuseTex.sample(ssMaterialAnisoHigh, _327);
    float4 _336 = terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float4 _349 = diffuseTex.sample(ssMaterialAnisoHigh, float4(_284.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z));
    float3 _354 = sqrt((_336 * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _366 = fast::clamp(_354 + ((_331.xyz - float3(_349.xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), float3(PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), _354)), float3(0.0), float3(1.0));
    float4 _375 = normalsTex.sample(ssMaterialAnisoHigh, _327);
    float3 _376 = float3(_375.y, _375.x, _172.z);
    float2 _377 = _375.yx;
    _376.z = sqrt(fast::clamp(1.0 + dot(_377, -_377), 0.0, 1.0));
    float4 _390 = smoothnessTex.sample(ssMaterialTrilinear, _327);
    float _392 = PER_MATERIAL.MatSpecColor.w * _390.x;
    float3 _400 = fast::normalize(_207 * mix(float3(0.0, 0.0, 1.0), _376, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z)));
    float2 _405 = in.in_var_TEXCOORD6_centroid.xy / float2(in.in_var_TEXCOORD6_centroid.w);
    float2 _409 = _405 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _412 = int(_409.x);
    int _413 = int(_409.y);
    int3 _415 = int4(_412, _413, 0, 0).xyz;
    float3 _426 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_415.xy), uint(_415.z), 0).x);
    float3 _428 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _430 = fast::clamp(dot(_400, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _432 = 1.0 - precise::min(_392, 1.0);
    float _433 = _432 * _432;
    float3 _435 = fast::normalize(_428 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _439 = abs(dot(_400, _428));
    float _440 = _439 + 9.9999997473787516355514526367188e-06;
    float3 _441 = float3(_430);
    float3 _443 = float3(fast::clamp(dot(_428, _435), 0.0, 1.0));
    float _446 = mix(1.0, 0.662251651287078857421875, _433);
    float3 _447 = float3(0.5 * _433);
    float3 _451 = _447 + (((_443 * 2.0) * _443) * _433);
    float _452 = _451.x;
    float3 _453 = float3(1.0) - _441;
    float _454 = _453.x;
    float3 _460 = float3(1.0) - precise::max(float3(_440), float3(0.100000001490116119384765625));
    float _461 = _460.x;
    float _465 = (((_461 * _461) * _461) * _461) * _461;
    float _471 = 1.0 - _392;
    float _472 = _471 * _471;
    float _473 = precise::max(_472, 0.001000000047497451305389404296875);
    float _474 = _473 * _473;
    float _476 = fast::clamp(dot(_400, _435), 0.0, 1.0);
    float _480 = (((_476 * _474) - _476) * _476) + 1.0;
    float _488 = sqrt((((((-9.9999997473787516355514526367188e-06) - _439) * _474) + _440) * _440) + _474);
    float3 _503 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    uint2 _517 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _519 = _517.x;
    uint _530 = ((uint(_405.y * float(_517.y)) * _519) + uint(_405.x * float(_519))) * 8u;
    float3 _531 = fast::normalize(in.in_var_TEXCOORD2.xyz);
    float3 _532 = -_531;
    float _534 = 6.0 - (_392 * 6.0);
    float _536 = fast::clamp(dot(_532, _400), 0.0, 1.0);
    float4 _540 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_536, _392), level(0.0));
    float3 _543 = mix(_540.xxx, _540.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _546 = Fwd_RandomRotations.read(uint2(uint2(_409)), 0u);
    float _547 = _546.w;
    float _549 = fast::clamp(1.0 - _547, 0.0, 1.0);
    float _552 = fast::clamp(1.0 - (_547 * 1.5), 0.0, 1.0);
    float _553 = _549 * _549;
    float _555 = precise::max(_552 * _552, 0.300000011920928955078125);
    float _560 = fast::clamp((powr(_536 + _555, _392) - 1.0) + _555, 0.0, 1.0);
    float3 _564;
    float3 _567;
    _564 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _503, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _435), 0.0, 1.0), 5.0))) * ((_474 / (_480 * _480)) * (0.5 / ((_430 * _488) + (_440 * sqrt(((((-_430) * _474) + _430) * _430) + _474)))))) * _430) * _426;
    _567 = _426 * (_441 * ((mix(1.0, _452, (((_454 * _454) * _454) * _454) * _454) * mix(1.0, _452, _465)) * _446)).x;
    float3 _565;
    float3 _568;
    float _570;
    int _572;
    uint _574;
    uint _576;
    int _579;
    float _569 = 0.0;
    int _571 = -1;
    uint _573 = Fwd_TileLightMask._m0[_530];
    uint _575 = 0u;
    for (;;)
    {
        _579 = _571;
        _574 = _573;
        _576 = _575;
        int _580;
        uint _582;
        uint _583;
        for (;;)
        {
            if (_576 < 8u)
            {
                _580 = int(spvFindLSB(_574 & uint((_579 < 31) ? (~((1 << ((_579 + 1) & 31)) - 1)) : 0)));
                if (_580 >= 0)
                {
                    _572 = _580;
                    break;
                }
                _583 = _576 + 1u;
                _582 = Fwd_TileLightMask._m0[_583 + _530];
                _579 = _580;
                _574 = _582;
                _576 = _583;
                continue;
            }
            else
            {
                _572 = _579;
                break;
            }
        }
        uint _604 = uint(_572) + (_576 * 32u);
        int _607 = int(Fwd_TiledLightsShadeInfo._m0[_604].lightType);
        if ((_572 < 0) || (_607 > 4))
        {
            break;
        }
        if (((_607 == 1) && (_569 < 1.0)) && true)
        {
            float3 _630 = Fwd_TiledLightsShadeInfo._m0[_604].posRad.xyz - (in.in_var_TEXCOORD2.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _634 = dot(Fwd_TiledLightsShadeInfo._m0[_604].projectorMatrix[0u].xyz, _630);
            float _638 = dot(Fwd_TiledLightsShadeInfo._m0[_604].projectorMatrix[1u].xyz, _630);
            float _642 = dot(Fwd_TiledLightsShadeInfo._m0[_604].projectorMatrix[2u].xyz, _630);
            float3 _643 = float3(_634, _638, _642);
            float3 _754;
            float3 _755;
            float _756;
            if (((abs(_634) < 1.0) && (abs(_638) < 1.0)) && (abs(_642) < 1.0))
            {
                float3 _654 = _643 * _643;
                float3 _655 = _654.yzx;
                float3 _656 = _654.zxy;
                float3 _669 = (_643 * sqrt((float3(1.0) - ((_655 + _656) * 0.5)) + ((_655 * _656) * 0.3333333432674407958984375))) * 1.0;
                float _675 = fast::clamp(fast::clamp(1.0 + dot(_669, -_669), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_604].attenuationParams)[1], 0.0, 1.0);
                float _691 = (1.0 - _569) * (((_675 * _675) * (3.0 - (2.0 * _675))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_604].attenuationParams)[0]);
                float _693 = float(Fwd_TiledLightsShadeInfo._m0[_604].resIndex & 65535u);
                float4 _697 = float4(_400, _693);
                float3 _707 = Fwd_TiledLightsShadeInfo._m0[_604].color.xyz * _691;
                float3 _718 = fast::normalize(reflect(_531, _400));
                float3 _724 = select((_630 + Fwd_TiledLightsShadeInfo._m0[_604].shadowMatrix[0u].xyz) / _718, (_630 + Fwd_TiledLightsShadeInfo._m0[_604].shadowMatrix[1u].xyz) / _718, _718 > float3(0.0));
                float4 _737 = float4((-_630) + (_718 * precise::min(precise::min(_724.x, _724.y), _724.z)), _693);
                float4 _741 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _737.xyz, uint(rint(_737.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_604].resIndex >> 24u) & 255u), _534)));
                _754 = _564 + ((((float3(_741.xyz) * _543).xyz * _707) * _560) * Fwd_TiledLightsShadeInfo._m0[_604].color.w);
                _755 = _567 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _697.xyz, uint(rint(_697.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_604].resIndex >> 16u) & 255u))).xyz).xyz * _707) * _553);
                _756 = _569 + _691;
            }
            else
            {
                _754 = _564;
                _755 = _567;
                _756 = _569;
            }
            _565 = _754;
            _568 = _755;
            _570 = _756;
        }
        else
        {
            _565 = _564;
            _568 = _567;
            _570 = _569;
        }
        _564 = _565;
        _567 = _568;
        _569 = _570;
        _571 = _572;
        _573 = _574;
        _575 = _576;
        continue;
    }
    float3 _760;
    float3 _762;
    _760 = _564;
    _762 = _567;
    uint _758;
    float3 _761;
    float3 _763;
    uint _765;
    int _767;
    uint _757 = _574;
    uint _764 = _576;
    int _766 = _572;
    for (;;)
    {
        if (_766 < 0)
        {
            break;
        }
        uint _805 = uint(_766) + (_764 * 32u);
        int _808 = int(Fwd_TiledLightsShadeInfo._m0[_805].lightType);
        float3 _819 = in.in_var_TEXCOORD2.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _820 = Fwd_TiledLightsShadeInfo._m0[_805].posRad.xyz - _819;
        float _823 = length(_820);
        if ((true && (_808 > 4)) && (_823 < Fwd_TiledLightsShadeInfo._m0[_805].posRad.w))
        {
            float3 _829 = fast::normalize(_820);
            float _838 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_805].posRad.w - _823) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_805].posRad.w), 0.0, 1.0);
            float _842 = 1.0 + (precise::max(_823 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_805].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_805].attenuationParams)[0]);
            float _845 = (_838 * _838) / (_842 * _842);
            float3 _846 = Fwd_TiledLightsShadeInfo._m0[_805].color.xyz * _845;
            float3 _943;
            bool _944;
            bool _945;
            if (_808 == 6)
            {
                float3 _940;
                bool _941;
                bool _942;
                if (_845 > 0.0)
                {
                    float4 _904 = float4(_819, 1.0) * Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix;
                    float _905 = _904.w;
                    float2 _908 = _904.xy / float2(_905);
                    float _910 = _908.x;
                    float _911 = _908.y;
                    bool _917 = ((_905 < 0.0) || (precise::min(_910, _911) < 0.0)) || (precise::max(_910, _911) > 1.0);
                    float3 _934;
                    if (_917)
                    {
                        _934 = _846;
                    }
                    else
                    {
                        float3 _928 = float3(_910, _911, float(Fwd_TiledLightsShadeInfo._m0[_805].resIndex & 65535u));
                        _934 = _846 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _928.xy, uint(rint(_928.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_805].resIndex >> 16u) & 255u))).xxx;
                    }
                    _940 = _934;
                    _941 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_805].shadowParams)[0] > 0.0) ? true : false;
                    _942 = _917 ? true : false;
                }
                else
                {
                    _940 = _846;
                    _941 = false;
                    _942 = false;
                }
                _943 = _940;
                _944 = _941;
                _945 = _942;
            }
            else
            {
                bool _851 = _808 == 7;
                bool _893;
                if (_851)
                {
                    float3 _854 = abs(_820);
                    float _855 = _854.x;
                    float _856 = _854.y;
                    float _858 = _854.z;
                    _893 = Fwd_TiledLightsShadeInfo._m0[_805].resIndex != uint((((int(_855 > _856) * int(_855 > _858)) * int(_820.x == _855)) + ((int(_855 <= _856) * int(_856 > _858)) * (2 + int(_820.y == _856)))) + ((int(_855 <= _858) * int(_856 <= _858)) * (4 + int(_820.z == _858))));
                }
                else
                {
                    _893 = false;
                }
                _943 = _846;
                _944 = _851 ? true : false;
                _945 = _893;
            }
            float3 _1919;
            float3 _1920;
            if (!_945)
            {
                float _960;
                if (_944)
                {
                    uint3 _955 = uint3(int3(_412, _413, int(Fwd_TiledLightsShadeInfo._m0[_805].shadowMaskIndex)));
                    _960 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_955.xy), uint(_955.z), 0u)).x;
                }
                else
                {
                    _960 = 1.0;
                }
                float3 _961 = _943 * _960;
                float _968 = fast::clamp(dot(_400, _829), 0.0, 1.0);
                float3 _1912;
                float3 _1913;
                if (_808 == 8)
                {
                    float _1024 = float(Fwd_TiledLightsShadeInfo._m0[_805].resIndex & 65535u);
                    float3 _1910;
                    float3 _1911;
                    do
                    {
                        float3 _1031 = float3(Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[0].z);
                        float3 _1035 = float3(Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[1].z);
                        float3 _1039 = float3(Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[2].z);
                        float3 _1043 = float3(Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[3].z);
                        uint _1045 = uint(Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[0].w);
                        bool _1047 = Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[1].w != 0.0;
                        bool _1049 = Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[2].w != 0.0;
                        float3 _1059 = _1031 - in.in_var_TEXCOORD2.xyz;
                        bool _1061 = dot(_1059, cross(_1035 - _1031, _1043 - _1031)) < 0.0;
                        bool _1062 = !_1047;
                        if (_1061 && _1062)
                        {
                            _1910 = float3(0.0);
                            _1911 = float3(0.0);
                            break;
                        }
                        float _1068 = fast::clamp(dot(_400, _532), 0.0, 1.0);
                        float2 _1073 = (float2(precise::max(_472, 0.0199999995529651641845703125), sqrt(1.0 - _1068)) * 0.984375) + float2(0.0078125);
                        float4 _1077 = LTCTex_1.sample(SampStateTrilinearClamp, _1073, level(0.0));
                        float4 _1081 = LTCTex_2.sample(SampStateTrilinearClamp, _1073, level(0.0));
                        float3x3 _1088 = float3x3(float3(_1077.x, 0.0, _1077.z), float3(0.0, 1.0, 0.0), float3(_1077.y, 0.0, _1077.w));
                        float3 _1091 = fast::normalize(_532 - (_400 * _1068));
                        float3 _1092 = cross(_400, _1091);
                        float3 _1900;
                        float3 _1901;
                        if (_1045 == 1u)
                        {
                            float3x3 _1590 = float3x3(_1091, _1092, _400);
                            float3x3 _1591 = _1590 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                            float3 _1592 = _1059 * _1591;
                            float3 _1593 = _1035 - in.in_var_TEXCOORD2.xyz;
                            float3 _1594 = _1593 * _1591;
                            float3 _1595 = _1039 - in.in_var_TEXCOORD2.xyz;
                            float3 _1597 = _1043 - in.in_var_TEXCOORD2.xyz;
                            float3 _1598 = _1597 * _1591;
                            float3 _1641;
                            if (_1049)
                            {
                                float3 _1601 = _1594 - _1592;
                                float3 _1602 = _1598 - _1592;
                                float3 _1603 = cross(_1601, _1602);
                                float _1604 = dot(_1603, _1603);
                                float _1605 = dot(_1603, _1592);
                                float3 _1609 = ((_1603 * _1605) / float3(_1604)) - _1592;
                                float _1610 = dot(_1601, _1602);
                                float _1612 = 1.0 / dot(_1601, _1601);
                                float3 _1615 = _1602 - ((_1601 * _1610) * _1612);
                                float _1618 = dot(_1615, _1609) / dot(_1615, _1615);
                                float3 _1633 = float3(float2(0.125) + (float2((dot(_1601, _1609) * _1612) - ((_1610 * _1612) * _1618), _1618) * 0.75), _1024);
                                _1641 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1633.xy, uint(rint(_1633.z)), level(log(2048.0 * (abs(_1605) / powr(_1604, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1641 = float3(1.0);
                            }
                            float3 _1642 = fast::normalize(_1592);
                            float3 _1643 = fast::normalize(_1594);
                            float3 _1644 = fast::normalize(_1595 * _1591);
                            float3 _1645 = fast::normalize(_1598);
                            float _1646 = dot(_1642, _1643);
                            float _1647 = abs(_1646);
                            float _1655 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1647)) * _1647)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1647) * _1647));
                            float _1666 = dot(_1643, _1644);
                            float _1667 = abs(_1666);
                            float _1675 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1667)) * _1667)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1667) * _1667));
                            float _1687 = dot(_1644, _1645);
                            float _1688 = abs(_1687);
                            float _1696 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1688)) * _1688)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1688) * _1688));
                            float _1708 = dot(_1645, _1642);
                            float _1709 = abs(_1708);
                            float _1717 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1709)) * _1709)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1709) * _1709));
                            float3 _1728 = (((cross(_1642, _1643) * ((_1646 > 0.0) ? _1655 : ((0.5 * rsqrt(precise::max(1.0 - (_1646 * _1646), 1.0000000116860974230803549289703e-07))) - _1655))) + (cross(_1643, _1644) * ((_1666 > 0.0) ? _1675 : ((0.5 * rsqrt(precise::max(1.0 - (_1666 * _1666), 1.0000000116860974230803549289703e-07))) - _1675)))) + (cross(_1644, _1645) * ((_1687 > 0.0) ? _1696 : ((0.5 * rsqrt(precise::max(1.0 - (_1687 * _1687), 1.0000000116860974230803549289703e-07))) - _1696)))) + (cross(_1645, _1642) * ((_1708 > 0.0) ? _1717 : ((0.5 * rsqrt(precise::max(1.0 - (_1708 * _1708), 1.0000000116860974230803549289703e-07))) - _1717)));
                            float _1729 = length(_1728);
                            float _1730 = _1728.z;
                            float3x3 _1747 = _1590 * _1088;
                            float3 _1748 = _1059 * _1747;
                            float3 _1749 = _1593 * _1747;
                            float3 _1751 = _1597 * _1747;
                            float3 _1794;
                            if (_1049)
                            {
                                float3 _1754 = _1749 - _1748;
                                float3 _1755 = _1751 - _1748;
                                float3 _1756 = cross(_1754, _1755);
                                float _1757 = dot(_1756, _1756);
                                float _1758 = dot(_1756, _1748);
                                float3 _1762 = ((_1756 * _1758) / float3(_1757)) - _1748;
                                float _1763 = dot(_1754, _1755);
                                float _1765 = 1.0 / dot(_1754, _1754);
                                float3 _1768 = _1755 - ((_1754 * _1763) * _1765);
                                float _1771 = dot(_1768, _1762) / dot(_1768, _1768);
                                float3 _1786 = float3(float2(0.125) + (float2((dot(_1754, _1762) * _1765) - ((_1763 * _1765) * _1771), _1771) * 0.75), _1024);
                                _1794 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1786.xy, uint(rint(_1786.z)), level(log(2048.0 * (abs(_1758) / powr(_1757, 0.75))) * 0.91023921966552734375)).x);
                            }
                            else
                            {
                                _1794 = float3(1.0);
                            }
                            float3 _1795 = fast::normalize(_1748);
                            float3 _1796 = fast::normalize(_1749);
                            float3 _1797 = fast::normalize(_1595 * _1747);
                            float3 _1798 = fast::normalize(_1751);
                            float _1799 = dot(_1795, _1796);
                            float _1800 = abs(_1799);
                            float _1808 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1800)) * _1800)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1800) * _1800));
                            float _1819 = dot(_1796, _1797);
                            float _1820 = abs(_1819);
                            float _1828 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1820)) * _1820)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1820) * _1820));
                            float _1840 = dot(_1797, _1798);
                            float _1841 = abs(_1840);
                            float _1849 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1841)) * _1841)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1841) * _1841));
                            float _1861 = dot(_1798, _1795);
                            float _1862 = abs(_1861);
                            float _1870 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1862)) * _1862)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1862) * _1862));
                            float3 _1881 = (((cross(_1795, _1796) * ((_1799 > 0.0) ? _1808 : ((0.5 * rsqrt(precise::max(1.0 - (_1799 * _1799), 1.0000000116860974230803549289703e-07))) - _1808))) + (cross(_1796, _1797) * ((_1819 > 0.0) ? _1828 : ((0.5 * rsqrt(precise::max(1.0 - (_1819 * _1819), 1.0000000116860974230803549289703e-07))) - _1828)))) + (cross(_1797, _1798) * ((_1840 > 0.0) ? _1849 : ((0.5 * rsqrt(precise::max(1.0 - (_1840 * _1840), 1.0000000116860974230803549289703e-07))) - _1849)))) + (cross(_1798, _1795) * ((_1861 > 0.0) ? _1870 : ((0.5 * rsqrt(precise::max(1.0 - (_1861 * _1861), 1.0000000116860974230803549289703e-07))) - _1870)));
                            float _1882 = length(_1881);
                            float _1883 = _1881.z;
                            _1900 = float3(_1729 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1061 ? (-_1730) : _1730) / _1729) * 0.5) + 0.5, _1729) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1641;
                            _1901 = float3(_1882 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1061 ? (-_1883) : _1883) / _1882) * 0.5) + 0.5, _1882) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1794;
                        }
                        else
                        {
                            float3 _1588;
                            float3 _1589;
                            if (_1045 == 2u)
                            {
                                float3 _1111;
                                float3 _1113;
                                float3 _1115;
                                float3 _1350;
                                do
                                {
                                    float3x3 _1104 = float3x3(_1091, _1092, _400);
                                    float3 _1105 = _1059 * _1104;
                                    float3 _1107 = (_1035 - in.in_var_TEXCOORD2.xyz) * _1104;
                                    float3 _1109 = (_1039 - in.in_var_TEXCOORD2.xyz) * _1104;
                                    _1111 = (_1105 + _1109) * 0.5;
                                    _1113 = (_1107 - _1109) * 0.5;
                                    _1115 = (_1107 - _1105) * 0.5;
                                    float3 _1116 = _1111 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1117 = _1113 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1118 = _1115 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float _1120 = dot(cross(_1117, _1118), _1116);
                                    bool _1121 = _1120 < 9.9999999747524270787835121154785e-07;
                                    if (_1062 && _1121)
                                    {
                                        _1350 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1047 && _1121) && (_1120 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1350 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1131 = dot(_1117, _1117);
                                    float _1132 = dot(_1118, _1118);
                                    float _1133 = dot(_1117, _1118);
                                    float _1135 = _1131 * _1132;
                                    float _1188;
                                    float _1189;
                                    float3 _1190;
                                    float3 _1191;
                                    if ((abs(_1133) / sqrt(_1135)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1148 = _1131 + _1132;
                                        float _1153 = 2.0 * sqrt(((-_1133) * _1133) + _1135);
                                        float _1156 = 0.5 * sqrt(_1148 - _1153);
                                        float _1159 = 0.5 * sqrt(_1148 + _1153);
                                        float _1160 = _1156 + _1159;
                                        float _1161 = _1156 - _1159;
                                        float _1162 = _1160 * _1160;
                                        float _1163 = _1161 * _1161;
                                        float3 _1182;
                                        float3 _1183;
                                        if (_1131 > _1132)
                                        {
                                            float3 _1175 = _1117 * _1133;
                                            _1182 = _1175 + (_1118 * (_1163 - _1131));
                                            _1183 = _1175 + (_1118 * (_1162 - _1131));
                                        }
                                        else
                                        {
                                            float3 _1168 = _1118 * _1133;
                                            _1182 = _1168 + (_1117 * (_1163 - _1132));
                                            _1183 = _1168 + (_1117 * (_1162 - _1132));
                                        }
                                        _1188 = 1.0 / _1163;
                                        _1189 = 1.0 / _1162;
                                        _1190 = fast::normalize(_1182);
                                        _1191 = fast::normalize(_1183);
                                    }
                                    else
                                    {
                                        float _1142 = 1.0 / _1131;
                                        float _1143 = 1.0 / _1132;
                                        _1188 = _1143;
                                        _1189 = _1142;
                                        _1190 = _1118 * sqrt(_1143);
                                        _1191 = _1117 * sqrt(_1142);
                                    }
                                    float3 _1192 = cross(_1191, _1190);
                                    float3 _1198;
                                    if (dot(_1116, _1192) < 0.0)
                                    {
                                        _1198 = _1192 * (-1.0);
                                    }
                                    else
                                    {
                                        _1198 = _1192;
                                    }
                                    float _1199 = dot(_1198, _1116);
                                    float _1201 = dot(_1191, _1116) / _1199;
                                    float _1203 = dot(_1190, _1116) / _1199;
                                    float _1204 = _1199 * _1199;
                                    float _1205 = _1189 * _1204;
                                    float _1206 = _1188 * _1204;
                                    float _1207 = _1205 * _1206;
                                    float _1209 = 1.0 + (_1201 * _1201);
                                    float _1210 = _1203 * _1203;
                                    float4 _1220 = float4(_1207, ((_1207 * (_1209 + _1210)) - _1205) - _1206, (1.0 - (_1205 * _1209)) - (_1206 * (1.0 + _1210)), 1.0);
                                    float2 _1222 = _1220.yz * float2(0.3333333432674407958984375);
                                    float _1224 = _1222.y;
                                    float _1225 = _1222.x;
                                    float _1226 = -_1224;
                                    float _1228 = (_1226 * _1224) + _1225;
                                    float _1229 = -_1225;
                                    float _1231 = (_1229 * _1224) + _1207;
                                    float _1234 = dot(float2(_1224, _1229), float4(_1220.x, _1222.x, _1222.y, _1220.w).xy);
                                    float _1244 = sqrt(dot(float2(4.0 * _1228, -_1231), float3(_1228, _1231, _1234).zy));
                                    float _1247 = precise::atan2(_1244, -((((-2.0) * _1224) * _1228) + _1231)) * 0.3333333432674407958984375;
                                    float _1250 = 2.0 * sqrt(-_1228);
                                    float _1252 = _1250 * cos(_1247);
                                    float _1255 = _1250 * cos(_1247 + 2.0943334102630615234375);
                                    float _1260 = (((_1252 + _1255) > (2.0 * _1224)) ? _1252 : _1255) - _1224;
                                    float _1261 = -_1207;
                                    float _1263 = 2.0 * _1225;
                                    float _1269 = precise::atan2(_1207 * _1244, -((_1261 * _1231) + (_1263 * _1234))) * 0.3333333432674407958984375;
                                    float _1272 = 2.0 * sqrt(-_1234);
                                    float _1274 = _1272 * cos(_1269);
                                    float _1277 = _1272 * cos(_1269 + 2.0943334102630615234375);
                                    float _1281 = (((_1274 + _1277) < _1263) ? _1274 : _1277) + _1225;
                                    float _1284 = ((-_1260) * _1281) - _1261;
                                    float _1292 = _1261 / _1281;
                                    float _1293 = ((_1225 * _1284) - (_1224 * (_1260 * _1261))) / ((_1226 * _1284) + (_1225 * _1281));
                                    float3 _1294 = float3(_1292, _1293, _1260);
                                    float3 _1309;
                                    if ((_1292 < _1293) && (_1292 < _1260))
                                    {
                                        _1309 = _1294.yxz;
                                    }
                                    else
                                    {
                                        float3 _1307;
                                        if ((_1260 < _1292) && (_1260 < _1293))
                                        {
                                            _1307 = _1294.xzy;
                                        }
                                        else
                                        {
                                            _1307 = _1294;
                                        }
                                        _1309 = _1307;
                                    }
                                    float _1324 = -_1309.y;
                                    float _1326 = sqrt(_1324 / _1309.z);
                                    float _1328 = sqrt(_1324 / _1309.x);
                                    float _1336 = (_1326 * _1328) * rsqrt((1.0 + (_1326 * _1326)) * (1.0 + (_1328 * _1328)));
                                    _1350 = float3(_1336 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1205 * _1201) / (_1205 - _1309.y), (_1206 * _1203) / (_1206 - _1309.y), 1.0) * transpose(float3x3(_1191, _1190, _1198))).z * 0.5) + 0.5, _1336) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                float3 _1587;
                                do
                                {
                                    float3 _1353 = _1111 * _1088;
                                    float3 _1354 = _1113 * _1088;
                                    float3 _1355 = _1115 * _1088;
                                    float _1357 = dot(cross(_1354, _1355), _1353);
                                    bool _1358 = _1357 < 9.9999999747524270787835121154785e-07;
                                    if (_1062 && _1358)
                                    {
                                        _1587 = float3(0.0);
                                        break;
                                    }
                                    else
                                    {
                                        if ((_1047 && _1358) && (_1357 > (-9.9999999747524270787835121154785e-07)))
                                        {
                                            _1587 = float3(0.0);
                                            break;
                                        }
                                    }
                                    float _1368 = dot(_1354, _1354);
                                    float _1369 = dot(_1355, _1355);
                                    float _1370 = dot(_1354, _1355);
                                    float _1372 = _1368 * _1369;
                                    float _1425;
                                    float _1426;
                                    float3 _1427;
                                    float3 _1428;
                                    if ((abs(_1370) / sqrt(_1372)) > 0.001000000047497451305389404296875)
                                    {
                                        float _1385 = _1368 + _1369;
                                        float _1390 = 2.0 * sqrt(((-_1370) * _1370) + _1372);
                                        float _1393 = 0.5 * sqrt(_1385 - _1390);
                                        float _1396 = 0.5 * sqrt(_1385 + _1390);
                                        float _1397 = _1393 + _1396;
                                        float _1398 = _1393 - _1396;
                                        float _1399 = _1397 * _1397;
                                        float _1400 = _1398 * _1398;
                                        float3 _1419;
                                        float3 _1420;
                                        if (_1368 > _1369)
                                        {
                                            float3 _1412 = _1354 * _1370;
                                            _1419 = _1412 + (_1355 * (_1400 - _1368));
                                            _1420 = _1412 + (_1355 * (_1399 - _1368));
                                        }
                                        else
                                        {
                                            float3 _1405 = _1355 * _1370;
                                            _1419 = _1405 + (_1354 * (_1400 - _1369));
                                            _1420 = _1405 + (_1354 * (_1399 - _1369));
                                        }
                                        _1425 = 1.0 / _1400;
                                        _1426 = 1.0 / _1399;
                                        _1427 = fast::normalize(_1419);
                                        _1428 = fast::normalize(_1420);
                                    }
                                    else
                                    {
                                        float _1379 = 1.0 / _1368;
                                        float _1380 = 1.0 / _1369;
                                        _1425 = _1380;
                                        _1426 = _1379;
                                        _1427 = _1355 * sqrt(_1380);
                                        _1428 = _1354 * sqrt(_1379);
                                    }
                                    float3 _1429 = cross(_1428, _1427);
                                    float3 _1435;
                                    if (dot(_1353, _1429) < 0.0)
                                    {
                                        _1435 = _1429 * (-1.0);
                                    }
                                    else
                                    {
                                        _1435 = _1429;
                                    }
                                    float _1436 = dot(_1435, _1353);
                                    float _1438 = dot(_1428, _1353) / _1436;
                                    float _1440 = dot(_1427, _1353) / _1436;
                                    float _1441 = _1436 * _1436;
                                    float _1442 = _1426 * _1441;
                                    float _1443 = _1425 * _1441;
                                    float _1444 = _1442 * _1443;
                                    float _1446 = 1.0 + (_1438 * _1438);
                                    float _1447 = _1440 * _1440;
                                    float4 _1457 = float4(_1444, ((_1444 * (_1446 + _1447)) - _1442) - _1443, (1.0 - (_1442 * _1446)) - (_1443 * (1.0 + _1447)), 1.0);
                                    float2 _1459 = _1457.yz * float2(0.3333333432674407958984375);
                                    float _1461 = _1459.y;
                                    float _1462 = _1459.x;
                                    float _1463 = -_1461;
                                    float _1465 = (_1463 * _1461) + _1462;
                                    float _1466 = -_1462;
                                    float _1468 = (_1466 * _1461) + _1444;
                                    float _1471 = dot(float2(_1461, _1466), float4(_1457.x, _1459.x, _1459.y, _1457.w).xy);
                                    float _1481 = sqrt(dot(float2(4.0 * _1465, -_1468), float3(_1465, _1468, _1471).zy));
                                    float _1484 = precise::atan2(_1481, -((((-2.0) * _1461) * _1465) + _1468)) * 0.3333333432674407958984375;
                                    float _1487 = 2.0 * sqrt(-_1465);
                                    float _1489 = _1487 * cos(_1484);
                                    float _1492 = _1487 * cos(_1484 + 2.0943334102630615234375);
                                    float _1497 = (((_1489 + _1492) > (2.0 * _1461)) ? _1489 : _1492) - _1461;
                                    float _1498 = -_1444;
                                    float _1500 = 2.0 * _1462;
                                    float _1506 = precise::atan2(_1444 * _1481, -((_1498 * _1468) + (_1500 * _1471))) * 0.3333333432674407958984375;
                                    float _1509 = 2.0 * sqrt(-_1471);
                                    float _1511 = _1509 * cos(_1506);
                                    float _1514 = _1509 * cos(_1506 + 2.0943334102630615234375);
                                    float _1518 = (((_1511 + _1514) < _1500) ? _1511 : _1514) + _1462;
                                    float _1521 = ((-_1497) * _1518) - _1498;
                                    float _1529 = _1498 / _1518;
                                    float _1530 = ((_1462 * _1521) - (_1461 * (_1497 * _1498))) / ((_1463 * _1521) + (_1462 * _1518));
                                    float3 _1531 = float3(_1529, _1530, _1497);
                                    float3 _1546;
                                    if ((_1529 < _1530) && (_1529 < _1497))
                                    {
                                        _1546 = _1531.yxz;
                                    }
                                    else
                                    {
                                        float3 _1544;
                                        if ((_1497 < _1529) && (_1497 < _1530))
                                        {
                                            _1544 = _1531.xzy;
                                        }
                                        else
                                        {
                                            _1544 = _1531;
                                        }
                                        _1546 = _1544;
                                    }
                                    float _1561 = -_1546.y;
                                    float _1563 = sqrt(_1561 / _1546.z);
                                    float _1565 = sqrt(_1561 / _1546.x);
                                    float _1573 = (_1563 * _1565) * rsqrt((1.0 + (_1563 * _1563)) * (1.0 + (_1565 * _1565)));
                                    _1587 = float3(_1573 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1442 * _1438) / (_1442 - _1546.y), (_1443 * _1440) / (_1443 - _1546.y), 1.0) * transpose(float3x3(_1428, _1427, _1435))).z * 0.5) + 0.5, _1573) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                    break;
                                } while(false);
                                _1588 = _1350;
                                _1589 = _1587;
                            }
                            else
                            {
                                _1588 = float3(0.0);
                                _1589 = float3(0.0);
                            }
                            _1900 = _1588;
                            _1901 = _1589;
                        }
                        _1910 = _1900;
                        _1911 = _1901 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_805].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD2.xyz, _400), 0.0, 1.0)) * _1081.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _1081.y));
                        break;
                    } while(false);
                    _1912 = _1910;
                    _1913 = _1911;
                }
                else
                {
                    float3 _974 = fast::normalize(_428 + _829);
                    float3 _977 = float3(_968);
                    float3 _978 = float3(fast::clamp(dot(_428, _974), 0.0, 1.0));
                    float3 _982 = _447 + (((_978 * 2.0) * _978) * _433);
                    float _983 = _982.x;
                    float3 _984 = float3(1.0) - _977;
                    float _985 = _984.x;
                    float3 _996;
                    _996.x = (_977 * ((mix(1.0, _983, (((_985 * _985) * _985) * _985) * _985) * mix(1.0, _983, _465)) * _446)).x;
                    float _998 = fast::clamp(dot(_400, _974), 0.0, 1.0);
                    float _1002 = (((_998 * _474) - _998) * _998) + 1.0;
                    _1912 = _996;
                    _1913 = (mix(PER_MATERIAL.MatSpecColor.xyz, _503, float3(powr(1.0 - fast::clamp(dot(_829, _974), 0.0, 1.0), 5.0))) * ((_474 / (_1002 * _1002)) * (0.5 / ((_968 * _488) + (_440 * sqrt(((((-_968) * _474) + _968) * _968) + _474)))))) * _968;
                }
                _1919 = _760 + (_1913 * _961);
                _1920 = _762 + (_961 * _1912.x);
            }
            else
            {
                _1919 = _760;
                _1920 = _762;
            }
            _761 = _1919;
            _763 = _1920;
        }
        else
        {
            _761 = _760;
            _763 = _762;
        }
        _758 = _757;
        _765 = _764;
        int _1923;
        uint _1925;
        uint _1926;
        int _1922 = _766;
        for (;;)
        {
            if (_765 < 8u)
            {
                _1923 = int(spvFindLSB(_758 & uint((_1922 < 31) ? (~((1 << ((_1922 + 1) & 31)) - 1)) : 0)));
                if (_1923 >= 0)
                {
                    _767 = _1923;
                    break;
                }
                _1926 = _765 + 1u;
                _1925 = Fwd_TileLightMask._m0[_1926 + _530];
                _1922 = _1923;
                _758 = _1925;
                _765 = _1926;
                continue;
            }
            else
            {
                _767 = _1922;
                break;
            }
        }
        _757 = _758;
        _760 = _761;
        _762 = _763;
        _764 = _765;
        _766 = _767;
        continue;
    }
    float3 _777 = (_762 * (((_366 * _366) * PER_MATERIAL.MatDifColor.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _760;
    float4 _778 = float4(_777.x, _777.y, _777.z, float4(0.0).w);
    float4 _780 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _781 = _780.x;
    _778.w = fast::clamp(powr((_781 * fast::clamp(fast::clamp((_781 * 2.0) - 1.0, 0.0, 1.0) + heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x, 0.0, 1.0)) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.x), PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.y), 0.0, 1.0);
    out.out_var_SV_Target0 = float4(_778.x, _778.y, _778.z, _778.w);
    return out;
}

