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

constant float3 _158 = {};
constant float3 _159 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> specularTex [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(6)]], texture2d<float> LTCTex_1 [[texture(7)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(8)]], texture2d_array<float> Fwd_SpotTexArray [[texture(9)]], texture2d<float> Fwd_RandomRotations [[texture(10)]], texture2d<float> diffuseTex [[texture(11)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(12)]], texture_buffer<uint> Fwd_TileLightMask [[texture(13)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1794;
    do
    {
        float3 _174 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _176 = dot(_174, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _200;
        if (_176)
        {
            float4 _185 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _186 = _185.xyz;
            _200 = _174 * precise::max((_186 * powr(precise::max(dot(_186, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _185.w, float3(0.0)).xyz;
        }
        else
        {
            _200 = _174;
        }
        if (_176 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1794 = float4(_200.x, _200.y, _200.z, float4(0.0).w);
            break;
        }
        if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
        {
            discard_fragment();
        }
        float4 _230 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _231 = float3(_230.y, _230.x, _158.z);
        float2 _232 = _230.yx;
        _231.z = sqrt(fast::clamp(1.0 + dot(_232, -_232), 0.0, 1.0));
        float4 _245 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _247 = PER_MATERIAL.MatSpecColor.w * _245.x;
        float4 _253 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _261 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _263 = PER_MATERIAL.MatSpecColor.xyz * _261.xyz;
        float3 _266 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _231);
        float2 _271 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _276 = _271 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _279 = int(_276.x);
        int _280 = int(_276.y);
        int3 _282 = int4(_279, _280, 0, 0).xyz;
        float3 _293 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_282.xy), uint(_282.z), 0).x);
        float3 _295 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _297 = fast::clamp(dot(_266, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _299 = 1.0 - precise::min(_247, 1.0);
        float _300 = _299 * _299;
        float3 _302 = fast::normalize(_295 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _306 = abs(dot(_266, _295));
        float _307 = _306 + 9.9999997473787516355514526367188e-06;
        float3 _308 = float3(_297);
        float3 _310 = float3(fast::clamp(dot(_295, _302), 0.0, 1.0));
        float _313 = mix(1.0, 0.662251651287078857421875, _300);
        float3 _314 = float3(0.5 * _300);
        float3 _318 = _314 + (((_310 * 2.0) * _310) * _300);
        float _319 = _318.x;
        float3 _320 = float3(1.0) - _308;
        float _321 = _320.x;
        float3 _327 = float3(1.0) - precise::max(float3(_307), float3(0.100000001490116119384765625));
        float _328 = _327.x;
        float _332 = (((_328 * _328) * _328) * _328) * _328;
        float _338 = 1.0 - _247;
        float _339 = _338 * _338;
        float _340 = precise::max(_339, 0.001000000047497451305389404296875);
        float _341 = _340 * _340;
        float _343 = fast::clamp(dot(_266, _302), 0.0, 1.0);
        float _347 = (((_343 * _341) - _343) * _343) + 1.0;
        float _355 = sqrt((((((-9.9999997473787516355514526367188e-06) - _306) * _341) + _307) * _307) + _341);
        float3 _370 = float3(fast::clamp(dot(_263, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _384 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _386 = _384.x;
        uint _397 = ((uint(_271.y * float(_384.y)) * _386) + uint(_271.x * float(_386))) * 8u;
        float3 _398 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _399 = -_398;
        float _401 = 6.0 - (_247 * 6.0);
        float _403 = fast::clamp(dot(_399, _266), 0.0, 1.0);
        float4 _407 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_403, _247), level(0.0));
        float3 _410 = mix(_407.xxx, _407.yyy, _263);
        float4 _413 = Fwd_RandomRotations.read(uint2(uint2(_276)), 0u);
        float _414 = _413.w;
        float _416 = fast::clamp(1.0 - _414, 0.0, 1.0);
        float _419 = fast::clamp(1.0 - (_414 * 1.5), 0.0, 1.0);
        float _420 = _416 * _416;
        float _422 = precise::max(_419 * _419, 0.300000011920928955078125);
        float _427 = fast::clamp((powr(_403 + _422, _247) - 1.0) + _422, 0.0, 1.0);
        uint4 _429 = Fwd_TileLightMask.read(uint(_397));
        uint _430 = _429.x;
        float3 _432;
        float3 _435;
        _432 = ((mix(_263, _370, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _302), 0.0, 1.0), 5.0))) * ((_341 / (_347 * _347)) * (0.5 / ((_297 * _355) + (_307 * sqrt(((((-_297) * _341) + _297) * _297) + _341)))))) * _297) * _293;
        _435 = _293 * (_308 * ((mix(1.0, _319, (((_321 * _321) * _321) * _321) * _321) * mix(1.0, _319, _332)) * _313)).x;
        float3 _433;
        float3 _436;
        float _438;
        int _440;
        uint _442;
        uint _444;
        int _447;
        float _437 = 0.0;
        int _439 = -1;
        uint _441 = _430;
        uint _443 = 0u;
        for (;;)
        {
            _447 = _439;
            _442 = _441;
            _444 = _443;
            int _448;
            uint _450;
            uint _451;
            for (;;)
            {
                if (_444 < 8u)
                {
                    _448 = int(spvFindLSB(_442 & uint((_447 < 31) ? (~((1 << ((_447 + 1) & 31)) - 1)) : 0)));
                    if (_448 >= 0)
                    {
                        _440 = _448;
                        break;
                    }
                    _451 = _444 + 1u;
                    _450 = Fwd_TileLightMask.read(uint((_451 + _397))).x;
                    _447 = _448;
                    _442 = _450;
                    _444 = _451;
                    continue;
                }
                else
                {
                    _440 = _447;
                    break;
                }
            }
            uint _473 = uint(_440) + (_444 * 32u);
            int _476 = int(Fwd_TiledLightsShadeInfo._m0[_473].lightType);
            if ((_440 < 0) || (_476 > 4))
            {
                break;
            }
            if (((_476 == 1) && (_437 < 1.0)) && true)
            {
                float3 _499 = Fwd_TiledLightsShadeInfo._m0[_473].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _503 = dot(Fwd_TiledLightsShadeInfo._m0[_473].projectorMatrix[0u].xyz, _499);
                float _507 = dot(Fwd_TiledLightsShadeInfo._m0[_473].projectorMatrix[1u].xyz, _499);
                float _511 = dot(Fwd_TiledLightsShadeInfo._m0[_473].projectorMatrix[2u].xyz, _499);
                float3 _512 = float3(_503, _507, _511);
                float3 _623;
                float3 _624;
                float _625;
                if (((abs(_503) < 1.0) && (abs(_507) < 1.0)) && (abs(_511) < 1.0))
                {
                    float3 _523 = _512 * _512;
                    float3 _524 = _523.yzx;
                    float3 _525 = _523.zxy;
                    float3 _538 = (_512 * sqrt((float3(1.0) - ((_524 + _525) * 0.5)) + ((_524 * _525) * 0.3333333432674407958984375))) * 1.0;
                    float _544 = fast::clamp(fast::clamp(1.0 + dot(_538, -_538), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_473].attenuationParams)[1], 0.0, 1.0);
                    float _560 = (1.0 - _437) * (((_544 * _544) * (3.0 - (2.0 * _544))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_473].attenuationParams)[0]);
                    float _562 = float(Fwd_TiledLightsShadeInfo._m0[_473].resIndex & 65535u);
                    float4 _566 = float4(_266, _562);
                    float3 _576 = Fwd_TiledLightsShadeInfo._m0[_473].color.xyz * _560;
                    float3 _587 = fast::normalize(reflect(_398, _266));
                    float3 _593 = select((_499 + Fwd_TiledLightsShadeInfo._m0[_473].shadowMatrix[0u].xyz) / _587, (_499 + Fwd_TiledLightsShadeInfo._m0[_473].shadowMatrix[1u].xyz) / _587, _587 > float3(0.0));
                    float4 _606 = float4((-_499) + (_587 * precise::min(precise::min(_593.x, _593.y), _593.z)), _562);
                    float4 _610 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _606.xyz, uint(rint(_606.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_473].resIndex >> 24u) & 255u), _401)));
                    _623 = _432 + ((((float3(_610.xyz) * _410).xyz * _576) * _427) * Fwd_TiledLightsShadeInfo._m0[_473].color.w);
                    _624 = _435 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _566.xyz, uint(rint(_566.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_473].resIndex >> 16u) & 255u))).xyz).xyz * _576) * _420);
                    _625 = _437 + _560;
                }
                else
                {
                    _623 = _432;
                    _624 = _435;
                    _625 = _437;
                }
                _433 = _623;
                _436 = _624;
                _438 = _625;
            }
            else
            {
                _433 = _432;
                _436 = _435;
                _438 = _437;
            }
            _432 = _433;
            _435 = _436;
            _437 = _438;
            _439 = _440;
            _441 = _442;
            _443 = _444;
            continue;
        }
        float3 _629;
        float3 _631;
        _629 = _432;
        _631 = _435;
        uint _627;
        float3 _630;
        float3 _632;
        uint _634;
        int _636;
        uint _626 = _442;
        uint _633 = _444;
        int _635 = _440;
        for (;;)
        {
            if (_635 < 0)
            {
                break;
            }
            uint _653 = uint(_635) + (_633 * 32u);
            int _656 = int(Fwd_TiledLightsShadeInfo._m0[_653].lightType);
            float3 _667 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _668 = Fwd_TiledLightsShadeInfo._m0[_653].posRad.xyz - _667;
            float _671 = length(_668);
            if ((true && (_656 > 4)) && (_671 < Fwd_TiledLightsShadeInfo._m0[_653].posRad.w))
            {
                float3 _677 = fast::normalize(_668);
                float _686 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_653].posRad.w - _671) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_653].posRad.w), 0.0, 1.0);
                float _690 = 1.0 + (precise::max(_671 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_653].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_653].attenuationParams)[0]);
                float _693 = (_686 * _686) / (_690 * _690);
                float3 _694 = Fwd_TiledLightsShadeInfo._m0[_653].color.xyz * _693;
                float3 _791;
                bool _792;
                bool _793;
                if (_656 == 6)
                {
                    float3 _788;
                    bool _789;
                    bool _790;
                    if (_693 > 0.0)
                    {
                        float4 _752 = float4(_667, 1.0) * Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix;
                        float _753 = _752.w;
                        float2 _756 = _752.xy / float2(_753);
                        float _758 = _756.x;
                        float _759 = _756.y;
                        bool _765 = ((_753 < 0.0) || (precise::min(_758, _759) < 0.0)) || (precise::max(_758, _759) > 1.0);
                        float3 _782;
                        if (_765)
                        {
                            _782 = _694;
                        }
                        else
                        {
                            float3 _776 = float3(_758, _759, float(Fwd_TiledLightsShadeInfo._m0[_653].resIndex & 65535u));
                            _782 = _694 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _776.xy, uint(rint(_776.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_653].resIndex >> 16u) & 255u))).xxx;
                        }
                        _788 = _782;
                        _789 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_653].shadowParams)[0] > 0.0) ? true : false;
                        _790 = _765 ? true : false;
                    }
                    else
                    {
                        _788 = _694;
                        _789 = false;
                        _790 = false;
                    }
                    _791 = _788;
                    _792 = _789;
                    _793 = _790;
                }
                else
                {
                    bool _699 = _656 == 7;
                    bool _741;
                    if (_699)
                    {
                        float3 _702 = abs(_668);
                        float _703 = _702.x;
                        float _704 = _702.y;
                        float _706 = _702.z;
                        _741 = Fwd_TiledLightsShadeInfo._m0[_653].resIndex != uint((((int(_703 > _704) * int(_703 > _706)) * int(_668.x == _703)) + ((int(_703 <= _704) * int(_704 > _706)) * (2 + int(_668.y == _704)))) + ((int(_703 <= _706) * int(_704 <= _706)) * (4 + int(_668.z == _706))));
                    }
                    else
                    {
                        _741 = false;
                    }
                    _791 = _694;
                    _792 = _699 ? true : false;
                    _793 = _741;
                }
                float3 _1767;
                float3 _1768;
                if (!_793)
                {
                    float _808;
                    if (_792)
                    {
                        uint3 _803 = uint3(int3(_279, _280, int(Fwd_TiledLightsShadeInfo._m0[_653].shadowMaskIndex)));
                        _808 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_803.xy), uint(_803.z), 0u)).x;
                    }
                    else
                    {
                        _808 = 1.0;
                    }
                    float3 _809 = _791 * _808;
                    float _816 = fast::clamp(dot(_266, _677), 0.0, 1.0);
                    float3 _1760;
                    float3 _1761;
                    if (_656 == 8)
                    {
                        float _872 = float(Fwd_TiledLightsShadeInfo._m0[_653].resIndex & 65535u);
                        float3 _1758;
                        float3 _1759;
                        do
                        {
                            float3 _879 = float3(Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[0].z);
                            float3 _883 = float3(Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[1].z);
                            float3 _887 = float3(Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[2].z);
                            float3 _891 = float3(Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[3].z);
                            uint _893 = uint(Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[0].w);
                            bool _895 = Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[1].w != 0.0;
                            bool _897 = Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[2].w != 0.0;
                            float3 _907 = _879 - in.in_var_TEXCOORD3.xyz;
                            bool _909 = dot(_907, cross(_883 - _879, _891 - _879)) < 0.0;
                            bool _910 = !_895;
                            if (_909 && _910)
                            {
                                _1758 = float3(0.0);
                                _1759 = float3(0.0);
                                break;
                            }
                            float _916 = fast::clamp(dot(_266, _399), 0.0, 1.0);
                            float2 _921 = (float2(precise::max(_339, 0.0199999995529651641845703125), sqrt(1.0 - _916)) * 0.984375) + float2(0.0078125);
                            float4 _925 = LTCTex_1.sample(SampStateTrilinearClamp, _921, level(0.0));
                            float4 _929 = LTCTex_2.sample(SampStateTrilinearClamp, _921, level(0.0));
                            float3x3 _936 = float3x3(float3(_925.x, 0.0, _925.z), float3(0.0, 1.0, 0.0), float3(_925.y, 0.0, _925.w));
                            float3 _939 = fast::normalize(_399 - (_266 * _916));
                            float3 _940 = cross(_266, _939);
                            float3 _1748;
                            float3 _1749;
                            if (_893 == 1u)
                            {
                                float3x3 _1438 = float3x3(_939, _940, _266);
                                float3x3 _1439 = _1438 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1440 = _907 * _1439;
                                float3 _1441 = _883 - in.in_var_TEXCOORD3.xyz;
                                float3 _1442 = _1441 * _1439;
                                float3 _1443 = _887 - in.in_var_TEXCOORD3.xyz;
                                float3 _1445 = _891 - in.in_var_TEXCOORD3.xyz;
                                float3 _1446 = _1445 * _1439;
                                float3 _1489;
                                if (_897)
                                {
                                    float3 _1449 = _1442 - _1440;
                                    float3 _1450 = _1446 - _1440;
                                    float3 _1451 = cross(_1449, _1450);
                                    float _1452 = dot(_1451, _1451);
                                    float _1453 = dot(_1451, _1440);
                                    float3 _1457 = ((_1451 * _1453) / float3(_1452)) - _1440;
                                    float _1458 = dot(_1449, _1450);
                                    float _1460 = 1.0 / dot(_1449, _1449);
                                    float3 _1463 = _1450 - ((_1449 * _1458) * _1460);
                                    float _1466 = dot(_1463, _1457) / dot(_1463, _1463);
                                    float3 _1481 = float3(float2(0.125) + (float2((dot(_1449, _1457) * _1460) - ((_1458 * _1460) * _1466), _1466) * 0.75), _872);
                                    _1489 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1481.xy, uint(rint(_1481.z)), level(log(2048.0 * (abs(_1453) / powr(_1452, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1489 = float3(1.0);
                                }
                                float3 _1490 = fast::normalize(_1440);
                                float3 _1491 = fast::normalize(_1442);
                                float3 _1492 = fast::normalize(_1443 * _1439);
                                float3 _1493 = fast::normalize(_1446);
                                float _1494 = dot(_1490, _1491);
                                float _1495 = abs(_1494);
                                float _1503 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1495)) * _1495)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1495) * _1495));
                                float _1514 = dot(_1491, _1492);
                                float _1515 = abs(_1514);
                                float _1523 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1515)) * _1515)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1515) * _1515));
                                float _1535 = dot(_1492, _1493);
                                float _1536 = abs(_1535);
                                float _1544 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1536)) * _1536)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1536) * _1536));
                                float _1556 = dot(_1493, _1490);
                                float _1557 = abs(_1556);
                                float _1565 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1557)) * _1557)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1557) * _1557));
                                float3 _1576 = (((cross(_1490, _1491) * ((_1494 > 0.0) ? _1503 : ((0.5 * rsqrt(precise::max(1.0 - (_1494 * _1494), 1.0000000116860974230803549289703e-07))) - _1503))) + (cross(_1491, _1492) * ((_1514 > 0.0) ? _1523 : ((0.5 * rsqrt(precise::max(1.0 - (_1514 * _1514), 1.0000000116860974230803549289703e-07))) - _1523)))) + (cross(_1492, _1493) * ((_1535 > 0.0) ? _1544 : ((0.5 * rsqrt(precise::max(1.0 - (_1535 * _1535), 1.0000000116860974230803549289703e-07))) - _1544)))) + (cross(_1493, _1490) * ((_1556 > 0.0) ? _1565 : ((0.5 * rsqrt(precise::max(1.0 - (_1556 * _1556), 1.0000000116860974230803549289703e-07))) - _1565)));
                                float _1577 = length(_1576);
                                float3x3 _1595 = _1438 * _936;
                                float3 _1596 = _907 * _1595;
                                float3 _1597 = _1441 * _1595;
                                float3 _1599 = _1445 * _1595;
                                float3 _1642;
                                if (_897)
                                {
                                    float3 _1602 = _1597 - _1596;
                                    float3 _1603 = _1599 - _1596;
                                    float3 _1604 = cross(_1602, _1603);
                                    float _1605 = dot(_1604, _1604);
                                    float _1606 = dot(_1604, _1596);
                                    float3 _1610 = ((_1604 * _1606) / float3(_1605)) - _1596;
                                    float _1611 = dot(_1602, _1603);
                                    float _1613 = 1.0 / dot(_1602, _1602);
                                    float3 _1616 = _1603 - ((_1602 * _1611) * _1613);
                                    float _1619 = dot(_1616, _1610) / dot(_1616, _1616);
                                    float3 _1634 = float3(float2(0.125) + (float2((dot(_1602, _1610) * _1613) - ((_1611 * _1613) * _1619), _1619) * 0.75), _872);
                                    _1642 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1634.xy, uint(rint(_1634.z)), level(log(2048.0 * (abs(_1606) / powr(_1605, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1642 = float3(1.0);
                                }
                                float3 _1643 = fast::normalize(_1596);
                                float3 _1644 = fast::normalize(_1597);
                                float3 _1645 = fast::normalize(_1443 * _1595);
                                float3 _1646 = fast::normalize(_1599);
                                float _1647 = dot(_1643, _1644);
                                float _1648 = abs(_1647);
                                float _1656 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1648)) * _1648)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1648) * _1648));
                                float _1667 = dot(_1644, _1645);
                                float _1668 = abs(_1667);
                                float _1676 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1668)) * _1668)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1668) * _1668));
                                float _1688 = dot(_1645, _1646);
                                float _1689 = abs(_1688);
                                float _1697 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1689)) * _1689)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1689) * _1689));
                                float _1709 = dot(_1646, _1643);
                                float _1710 = abs(_1709);
                                float _1718 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1710)) * _1710)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1710) * _1710));
                                float3 _1729 = (((cross(_1643, _1644) * ((_1647 > 0.0) ? _1656 : ((0.5 * rsqrt(precise::max(1.0 - (_1647 * _1647), 1.0000000116860974230803549289703e-07))) - _1656))) + (cross(_1644, _1645) * ((_1667 > 0.0) ? _1676 : ((0.5 * rsqrt(precise::max(1.0 - (_1667 * _1667), 1.0000000116860974230803549289703e-07))) - _1676)))) + (cross(_1645, _1646) * ((_1688 > 0.0) ? _1697 : ((0.5 * rsqrt(precise::max(1.0 - (_1688 * _1688), 1.0000000116860974230803549289703e-07))) - _1697)))) + (cross(_1646, _1643) * ((_1709 > 0.0) ? _1718 : ((0.5 * rsqrt(precise::max(1.0 - (_1709 * _1709), 1.0000000116860974230803549289703e-07))) - _1718)));
                                float _1730 = length(_1729);
                                float _1731 = _1729.z;
                                _1748 = float3(_1577 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_909 ? (-_1576.z) : _1576.z) / _1577) * 0.5) + 0.5, _1577) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1489;
                                _1749 = float3(_1730 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_909 ? (-_1731) : _1731) / _1730) * 0.5) + 0.5, _1730) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1642;
                            }
                            else
                            {
                                float3 _1436;
                                float3 _1437;
                                if (_893 == 2u)
                                {
                                    float3 _959;
                                    float3 _961;
                                    float3 _963;
                                    float3 _1198;
                                    do
                                    {
                                        float3x3 _952 = float3x3(_939, _940, _266);
                                        float3 _953 = _907 * _952;
                                        float3 _955 = (_883 - in.in_var_TEXCOORD3.xyz) * _952;
                                        float3 _957 = (_887 - in.in_var_TEXCOORD3.xyz) * _952;
                                        _959 = (_953 + _957) * 0.5;
                                        _961 = (_955 - _957) * 0.5;
                                        _963 = (_955 - _953) * 0.5;
                                        float3 _964 = _959 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _965 = _961 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _966 = _963 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _968 = dot(cross(_965, _966), _964);
                                        bool _969 = _968 < 9.9999999747524270787835121154785e-07;
                                        if (_910 && _969)
                                        {
                                            _1198 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_895 && _969) && (_968 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1198 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _979 = dot(_965, _965);
                                        float _980 = dot(_966, _966);
                                        float _981 = dot(_965, _966);
                                        float _983 = _979 * _980;
                                        float _1036;
                                        float _1037;
                                        float3 _1038;
                                        float3 _1039;
                                        if ((abs(_981) / sqrt(_983)) > 0.001000000047497451305389404296875)
                                        {
                                            float _996 = _979 + _980;
                                            float _1001 = 2.0 * sqrt(((-_981) * _981) + _983);
                                            float _1004 = 0.5 * sqrt(_996 - _1001);
                                            float _1007 = 0.5 * sqrt(_996 + _1001);
                                            float _1008 = _1004 + _1007;
                                            float _1009 = _1004 - _1007;
                                            float _1010 = _1008 * _1008;
                                            float _1011 = _1009 * _1009;
                                            float3 _1030;
                                            float3 _1031;
                                            if (_979 > _980)
                                            {
                                                float3 _1023 = _965 * _981;
                                                _1030 = _1023 + (_966 * (_1011 - _979));
                                                _1031 = _1023 + (_966 * (_1010 - _979));
                                            }
                                            else
                                            {
                                                float3 _1016 = _966 * _981;
                                                _1030 = _1016 + (_965 * (_1011 - _980));
                                                _1031 = _1016 + (_965 * (_1010 - _980));
                                            }
                                            _1036 = 1.0 / _1011;
                                            _1037 = 1.0 / _1010;
                                            _1038 = fast::normalize(_1030);
                                            _1039 = fast::normalize(_1031);
                                        }
                                        else
                                        {
                                            float _990 = 1.0 / _979;
                                            float _991 = 1.0 / _980;
                                            _1036 = _991;
                                            _1037 = _990;
                                            _1038 = _966 * sqrt(_991);
                                            _1039 = _965 * sqrt(_990);
                                        }
                                        float3 _1040 = cross(_1039, _1038);
                                        float3 _1046;
                                        if (dot(_964, _1040) < 0.0)
                                        {
                                            _1046 = _1040 * (-1.0);
                                        }
                                        else
                                        {
                                            _1046 = _1040;
                                        }
                                        float _1047 = dot(_1046, _964);
                                        float _1049 = dot(_1039, _964) / _1047;
                                        float _1051 = dot(_1038, _964) / _1047;
                                        float _1052 = _1047 * _1047;
                                        float _1053 = _1037 * _1052;
                                        float _1054 = _1036 * _1052;
                                        float _1055 = _1053 * _1054;
                                        float _1057 = 1.0 + (_1049 * _1049);
                                        float _1058 = _1051 * _1051;
                                        float4 _1068 = float4(_1055, ((_1055 * (_1057 + _1058)) - _1053) - _1054, (1.0 - (_1053 * _1057)) - (_1054 * (1.0 + _1058)), 1.0);
                                        float2 _1070 = _1068.yz * float2(0.3333333432674407958984375);
                                        float _1072 = _1070.y;
                                        float _1073 = _1070.x;
                                        float _1074 = -_1072;
                                        float _1076 = (_1074 * _1072) + _1073;
                                        float _1077 = -_1073;
                                        float _1079 = (_1077 * _1072) + _1055;
                                        float _1082 = dot(float2(_1072, _1077), float4(_1068.x, _1070.x, _1070.y, _1068.w).xy);
                                        float _1092 = sqrt(dot(float2(4.0 * _1076, -_1079), float3(_1076, _1079, _1082).zy));
                                        float _1095 = precise::atan2(_1092, -((((-2.0) * _1072) * _1076) + _1079)) * 0.3333333432674407958984375;
                                        float _1098 = 2.0 * sqrt(-_1076);
                                        float _1100 = _1098 * cos(_1095);
                                        float _1103 = _1098 * cos(_1095 + 2.0943334102630615234375);
                                        float _1108 = (((_1100 + _1103) > (2.0 * _1072)) ? _1100 : _1103) - _1072;
                                        float _1109 = -_1055;
                                        float _1111 = 2.0 * _1073;
                                        float _1117 = precise::atan2(_1055 * _1092, -((_1109 * _1079) + (_1111 * _1082))) * 0.3333333432674407958984375;
                                        float _1120 = 2.0 * sqrt(-_1082);
                                        float _1122 = _1120 * cos(_1117);
                                        float _1125 = _1120 * cos(_1117 + 2.0943334102630615234375);
                                        float _1129 = (((_1122 + _1125) < _1111) ? _1122 : _1125) + _1073;
                                        float _1132 = ((-_1108) * _1129) - _1109;
                                        float _1140 = _1109 / _1129;
                                        float _1141 = ((_1073 * _1132) - (_1072 * (_1108 * _1109))) / ((_1074 * _1132) + (_1073 * _1129));
                                        float3 _1142 = float3(_1140, _1141, _1108);
                                        float3 _1157;
                                        if ((_1140 < _1141) && (_1140 < _1108))
                                        {
                                            _1157 = _1142.yxz;
                                        }
                                        else
                                        {
                                            float3 _1155;
                                            if ((_1108 < _1140) && (_1108 < _1141))
                                            {
                                                _1155 = _1142.xzy;
                                            }
                                            else
                                            {
                                                _1155 = _1142;
                                            }
                                            _1157 = _1155;
                                        }
                                        float _1172 = -_1157.y;
                                        float _1174 = sqrt(_1172 / _1157.z);
                                        float _1176 = sqrt(_1172 / _1157.x);
                                        float _1184 = (_1174 * _1176) * rsqrt((1.0 + (_1174 * _1174)) * (1.0 + (_1176 * _1176)));
                                        _1198 = float3(_1184 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1053 * _1049) / (_1053 - _1157.y), (_1054 * _1051) / (_1054 - _1157.y), 1.0) * transpose(float3x3(_1039, _1038, _1046))).z * 0.5) + 0.5, _1184) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1435;
                                    do
                                    {
                                        float3 _1201 = _959 * _936;
                                        float3 _1202 = _961 * _936;
                                        float3 _1203 = _963 * _936;
                                        float _1205 = dot(cross(_1202, _1203), _1201);
                                        bool _1206 = _1205 < 9.9999999747524270787835121154785e-07;
                                        if (_910 && _1206)
                                        {
                                            _1435 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_895 && _1206) && (_1205 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1435 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1216 = dot(_1202, _1202);
                                        float _1217 = dot(_1203, _1203);
                                        float _1218 = dot(_1202, _1203);
                                        float _1220 = _1216 * _1217;
                                        float _1273;
                                        float _1274;
                                        float3 _1275;
                                        float3 _1276;
                                        if ((abs(_1218) / sqrt(_1220)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1233 = _1216 + _1217;
                                            float _1238 = 2.0 * sqrt(((-_1218) * _1218) + _1220);
                                            float _1241 = 0.5 * sqrt(_1233 - _1238);
                                            float _1244 = 0.5 * sqrt(_1233 + _1238);
                                            float _1245 = _1241 + _1244;
                                            float _1246 = _1241 - _1244;
                                            float _1247 = _1245 * _1245;
                                            float _1248 = _1246 * _1246;
                                            float3 _1267;
                                            float3 _1268;
                                            if (_1216 > _1217)
                                            {
                                                float3 _1260 = _1202 * _1218;
                                                _1267 = _1260 + (_1203 * (_1248 - _1216));
                                                _1268 = _1260 + (_1203 * (_1247 - _1216));
                                            }
                                            else
                                            {
                                                float3 _1253 = _1203 * _1218;
                                                _1267 = _1253 + (_1202 * (_1248 - _1217));
                                                _1268 = _1253 + (_1202 * (_1247 - _1217));
                                            }
                                            _1273 = 1.0 / _1248;
                                            _1274 = 1.0 / _1247;
                                            _1275 = fast::normalize(_1267);
                                            _1276 = fast::normalize(_1268);
                                        }
                                        else
                                        {
                                            float _1227 = 1.0 / _1216;
                                            float _1228 = 1.0 / _1217;
                                            _1273 = _1228;
                                            _1274 = _1227;
                                            _1275 = _1203 * sqrt(_1228);
                                            _1276 = _1202 * sqrt(_1227);
                                        }
                                        float3 _1277 = cross(_1276, _1275);
                                        float3 _1283;
                                        if (dot(_1201, _1277) < 0.0)
                                        {
                                            _1283 = _1277 * (-1.0);
                                        }
                                        else
                                        {
                                            _1283 = _1277;
                                        }
                                        float _1284 = dot(_1283, _1201);
                                        float _1286 = dot(_1276, _1201) / _1284;
                                        float _1288 = dot(_1275, _1201) / _1284;
                                        float _1289 = _1284 * _1284;
                                        float _1290 = _1274 * _1289;
                                        float _1291 = _1273 * _1289;
                                        float _1292 = _1290 * _1291;
                                        float _1294 = 1.0 + (_1286 * _1286);
                                        float _1295 = _1288 * _1288;
                                        float4 _1305 = float4(_1292, ((_1292 * (_1294 + _1295)) - _1290) - _1291, (1.0 - (_1290 * _1294)) - (_1291 * (1.0 + _1295)), 1.0);
                                        float2 _1307 = _1305.yz * float2(0.3333333432674407958984375);
                                        float _1309 = _1307.y;
                                        float _1310 = _1307.x;
                                        float _1311 = -_1309;
                                        float _1313 = (_1311 * _1309) + _1310;
                                        float _1314 = -_1310;
                                        float _1316 = (_1314 * _1309) + _1292;
                                        float _1319 = dot(float2(_1309, _1314), float4(_1305.x, _1307.x, _1307.y, _1305.w).xy);
                                        float _1329 = sqrt(dot(float2(4.0 * _1313, -_1316), float3(_1313, _1316, _1319).zy));
                                        float _1332 = precise::atan2(_1329, -((((-2.0) * _1309) * _1313) + _1316)) * 0.3333333432674407958984375;
                                        float _1335 = 2.0 * sqrt(-_1313);
                                        float _1337 = _1335 * cos(_1332);
                                        float _1340 = _1335 * cos(_1332 + 2.0943334102630615234375);
                                        float _1345 = (((_1337 + _1340) > (2.0 * _1309)) ? _1337 : _1340) - _1309;
                                        float _1346 = -_1292;
                                        float _1348 = 2.0 * _1310;
                                        float _1354 = precise::atan2(_1292 * _1329, -((_1346 * _1316) + (_1348 * _1319))) * 0.3333333432674407958984375;
                                        float _1357 = 2.0 * sqrt(-_1319);
                                        float _1359 = _1357 * cos(_1354);
                                        float _1362 = _1357 * cos(_1354 + 2.0943334102630615234375);
                                        float _1366 = (((_1359 + _1362) < _1348) ? _1359 : _1362) + _1310;
                                        float _1369 = ((-_1345) * _1366) - _1346;
                                        float _1377 = _1346 / _1366;
                                        float _1378 = ((_1310 * _1369) - (_1309 * (_1345 * _1346))) / ((_1311 * _1369) + (_1310 * _1366));
                                        float3 _1379 = float3(_1377, _1378, _1345);
                                        float3 _1394;
                                        if ((_1377 < _1378) && (_1377 < _1345))
                                        {
                                            _1394 = _1379.yxz;
                                        }
                                        else
                                        {
                                            float3 _1392;
                                            if ((_1345 < _1377) && (_1345 < _1378))
                                            {
                                                _1392 = _1379.xzy;
                                            }
                                            else
                                            {
                                                _1392 = _1379;
                                            }
                                            _1394 = _1392;
                                        }
                                        float _1409 = -_1394.y;
                                        float _1411 = sqrt(_1409 / _1394.z);
                                        float _1413 = sqrt(_1409 / _1394.x);
                                        float _1421 = (_1411 * _1413) * rsqrt((1.0 + (_1411 * _1411)) * (1.0 + (_1413 * _1413)));
                                        _1435 = float3(_1421 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1290 * _1286) / (_1290 - _1394.y), (_1291 * _1288) / (_1291 - _1394.y), 1.0) * transpose(float3x3(_1276, _1275, _1283))).z * 0.5) + 0.5, _1421) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1436 = _1198;
                                    _1437 = _1435;
                                }
                                else
                                {
                                    _1436 = float3(0.0);
                                    _1437 = float3(0.0);
                                }
                                _1748 = _1436;
                                _1749 = _1437;
                            }
                            _1758 = _1748;
                            _1759 = _1749 * (((_263 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_653].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _266), 0.0, 1.0)) * _929.x) + ((float3(1.0) - _263) * _929.y));
                            break;
                        } while(false);
                        _1760 = _1758;
                        _1761 = _1759;
                    }
                    else
                    {
                        float3 _822 = fast::normalize(_295 + _677);
                        float3 _825 = float3(_816);
                        float3 _826 = float3(fast::clamp(dot(_295, _822), 0.0, 1.0));
                        float3 _830 = _314 + (((_826 * 2.0) * _826) * _300);
                        float _831 = _830.x;
                        float3 _832 = float3(1.0) - _825;
                        float _833 = _832.x;
                        float3 _844;
                        _844.x = (_825 * ((mix(1.0, _831, (((_833 * _833) * _833) * _833) * _833) * mix(1.0, _831, _332)) * _313)).x;
                        float _846 = fast::clamp(dot(_266, _822), 0.0, 1.0);
                        float _850 = (((_846 * _341) - _846) * _846) + 1.0;
                        _1760 = _844;
                        _1761 = (mix(_263, _370, float3(powr(1.0 - fast::clamp(dot(_677, _822), 0.0, 1.0), 5.0))) * ((_341 / (_850 * _850)) * (0.5 / ((_816 * _355) + (_307 * sqrt(((((-_816) * _341) + _816) * _816) + _341)))))) * _816;
                    }
                    _1767 = _629 + (_1761 * _809);
                    _1768 = _631 + (_809 * _1760.x);
                }
                else
                {
                    _1767 = _629;
                    _1768 = _631;
                }
                _630 = _1767;
                _632 = _1768;
            }
            else
            {
                _630 = _629;
                _632 = _631;
            }
            _627 = _626;
            _634 = _633;
            int _1771;
            uint _1773;
            uint _1774;
            int _1770 = _635;
            for (;;)
            {
                if (_634 < 8u)
                {
                    _1771 = int(spvFindLSB(_627 & uint((_1770 < 31) ? (~((1 << ((_1770 + 1) & 31)) - 1)) : 0)));
                    if (_1771 >= 0)
                    {
                        _636 = _1771;
                        break;
                    }
                    _1774 = _634 + 1u;
                    _1773 = Fwd_TileLightMask.read(uint((_1774 + _397))).x;
                    _1770 = _1771;
                    _627 = _1773;
                    _634 = _1774;
                    continue;
                }
                else
                {
                    _636 = _1770;
                    break;
                }
            }
            _626 = _627;
            _629 = _630;
            _631 = _632;
            _633 = _634;
            _635 = _636;
            continue;
        }
        float3 _647 = ((_631 * ((PER_MATERIAL.MatDifColor.xyz * _253.xyz) * fast::clamp(1.0 - dot(_263, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _629) + _200;
        float4 _648 = float4(_647.x, _647.y, _647.z, float4(0.0).w);
        _648.w = 1.0;
        _1794 = float4(_648.x, _648.y, _648.z, _648.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1794;
    return out;
}

