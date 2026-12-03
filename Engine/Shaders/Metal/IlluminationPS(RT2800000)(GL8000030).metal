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
    float3 _0EmittanceMapGamma_1_2PomDisplacement_3;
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

constant float3 _162 = {};
constant float3 _163 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> LTCTex_2 [[texture(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> Bump2Tex [[texture(5)]], texture2d<float> smoothnessTex [[texture(6)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(7)]], texture2d<float> BlendTex [[texture(8)]], texture2d<float> LTCTex_1 [[texture(9)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(10)]], texture2d_array<float> Fwd_SpotTexArray [[texture(11)]], texture2d<float> smoothness2Tex [[texture(12)]], texture2d<float> Fwd_RandomRotations [[texture(13)]], texture2d<float> diffuseTex [[texture(14)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(15)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1833;
    do
    {
        float3 _178 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _180 = dot(_178, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _204;
        if (_180)
        {
            float4 _189 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _190 = _189.xyz;
            _204 = _178 * precise::max((_190 * powr(precise::max(dot(_190, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.x - 1.0)).xyz * _189.w, float3(0.0)).xyz;
        }
        else
        {
            _204 = _178;
        }
        if (_180 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1833 = float4(_204.x, _204.y, _204.z, float4(0.0).w);
            break;
        }
        float4 _223 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _224 = float3(_223.y, _223.x, _162.z);
        float2 _225 = _223.yx;
        _224.z = sqrt(fast::clamp(1.0 + dot(_225, -_225), 0.0, 1.0));
        float4 _238 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float4 _246 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _263 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
        float _269 = fast::clamp(powr((in.in_var_COLOR0.w * _263.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
        float2 _273 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float4 _276 = Diffuse2Tex.sample(ssMaterialAnisoHigh, _273);
        float3 _281 = float3(_269);
        float4 _286 = smoothness2Tex.sample(ssMaterialTrilinear, _273);
        float _288 = mix(PER_MATERIAL.MatSpecColor.w * _238.x, _286.x, _269);
        float3 _292 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _281);
        float4 _296 = Bump2Tex.sample(ssMaterialAnisoHigh, _273);
        float3 _297 = float3(_296.y, _296.x, _162.z);
        float2 _298 = _296.yx;
        _297.z = sqrt(fast::clamp(1.0 + dot(_298, -_298), 0.0, 1.0));
        float3 _308 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * mix(_224, _297, _281));
        float2 _313 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _318 = _313 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _321 = int(_318.x);
        int _322 = int(_318.y);
        int3 _324 = int4(_321, _322, 0, 0).xyz;
        float3 _335 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_324.xy), uint(_324.z), 0).x);
        float3 _337 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _339 = fast::clamp(dot(_308, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _341 = 1.0 - precise::min(_288, 1.0);
        float _342 = _341 * _341;
        float3 _344 = fast::normalize(_337 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _348 = abs(dot(_308, _337));
        float _349 = _348 + 9.9999997473787516355514526367188e-06;
        float3 _350 = float3(_339);
        float3 _352 = float3(fast::clamp(dot(_337, _344), 0.0, 1.0));
        float _355 = mix(1.0, 0.662251651287078857421875, _342);
        float3 _356 = float3(0.5 * _342);
        float3 _360 = _356 + (((_352 * 2.0) * _352) * _342);
        float _361 = _360.x;
        float3 _362 = float3(1.0) - _350;
        float _363 = _362.x;
        float3 _369 = float3(1.0) - precise::max(float3(_349), float3(0.100000001490116119384765625));
        float _370 = _369.x;
        float _374 = (((_370 * _370) * _370) * _370) * _370;
        float _380 = 1.0 - _288;
        float _381 = _380 * _380;
        float _382 = precise::max(_381, 0.001000000047497451305389404296875);
        float _383 = _382 * _382;
        float _385 = fast::clamp(dot(_308, _344), 0.0, 1.0);
        float _389 = (((_385 * _383) - _385) * _385) + 1.0;
        float _397 = sqrt((((((-9.9999997473787516355514526367188e-06) - _348) * _383) + _349) * _349) + _383);
        float3 _412 = float3(fast::clamp(dot(_292, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _426 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _428 = _426.x;
        uint _439 = ((uint(_313.y * float(_426.y)) * _428) + uint(_313.x * float(_428))) * 8u;
        float3 _440 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _441 = -_440;
        float _443 = 6.0 - (_288 * 6.0);
        float _445 = fast::clamp(dot(_441, _308), 0.0, 1.0);
        float4 _449 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_445, _288), level(0.0));
        float3 _452 = mix(_449.xxx, _449.yyy, _292);
        float4 _455 = Fwd_RandomRotations.read(uint2(uint2(_318)), 0u);
        float _456 = _455.w;
        float _458 = fast::clamp(1.0 - _456, 0.0, 1.0);
        float _461 = fast::clamp(1.0 - (_456 * 1.5), 0.0, 1.0);
        float _462 = _458 * _458;
        float _464 = precise::max(_461 * _461, 0.300000011920928955078125);
        float _469 = fast::clamp((powr(_445 + _464, _288) - 1.0) + _464, 0.0, 1.0);
        float3 _473;
        float3 _476;
        _473 = ((mix(_292, _412, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _344), 0.0, 1.0), 5.0))) * ((_383 / (_389 * _389)) * (0.5 / ((_339 * _397) + (_349 * sqrt(((((-_339) * _383) + _339) * _339) + _383)))))) * _339) * _335;
        _476 = _335 * (_350 * ((mix(1.0, _361, (((_363 * _363) * _363) * _363) * _363) * mix(1.0, _361, _374)) * _355)).x;
        float3 _474;
        float3 _477;
        float _479;
        int _481;
        uint _483;
        uint _485;
        int _488;
        float _478 = 0.0;
        int _480 = -1;
        uint _482 = Fwd_TileLightMask._m0[_439];
        uint _484 = 0u;
        for (;;)
        {
            _488 = _480;
            _483 = _482;
            _485 = _484;
            int _489;
            uint _491;
            uint _492;
            for (;;)
            {
                if (_485 < 8u)
                {
                    _489 = int(spvFindLSB(_483 & uint((_488 < 31) ? (~((1 << ((_488 + 1) & 31)) - 1)) : 0)));
                    if (_489 >= 0)
                    {
                        _481 = _489;
                        break;
                    }
                    _492 = _485 + 1u;
                    _491 = Fwd_TileLightMask._m0[_492 + _439];
                    _488 = _489;
                    _483 = _491;
                    _485 = _492;
                    continue;
                }
                else
                {
                    _481 = _488;
                    break;
                }
            }
            uint _513 = uint(_481) + (_485 * 32u);
            int _516 = int(Fwd_TiledLightsShadeInfo._m0[_513].lightType);
            if ((_481 < 0) || (_516 > 4))
            {
                break;
            }
            if (((_516 == 1) && (_478 < 1.0)) && true)
            {
                float3 _539 = Fwd_TiledLightsShadeInfo._m0[_513].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _543 = dot(Fwd_TiledLightsShadeInfo._m0[_513].projectorMatrix[0u].xyz, _539);
                float _547 = dot(Fwd_TiledLightsShadeInfo._m0[_513].projectorMatrix[1u].xyz, _539);
                float _551 = dot(Fwd_TiledLightsShadeInfo._m0[_513].projectorMatrix[2u].xyz, _539);
                float3 _552 = float3(_543, _547, _551);
                float3 _663;
                float3 _664;
                float _665;
                if (((abs(_543) < 1.0) && (abs(_547) < 1.0)) && (abs(_551) < 1.0))
                {
                    float3 _563 = _552 * _552;
                    float3 _564 = _563.yzx;
                    float3 _565 = _563.zxy;
                    float3 _578 = (_552 * sqrt((float3(1.0) - ((_564 + _565) * 0.5)) + ((_564 * _565) * 0.3333333432674407958984375))) * 1.0;
                    float _584 = fast::clamp(fast::clamp(1.0 + dot(_578, -_578), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_513].attenuationParams)[1], 0.0, 1.0);
                    float _600 = (1.0 - _478) * (((_584 * _584) * (3.0 - (2.0 * _584))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_513].attenuationParams)[0]);
                    float _602 = float(Fwd_TiledLightsShadeInfo._m0[_513].resIndex & 65535u);
                    float4 _606 = float4(_308, _602);
                    float3 _616 = Fwd_TiledLightsShadeInfo._m0[_513].color.xyz * _600;
                    float3 _627 = fast::normalize(reflect(_440, _308));
                    float3 _633 = select((_539 + Fwd_TiledLightsShadeInfo._m0[_513].shadowMatrix[0u].xyz) / _627, (_539 + Fwd_TiledLightsShadeInfo._m0[_513].shadowMatrix[1u].xyz) / _627, _627 > float3(0.0));
                    float4 _646 = float4((-_539) + (_627 * precise::min(precise::min(_633.x, _633.y), _633.z)), _602);
                    _663 = _473 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _646.xyz, uint(rint(_646.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_513].resIndex >> 24u) & 255u), _443))).xyz) * _452).xyz * _616) * _469) * Fwd_TiledLightsShadeInfo._m0[_513].color.w);
                    _664 = _476 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _606.xyz, uint(rint(_606.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_513].resIndex >> 16u) & 255u))).xyz).xyz * _616) * _462);
                    _665 = _478 + _600;
                }
                else
                {
                    _663 = _473;
                    _664 = _476;
                    _665 = _478;
                }
                _474 = _663;
                _477 = _664;
                _479 = _665;
            }
            else
            {
                _474 = _473;
                _477 = _476;
                _479 = _478;
            }
            _473 = _474;
            _476 = _477;
            _478 = _479;
            _480 = _481;
            _482 = _483;
            _484 = _485;
            continue;
        }
        float3 _669;
        float3 _671;
        _669 = _473;
        _671 = _476;
        uint _667;
        float3 _670;
        float3 _672;
        uint _674;
        int _676;
        uint _666 = _483;
        uint _673 = _485;
        int _675 = _481;
        for (;;)
        {
            if (_675 < 0)
            {
                break;
            }
            uint _693 = uint(_675) + (_673 * 32u);
            int _696 = int(Fwd_TiledLightsShadeInfo._m0[_693].lightType);
            float3 _707 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _708 = Fwd_TiledLightsShadeInfo._m0[_693].posRad.xyz - _707;
            float _711 = length(_708);
            if ((true && (_696 > 4)) && (_711 < Fwd_TiledLightsShadeInfo._m0[_693].posRad.w))
            {
                float3 _717 = fast::normalize(_708);
                float _726 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_693].posRad.w - _711) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_693].posRad.w), 0.0, 1.0);
                float _730 = 1.0 + (precise::max(_711 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_693].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_693].attenuationParams)[0]);
                float _733 = (_726 * _726) / (_730 * _730);
                float3 _734 = Fwd_TiledLightsShadeInfo._m0[_693].color.xyz * _733;
                float3 _831;
                bool _832;
                bool _833;
                if (_696 == 6)
                {
                    float3 _828;
                    bool _829;
                    bool _830;
                    if (_733 > 0.0)
                    {
                        float4 _792 = float4(_707, 1.0) * Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix;
                        float _793 = _792.w;
                        float2 _796 = _792.xy / float2(_793);
                        float _798 = _796.x;
                        float _799 = _796.y;
                        bool _805 = ((_793 < 0.0) || (precise::min(_798, _799) < 0.0)) || (precise::max(_798, _799) > 1.0);
                        float3 _822;
                        if (_805)
                        {
                            _822 = _734;
                        }
                        else
                        {
                            float3 _816 = float3(_798, _799, float(Fwd_TiledLightsShadeInfo._m0[_693].resIndex & 65535u));
                            _822 = _734 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _816.xy, uint(rint(_816.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_693].resIndex >> 16u) & 255u))).xxx;
                        }
                        _828 = _822;
                        _829 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_693].shadowParams)[0] > 0.0) ? true : false;
                        _830 = _805 ? true : false;
                    }
                    else
                    {
                        _828 = _734;
                        _829 = false;
                        _830 = false;
                    }
                    _831 = _828;
                    _832 = _829;
                    _833 = _830;
                }
                else
                {
                    bool _739 = _696 == 7;
                    bool _781;
                    if (_739)
                    {
                        float3 _742 = abs(_708);
                        float _743 = _742.x;
                        float _744 = _742.y;
                        float _746 = _742.z;
                        _781 = Fwd_TiledLightsShadeInfo._m0[_693].resIndex != uint((((int(_743 > _744) * int(_743 > _746)) * int(_708.x == _743)) + ((int(_743 <= _744) * int(_744 > _746)) * (2 + int(_708.y == _744)))) + ((int(_743 <= _746) * int(_744 <= _746)) * (4 + int(_708.z == _746))));
                    }
                    else
                    {
                        _781 = false;
                    }
                    _831 = _734;
                    _832 = _739 ? true : false;
                    _833 = _781;
                }
                float3 _1807;
                float3 _1808;
                if (!_833)
                {
                    float _848;
                    if (_832)
                    {
                        uint3 _843 = uint3(int3(_321, _322, int(Fwd_TiledLightsShadeInfo._m0[_693].shadowMaskIndex)));
                        _848 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_843.xy), uint(_843.z), 0u)).x;
                    }
                    else
                    {
                        _848 = 1.0;
                    }
                    float3 _849 = _831 * _848;
                    float _856 = fast::clamp(dot(_308, _717), 0.0, 1.0);
                    float3 _1800;
                    float3 _1801;
                    if (_696 == 8)
                    {
                        float _912 = float(Fwd_TiledLightsShadeInfo._m0[_693].resIndex & 65535u);
                        float3 _1798;
                        float3 _1799;
                        do
                        {
                            float3 _919 = float3(Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[0].z);
                            float3 _923 = float3(Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[1].z);
                            float3 _927 = float3(Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[2].z);
                            float3 _931 = float3(Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[3].z);
                            uint _933 = uint(Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[0].w);
                            bool _935 = Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[1].w != 0.0;
                            bool _937 = Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[2].w != 0.0;
                            float3 _947 = _919 - in.in_var_TEXCOORD3.xyz;
                            bool _949 = dot(_947, cross(_923 - _919, _931 - _919)) < 0.0;
                            bool _950 = !_935;
                            if (_949 && _950)
                            {
                                _1798 = float3(0.0);
                                _1799 = float3(0.0);
                                break;
                            }
                            float _956 = fast::clamp(dot(_308, _441), 0.0, 1.0);
                            float2 _961 = (float2(precise::max(_381, 0.0199999995529651641845703125), sqrt(1.0 - _956)) * 0.984375) + float2(0.0078125);
                            float4 _965 = LTCTex_1.sample(SampStateTrilinearClamp, _961, level(0.0));
                            float4 _969 = LTCTex_2.sample(SampStateTrilinearClamp, _961, level(0.0));
                            float3x3 _976 = float3x3(float3(_965.x, 0.0, _965.z), float3(0.0, 1.0, 0.0), float3(_965.y, 0.0, _965.w));
                            float3 _979 = fast::normalize(_441 - (_308 * _956));
                            float3 _980 = cross(_308, _979);
                            float3 _1788;
                            float3 _1789;
                            if (_933 == 1u)
                            {
                                float3x3 _1478 = float3x3(_979, _980, _308);
                                float3x3 _1479 = _1478 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1480 = _947 * _1479;
                                float3 _1481 = _923 - in.in_var_TEXCOORD3.xyz;
                                float3 _1482 = _1481 * _1479;
                                float3 _1483 = _927 - in.in_var_TEXCOORD3.xyz;
                                float3 _1485 = _931 - in.in_var_TEXCOORD3.xyz;
                                float3 _1486 = _1485 * _1479;
                                float3 _1529;
                                if (_937)
                                {
                                    float3 _1489 = _1482 - _1480;
                                    float3 _1490 = _1486 - _1480;
                                    float3 _1491 = cross(_1489, _1490);
                                    float _1492 = dot(_1491, _1491);
                                    float _1493 = dot(_1491, _1480);
                                    float3 _1497 = ((_1491 * _1493) / float3(_1492)) - _1480;
                                    float _1498 = dot(_1489, _1490);
                                    float _1500 = 1.0 / dot(_1489, _1489);
                                    float3 _1503 = _1490 - ((_1489 * _1498) * _1500);
                                    float _1506 = dot(_1503, _1497) / dot(_1503, _1503);
                                    float3 _1521 = float3(float2(0.125) + (float2((dot(_1489, _1497) * _1500) - ((_1498 * _1500) * _1506), _1506) * 0.75), _912);
                                    _1529 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1521.xy, uint(rint(_1521.z)), level(log(2048.0 * (abs(_1493) / powr(_1492, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1529 = float3(1.0);
                                }
                                float3 _1530 = fast::normalize(_1480);
                                float3 _1531 = fast::normalize(_1482);
                                float3 _1532 = fast::normalize(_1483 * _1479);
                                float3 _1533 = fast::normalize(_1486);
                                float _1534 = dot(_1530, _1531);
                                float _1535 = abs(_1534);
                                float _1543 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1535)) * _1535)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1535) * _1535));
                                float _1554 = dot(_1531, _1532);
                                float _1555 = abs(_1554);
                                float _1563 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1555)) * _1555)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1555) * _1555));
                                float _1575 = dot(_1532, _1533);
                                float _1576 = abs(_1575);
                                float _1584 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1576)) * _1576)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1576) * _1576));
                                float _1596 = dot(_1533, _1530);
                                float _1597 = abs(_1596);
                                float _1605 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1597)) * _1597)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1597) * _1597));
                                float3 _1616 = (((cross(_1530, _1531) * ((_1534 > 0.0) ? _1543 : ((0.5 * rsqrt(precise::max(1.0 - (_1534 * _1534), 1.0000000116860974230803549289703e-07))) - _1543))) + (cross(_1531, _1532) * ((_1554 > 0.0) ? _1563 : ((0.5 * rsqrt(precise::max(1.0 - (_1554 * _1554), 1.0000000116860974230803549289703e-07))) - _1563)))) + (cross(_1532, _1533) * ((_1575 > 0.0) ? _1584 : ((0.5 * rsqrt(precise::max(1.0 - (_1575 * _1575), 1.0000000116860974230803549289703e-07))) - _1584)))) + (cross(_1533, _1530) * ((_1596 > 0.0) ? _1605 : ((0.5 * rsqrt(precise::max(1.0 - (_1596 * _1596), 1.0000000116860974230803549289703e-07))) - _1605)));
                                float _1617 = length(_1616);
                                float _1618 = _1616.z;
                                float3x3 _1635 = _1478 * _976;
                                float3 _1636 = _947 * _1635;
                                float3 _1637 = _1481 * _1635;
                                float3 _1639 = _1485 * _1635;
                                float3 _1682;
                                if (_937)
                                {
                                    float3 _1642 = _1637 - _1636;
                                    float3 _1643 = _1639 - _1636;
                                    float3 _1644 = cross(_1642, _1643);
                                    float _1645 = dot(_1644, _1644);
                                    float _1646 = dot(_1644, _1636);
                                    float3 _1650 = ((_1644 * _1646) / float3(_1645)) - _1636;
                                    float _1651 = dot(_1642, _1643);
                                    float _1653 = 1.0 / dot(_1642, _1642);
                                    float3 _1656 = _1643 - ((_1642 * _1651) * _1653);
                                    float _1659 = dot(_1656, _1650) / dot(_1656, _1656);
                                    float3 _1674 = float3(float2(0.125) + (float2((dot(_1642, _1650) * _1653) - ((_1651 * _1653) * _1659), _1659) * 0.75), _912);
                                    _1682 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1674.xy, uint(rint(_1674.z)), level(log(2048.0 * (abs(_1646) / powr(_1645, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1682 = float3(1.0);
                                }
                                float3 _1683 = fast::normalize(_1636);
                                float3 _1684 = fast::normalize(_1637);
                                float3 _1685 = fast::normalize(_1483 * _1635);
                                float3 _1686 = fast::normalize(_1639);
                                float _1687 = dot(_1683, _1684);
                                float _1688 = abs(_1687);
                                float _1696 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1688)) * _1688)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1688) * _1688));
                                float _1707 = dot(_1684, _1685);
                                float _1708 = abs(_1707);
                                float _1716 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1708)) * _1708)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1708) * _1708));
                                float _1728 = dot(_1685, _1686);
                                float _1729 = abs(_1728);
                                float _1737 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1729)) * _1729)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1729) * _1729));
                                float _1749 = dot(_1686, _1683);
                                float _1750 = abs(_1749);
                                float _1758 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1750)) * _1750)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1750) * _1750));
                                float3 _1769 = (((cross(_1683, _1684) * ((_1687 > 0.0) ? _1696 : ((0.5 * rsqrt(precise::max(1.0 - (_1687 * _1687), 1.0000000116860974230803549289703e-07))) - _1696))) + (cross(_1684, _1685) * ((_1707 > 0.0) ? _1716 : ((0.5 * rsqrt(precise::max(1.0 - (_1707 * _1707), 1.0000000116860974230803549289703e-07))) - _1716)))) + (cross(_1685, _1686) * ((_1728 > 0.0) ? _1737 : ((0.5 * rsqrt(precise::max(1.0 - (_1728 * _1728), 1.0000000116860974230803549289703e-07))) - _1737)))) + (cross(_1686, _1683) * ((_1749 > 0.0) ? _1758 : ((0.5 * rsqrt(precise::max(1.0 - (_1749 * _1749), 1.0000000116860974230803549289703e-07))) - _1758)));
                                float _1770 = length(_1769);
                                float _1771 = _1769.z;
                                _1788 = float3(_1617 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_949 ? (-_1618) : _1618) / _1617) * 0.5) + 0.5, _1617) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1529;
                                _1789 = float3(_1770 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_949 ? (-_1771) : _1771) / _1770) * 0.5) + 0.5, _1770) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1682;
                            }
                            else
                            {
                                float3 _1476;
                                float3 _1477;
                                if (_933 == 2u)
                                {
                                    float3 _999;
                                    float3 _1001;
                                    float3 _1003;
                                    float3 _1238;
                                    do
                                    {
                                        float3x3 _992 = float3x3(_979, _980, _308);
                                        float3 _993 = _947 * _992;
                                        float3 _995 = (_923 - in.in_var_TEXCOORD3.xyz) * _992;
                                        float3 _997 = (_927 - in.in_var_TEXCOORD3.xyz) * _992;
                                        _999 = (_993 + _997) * 0.5;
                                        _1001 = (_995 - _997) * 0.5;
                                        _1003 = (_995 - _993) * 0.5;
                                        float3 _1004 = _999 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1005 = _1001 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1006 = _1003 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1008 = dot(cross(_1005, _1006), _1004);
                                        bool _1009 = _1008 < 9.9999999747524270787835121154785e-07;
                                        if (_950 && _1009)
                                        {
                                            _1238 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_935 && _1009) && (_1008 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1238 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1019 = dot(_1005, _1005);
                                        float _1020 = dot(_1006, _1006);
                                        float _1021 = dot(_1005, _1006);
                                        float _1023 = _1019 * _1020;
                                        float _1076;
                                        float _1077;
                                        float3 _1078;
                                        float3 _1079;
                                        if ((abs(_1021) / sqrt(_1023)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1036 = _1019 + _1020;
                                            float _1041 = 2.0 * sqrt(((-_1021) * _1021) + _1023);
                                            float _1044 = 0.5 * sqrt(_1036 - _1041);
                                            float _1047 = 0.5 * sqrt(_1036 + _1041);
                                            float _1048 = _1044 + _1047;
                                            float _1049 = _1044 - _1047;
                                            float _1050 = _1048 * _1048;
                                            float _1051 = _1049 * _1049;
                                            float3 _1070;
                                            float3 _1071;
                                            if (_1019 > _1020)
                                            {
                                                float3 _1063 = _1005 * _1021;
                                                _1070 = _1063 + (_1006 * (_1051 - _1019));
                                                _1071 = _1063 + (_1006 * (_1050 - _1019));
                                            }
                                            else
                                            {
                                                float3 _1056 = _1006 * _1021;
                                                _1070 = _1056 + (_1005 * (_1051 - _1020));
                                                _1071 = _1056 + (_1005 * (_1050 - _1020));
                                            }
                                            _1076 = 1.0 / _1051;
                                            _1077 = 1.0 / _1050;
                                            _1078 = fast::normalize(_1070);
                                            _1079 = fast::normalize(_1071);
                                        }
                                        else
                                        {
                                            float _1030 = 1.0 / _1019;
                                            float _1031 = 1.0 / _1020;
                                            _1076 = _1031;
                                            _1077 = _1030;
                                            _1078 = _1006 * sqrt(_1031);
                                            _1079 = _1005 * sqrt(_1030);
                                        }
                                        float3 _1080 = cross(_1079, _1078);
                                        float3 _1086;
                                        if (dot(_1004, _1080) < 0.0)
                                        {
                                            _1086 = _1080 * (-1.0);
                                        }
                                        else
                                        {
                                            _1086 = _1080;
                                        }
                                        float _1087 = dot(_1086, _1004);
                                        float _1089 = dot(_1079, _1004) / _1087;
                                        float _1091 = dot(_1078, _1004) / _1087;
                                        float _1092 = _1087 * _1087;
                                        float _1093 = _1077 * _1092;
                                        float _1094 = _1076 * _1092;
                                        float _1095 = _1093 * _1094;
                                        float _1097 = 1.0 + (_1089 * _1089);
                                        float _1098 = _1091 * _1091;
                                        float4 _1108 = float4(_1095, ((_1095 * (_1097 + _1098)) - _1093) - _1094, (1.0 - (_1093 * _1097)) - (_1094 * (1.0 + _1098)), 1.0);
                                        float2 _1110 = _1108.yz * float2(0.3333333432674407958984375);
                                        float _1112 = _1110.y;
                                        float _1113 = _1110.x;
                                        float _1114 = -_1112;
                                        float _1116 = (_1114 * _1112) + _1113;
                                        float _1117 = -_1113;
                                        float _1119 = (_1117 * _1112) + _1095;
                                        float _1122 = dot(float2(_1112, _1117), float4(_1108.x, _1110.x, _1110.y, _1108.w).xy);
                                        float _1132 = sqrt(dot(float2(4.0 * _1116, -_1119), float3(_1116, _1119, _1122).zy));
                                        float _1135 = precise::atan2(_1132, -((((-2.0) * _1112) * _1116) + _1119)) * 0.3333333432674407958984375;
                                        float _1138 = 2.0 * sqrt(-_1116);
                                        float _1140 = _1138 * cos(_1135);
                                        float _1143 = _1138 * cos(_1135 + 2.0943334102630615234375);
                                        float _1148 = (((_1140 + _1143) > (2.0 * _1112)) ? _1140 : _1143) - _1112;
                                        float _1149 = -_1095;
                                        float _1151 = 2.0 * _1113;
                                        float _1157 = precise::atan2(_1095 * _1132, -((_1149 * _1119) + (_1151 * _1122))) * 0.3333333432674407958984375;
                                        float _1160 = 2.0 * sqrt(-_1122);
                                        float _1162 = _1160 * cos(_1157);
                                        float _1165 = _1160 * cos(_1157 + 2.0943334102630615234375);
                                        float _1169 = (((_1162 + _1165) < _1151) ? _1162 : _1165) + _1113;
                                        float _1172 = ((-_1148) * _1169) - _1149;
                                        float _1180 = _1149 / _1169;
                                        float _1181 = ((_1113 * _1172) - (_1112 * (_1148 * _1149))) / ((_1114 * _1172) + (_1113 * _1169));
                                        float3 _1182 = float3(_1180, _1181, _1148);
                                        float3 _1197;
                                        if ((_1180 < _1181) && (_1180 < _1148))
                                        {
                                            _1197 = _1182.yxz;
                                        }
                                        else
                                        {
                                            float3 _1195;
                                            if ((_1148 < _1180) && (_1148 < _1181))
                                            {
                                                _1195 = _1182.xzy;
                                            }
                                            else
                                            {
                                                _1195 = _1182;
                                            }
                                            _1197 = _1195;
                                        }
                                        float _1212 = -_1197.y;
                                        float _1214 = sqrt(_1212 / _1197.z);
                                        float _1216 = sqrt(_1212 / _1197.x);
                                        float _1224 = (_1214 * _1216) * rsqrt((1.0 + (_1214 * _1214)) * (1.0 + (_1216 * _1216)));
                                        _1238 = float3(_1224 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1093 * _1089) / (_1093 - _1197.y), (_1094 * _1091) / (_1094 - _1197.y), 1.0) * transpose(float3x3(_1079, _1078, _1086))).z * 0.5) + 0.5, _1224) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1475;
                                    do
                                    {
                                        float3 _1241 = _999 * _976;
                                        float3 _1242 = _1001 * _976;
                                        float3 _1243 = _1003 * _976;
                                        float _1245 = dot(cross(_1242, _1243), _1241);
                                        bool _1246 = _1245 < 9.9999999747524270787835121154785e-07;
                                        if (_950 && _1246)
                                        {
                                            _1475 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_935 && _1246) && (_1245 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1475 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1256 = dot(_1242, _1242);
                                        float _1257 = dot(_1243, _1243);
                                        float _1258 = dot(_1242, _1243);
                                        float _1260 = _1256 * _1257;
                                        float _1313;
                                        float _1314;
                                        float3 _1315;
                                        float3 _1316;
                                        if ((abs(_1258) / sqrt(_1260)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1273 = _1256 + _1257;
                                            float _1278 = 2.0 * sqrt(((-_1258) * _1258) + _1260);
                                            float _1281 = 0.5 * sqrt(_1273 - _1278);
                                            float _1284 = 0.5 * sqrt(_1273 + _1278);
                                            float _1285 = _1281 + _1284;
                                            float _1286 = _1281 - _1284;
                                            float _1287 = _1285 * _1285;
                                            float _1288 = _1286 * _1286;
                                            float3 _1307;
                                            float3 _1308;
                                            if (_1256 > _1257)
                                            {
                                                float3 _1300 = _1242 * _1258;
                                                _1307 = _1300 + (_1243 * (_1288 - _1256));
                                                _1308 = _1300 + (_1243 * (_1287 - _1256));
                                            }
                                            else
                                            {
                                                float3 _1293 = _1243 * _1258;
                                                _1307 = _1293 + (_1242 * (_1288 - _1257));
                                                _1308 = _1293 + (_1242 * (_1287 - _1257));
                                            }
                                            _1313 = 1.0 / _1288;
                                            _1314 = 1.0 / _1287;
                                            _1315 = fast::normalize(_1307);
                                            _1316 = fast::normalize(_1308);
                                        }
                                        else
                                        {
                                            float _1267 = 1.0 / _1256;
                                            float _1268 = 1.0 / _1257;
                                            _1313 = _1268;
                                            _1314 = _1267;
                                            _1315 = _1243 * sqrt(_1268);
                                            _1316 = _1242 * sqrt(_1267);
                                        }
                                        float3 _1317 = cross(_1316, _1315);
                                        float3 _1323;
                                        if (dot(_1241, _1317) < 0.0)
                                        {
                                            _1323 = _1317 * (-1.0);
                                        }
                                        else
                                        {
                                            _1323 = _1317;
                                        }
                                        float _1324 = dot(_1323, _1241);
                                        float _1326 = dot(_1316, _1241) / _1324;
                                        float _1328 = dot(_1315, _1241) / _1324;
                                        float _1329 = _1324 * _1324;
                                        float _1330 = _1314 * _1329;
                                        float _1331 = _1313 * _1329;
                                        float _1332 = _1330 * _1331;
                                        float _1334 = 1.0 + (_1326 * _1326);
                                        float _1335 = _1328 * _1328;
                                        float4 _1345 = float4(_1332, ((_1332 * (_1334 + _1335)) - _1330) - _1331, (1.0 - (_1330 * _1334)) - (_1331 * (1.0 + _1335)), 1.0);
                                        float2 _1347 = _1345.yz * float2(0.3333333432674407958984375);
                                        float _1349 = _1347.y;
                                        float _1350 = _1347.x;
                                        float _1351 = -_1349;
                                        float _1353 = (_1351 * _1349) + _1350;
                                        float _1354 = -_1350;
                                        float _1356 = (_1354 * _1349) + _1332;
                                        float _1359 = dot(float2(_1349, _1354), float4(_1345.x, _1347.x, _1347.y, _1345.w).xy);
                                        float _1369 = sqrt(dot(float2(4.0 * _1353, -_1356), float3(_1353, _1356, _1359).zy));
                                        float _1372 = precise::atan2(_1369, -((((-2.0) * _1349) * _1353) + _1356)) * 0.3333333432674407958984375;
                                        float _1375 = 2.0 * sqrt(-_1353);
                                        float _1377 = _1375 * cos(_1372);
                                        float _1380 = _1375 * cos(_1372 + 2.0943334102630615234375);
                                        float _1385 = (((_1377 + _1380) > (2.0 * _1349)) ? _1377 : _1380) - _1349;
                                        float _1386 = -_1332;
                                        float _1388 = 2.0 * _1350;
                                        float _1394 = precise::atan2(_1332 * _1369, -((_1386 * _1356) + (_1388 * _1359))) * 0.3333333432674407958984375;
                                        float _1397 = 2.0 * sqrt(-_1359);
                                        float _1399 = _1397 * cos(_1394);
                                        float _1402 = _1397 * cos(_1394 + 2.0943334102630615234375);
                                        float _1406 = (((_1399 + _1402) < _1388) ? _1399 : _1402) + _1350;
                                        float _1409 = ((-_1385) * _1406) - _1386;
                                        float _1417 = _1386 / _1406;
                                        float _1418 = ((_1350 * _1409) - (_1349 * (_1385 * _1386))) / ((_1351 * _1409) + (_1350 * _1406));
                                        float3 _1419 = float3(_1417, _1418, _1385);
                                        float3 _1434;
                                        if ((_1417 < _1418) && (_1417 < _1385))
                                        {
                                            _1434 = _1419.yxz;
                                        }
                                        else
                                        {
                                            float3 _1432;
                                            if ((_1385 < _1417) && (_1385 < _1418))
                                            {
                                                _1432 = _1419.xzy;
                                            }
                                            else
                                            {
                                                _1432 = _1419;
                                            }
                                            _1434 = _1432;
                                        }
                                        float _1449 = -_1434.y;
                                        float _1451 = sqrt(_1449 / _1434.z);
                                        float _1453 = sqrt(_1449 / _1434.x);
                                        float _1461 = (_1451 * _1453) * rsqrt((1.0 + (_1451 * _1451)) * (1.0 + (_1453 * _1453)));
                                        _1475 = float3(_1461 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1330 * _1326) / (_1330 - _1434.y), (_1331 * _1328) / (_1331 - _1434.y), 1.0) * transpose(float3x3(_1316, _1315, _1323))).z * 0.5) + 0.5, _1461) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1476 = _1238;
                                    _1477 = _1475;
                                }
                                else
                                {
                                    _1476 = float3(0.0);
                                    _1477 = float3(0.0);
                                }
                                _1788 = _1476;
                                _1789 = _1477;
                            }
                            _1798 = _1788;
                            _1799 = _1789 * (((_292 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_693].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _308), 0.0, 1.0)) * _969.x) + ((float3(1.0) - _292) * _969.y));
                            break;
                        } while(false);
                        _1800 = _1798;
                        _1801 = _1799;
                    }
                    else
                    {
                        float3 _862 = fast::normalize(_337 + _717);
                        float3 _865 = float3(_856);
                        float3 _866 = float3(fast::clamp(dot(_337, _862), 0.0, 1.0));
                        float3 _870 = _356 + (((_866 * 2.0) * _866) * _342);
                        float _871 = _870.x;
                        float3 _872 = float3(1.0) - _865;
                        float _873 = _872.x;
                        float3 _884;
                        _884.x = (_865 * ((mix(1.0, _871, (((_873 * _873) * _873) * _873) * _873) * mix(1.0, _871, _374)) * _355)).x;
                        float _886 = fast::clamp(dot(_308, _862), 0.0, 1.0);
                        float _890 = (((_886 * _383) - _886) * _886) + 1.0;
                        _1800 = _884;
                        _1801 = (mix(_292, _412, float3(powr(1.0 - fast::clamp(dot(_717, _862), 0.0, 1.0), 5.0))) * ((_383 / (_890 * _890)) * (0.5 / ((_856 * _397) + (_349 * sqrt(((((-_856) * _383) + _856) * _856) + _383)))))) * _856;
                    }
                    _1807 = _669 + (_1801 * _849);
                    _1808 = _671 + (_849 * _1800.x);
                }
                else
                {
                    _1807 = _669;
                    _1808 = _671;
                }
                _670 = _1807;
                _672 = _1808;
            }
            else
            {
                _670 = _669;
                _672 = _671;
            }
            _667 = _666;
            _674 = _673;
            int _1811;
            uint _1813;
            uint _1814;
            int _1810 = _675;
            for (;;)
            {
                if (_674 < 8u)
                {
                    _1811 = int(spvFindLSB(_667 & uint((_1810 < 31) ? (~((1 << ((_1810 + 1) & 31)) - 1)) : 0)));
                    if (_1811 >= 0)
                    {
                        _676 = _1811;
                        break;
                    }
                    _1814 = _674 + 1u;
                    _1813 = Fwd_TileLightMask._m0[_1814 + _439];
                    _1810 = _1811;
                    _667 = _1813;
                    _674 = _1814;
                    continue;
                }
                else
                {
                    _676 = _1810;
                    break;
                }
            }
            _666 = _667;
            _669 = _670;
            _671 = _672;
            _673 = _674;
            _675 = _676;
            continue;
        }
        float3 _687 = ((_671 * (mix(PER_MATERIAL.MatDifColor.xyz * _246.xyz, float3(_276.xyz), _281) * fast::clamp(1.0 - dot(_292, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _669) + _204;
        float4 _688 = float4(_687.x, _687.y, _687.z, float4(0.0).w);
        _688.w = 1.0;
        _1833 = float4(_688.x, _688.y, _688.z, _688.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1833;
    return out;
}

