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

constant float3 _156 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(2)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texture2d<float> LTCTex_1 [[texture(5)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(6)]], texture2d_array<float> Fwd_SpotTexArray [[texture(7)]], texture2d<float> Fwd_RandomRotations [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(10)]], texture_buffer<uint> Fwd_TileLightMask [[texture(11)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1772;
    do
    {
        float3 _171 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _173 = dot(_171, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _197;
        if (_173)
        {
            float4 _182 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _183 = _182.xyz;
            _197 = _171 * precise::max((_183 * powr(precise::max(dot(_183, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _182.w, float3(0.0)).xyz;
        }
        else
        {
            _197 = _171;
        }
        if (_173 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1772 = float4(_197.x, _197.y, _197.z, float4(0.0).w);
            break;
        }
        if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
        {
            discard_fragment();
        }
        float4 _230 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _232 = PER_MATERIAL.MatSpecColor.w * _230.x;
        float4 _238 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _244 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
        float2 _249 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _254 = _249 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _257 = int(_254.x);
        int _258 = int(_254.y);
        int3 _260 = int4(_257, _258, 0, 0).xyz;
        float3 _271 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_260.xy), uint(_260.z), 0).x);
        float3 _273 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _275 = fast::clamp(dot(_244, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _277 = 1.0 - precise::min(_232, 1.0);
        float _278 = _277 * _277;
        float3 _280 = fast::normalize(_273 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _284 = abs(dot(_244, _273));
        float _285 = _284 + 9.9999997473787516355514526367188e-06;
        float3 _286 = float3(_275);
        float3 _288 = float3(fast::clamp(dot(_273, _280), 0.0, 1.0));
        float _291 = mix(1.0, 0.662251651287078857421875, _278);
        float3 _292 = float3(0.5 * _278);
        float3 _296 = _292 + (((_288 * 2.0) * _288) * _278);
        float _297 = _296.x;
        float3 _298 = float3(1.0) - _286;
        float _299 = _298.x;
        float3 _305 = float3(1.0) - precise::max(float3(_285), float3(0.100000001490116119384765625));
        float _306 = _305.x;
        float _310 = (((_306 * _306) * _306) * _306) * _306;
        float _316 = 1.0 - _232;
        float _317 = _316 * _316;
        float _318 = precise::max(_317, 0.001000000047497451305389404296875);
        float _319 = _318 * _318;
        float _321 = fast::clamp(dot(_244, _280), 0.0, 1.0);
        float _325 = (((_321 * _319) - _321) * _321) + 1.0;
        float _333 = sqrt((((((-9.9999997473787516355514526367188e-06) - _284) * _319) + _285) * _285) + _319);
        float3 _348 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _362 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _364 = _362.x;
        uint _375 = ((uint(_249.y * float(_362.y)) * _364) + uint(_249.x * float(_364))) * 8u;
        float3 _376 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _377 = -_376;
        float _379 = 6.0 - (_232 * 6.0);
        float _381 = fast::clamp(dot(_377, _244), 0.0, 1.0);
        float4 _385 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_381, _232), level(0.0));
        float3 _388 = mix(_385.xxx, _385.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _391 = Fwd_RandomRotations.read(uint2(uint2(_254)), 0u);
        float _392 = _391.w;
        float _394 = fast::clamp(1.0 - _392, 0.0, 1.0);
        float _397 = fast::clamp(1.0 - (_392 * 1.5), 0.0, 1.0);
        float _398 = _394 * _394;
        float _400 = precise::max(_397 * _397, 0.300000011920928955078125);
        float _405 = fast::clamp((powr(_381 + _400, _232) - 1.0) + _400, 0.0, 1.0);
        uint4 _407 = Fwd_TileLightMask.read(uint(_375));
        uint _408 = _407.x;
        float3 _410;
        float3 _413;
        _410 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _348, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _280), 0.0, 1.0), 5.0))) * ((_319 / (_325 * _325)) * (0.5 / ((_275 * _333) + (_285 * sqrt(((((-_275) * _319) + _275) * _275) + _319)))))) * _275) * _271;
        _413 = _271 * (_286 * ((mix(1.0, _297, (((_299 * _299) * _299) * _299) * _299) * mix(1.0, _297, _310)) * _291)).x;
        float3 _411;
        float3 _414;
        float _416;
        int _418;
        uint _420;
        uint _422;
        int _425;
        float _415 = 0.0;
        int _417 = -1;
        uint _419 = _408;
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
                    _428 = Fwd_TileLightMask.read(uint((_429 + _375))).x;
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
            uint _451 = uint(_418) + (_422 * 32u);
            int _454 = int(Fwd_TiledLightsShadeInfo._m0[_451].lightType);
            if ((_418 < 0) || (_454 > 4))
            {
                break;
            }
            if (((_454 == 1) && (_415 < 1.0)) && true)
            {
                float3 _477 = Fwd_TiledLightsShadeInfo._m0[_451].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _481 = dot(Fwd_TiledLightsShadeInfo._m0[_451].projectorMatrix[0u].xyz, _477);
                float _485 = dot(Fwd_TiledLightsShadeInfo._m0[_451].projectorMatrix[1u].xyz, _477);
                float _489 = dot(Fwd_TiledLightsShadeInfo._m0[_451].projectorMatrix[2u].xyz, _477);
                float3 _490 = float3(_481, _485, _489);
                float3 _601;
                float3 _602;
                float _603;
                if (((abs(_481) < 1.0) && (abs(_485) < 1.0)) && (abs(_489) < 1.0))
                {
                    float3 _501 = _490 * _490;
                    float3 _502 = _501.yzx;
                    float3 _503 = _501.zxy;
                    float3 _516 = (_490 * sqrt((float3(1.0) - ((_502 + _503) * 0.5)) + ((_502 * _503) * 0.3333333432674407958984375))) * 1.0;
                    float _522 = fast::clamp(fast::clamp(1.0 + dot(_516, -_516), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_451].attenuationParams)[1], 0.0, 1.0);
                    float _538 = (1.0 - _415) * (((_522 * _522) * (3.0 - (2.0 * _522))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_451].attenuationParams)[0]);
                    float _540 = float(Fwd_TiledLightsShadeInfo._m0[_451].resIndex & 65535u);
                    float4 _544 = float4(_244, _540);
                    float3 _554 = Fwd_TiledLightsShadeInfo._m0[_451].color.xyz * _538;
                    float3 _565 = fast::normalize(reflect(_376, _244));
                    float3 _571 = select((_477 + Fwd_TiledLightsShadeInfo._m0[_451].shadowMatrix[0u].xyz) / _565, (_477 + Fwd_TiledLightsShadeInfo._m0[_451].shadowMatrix[1u].xyz) / _565, _565 > float3(0.0));
                    float4 _584 = float4((-_477) + (_565 * precise::min(precise::min(_571.x, _571.y), _571.z)), _540);
                    float4 _588 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _584.xyz, uint(rint(_584.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_451].resIndex >> 24u) & 255u), _379)));
                    _601 = _410 + ((((float3(_588.xyz) * _388).xyz * _554) * _405) * Fwd_TiledLightsShadeInfo._m0[_451].color.w);
                    _602 = _413 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _544.xyz, uint(rint(_544.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_451].resIndex >> 16u) & 255u))).xyz).xyz * _554) * _398);
                    _603 = _415 + _538;
                }
                else
                {
                    _601 = _410;
                    _602 = _413;
                    _603 = _415;
                }
                _411 = _601;
                _414 = _602;
                _416 = _603;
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
        float3 _607;
        float3 _609;
        _607 = _410;
        _609 = _413;
        uint _605;
        float3 _608;
        float3 _610;
        uint _612;
        int _614;
        uint _604 = _420;
        uint _611 = _422;
        int _613 = _418;
        for (;;)
        {
            if (_613 < 0)
            {
                break;
            }
            uint _631 = uint(_613) + (_611 * 32u);
            int _634 = int(Fwd_TiledLightsShadeInfo._m0[_631].lightType);
            float3 _645 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _646 = Fwd_TiledLightsShadeInfo._m0[_631].posRad.xyz - _645;
            float _649 = length(_646);
            if ((true && (_634 > 4)) && (_649 < Fwd_TiledLightsShadeInfo._m0[_631].posRad.w))
            {
                float3 _655 = fast::normalize(_646);
                float _664 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_631].posRad.w - _649) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_631].posRad.w), 0.0, 1.0);
                float _668 = 1.0 + (precise::max(_649 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_631].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_631].attenuationParams)[0]);
                float _671 = (_664 * _664) / (_668 * _668);
                float3 _672 = Fwd_TiledLightsShadeInfo._m0[_631].color.xyz * _671;
                float3 _769;
                bool _770;
                bool _771;
                if (_634 == 6)
                {
                    float3 _766;
                    bool _767;
                    bool _768;
                    if (_671 > 0.0)
                    {
                        float4 _730 = float4(_645, 1.0) * Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix;
                        float _731 = _730.w;
                        float2 _734 = _730.xy / float2(_731);
                        float _736 = _734.x;
                        float _737 = _734.y;
                        bool _743 = ((_731 < 0.0) || (precise::min(_736, _737) < 0.0)) || (precise::max(_736, _737) > 1.0);
                        float3 _760;
                        if (_743)
                        {
                            _760 = _672;
                        }
                        else
                        {
                            float3 _754 = float3(_736, _737, float(Fwd_TiledLightsShadeInfo._m0[_631].resIndex & 65535u));
                            _760 = _672 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _754.xy, uint(rint(_754.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_631].resIndex >> 16u) & 255u))).xxx;
                        }
                        _766 = _760;
                        _767 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_631].shadowParams)[0] > 0.0) ? true : false;
                        _768 = _743 ? true : false;
                    }
                    else
                    {
                        _766 = _672;
                        _767 = false;
                        _768 = false;
                    }
                    _769 = _766;
                    _770 = _767;
                    _771 = _768;
                }
                else
                {
                    bool _677 = _634 == 7;
                    bool _719;
                    if (_677)
                    {
                        float3 _680 = abs(_646);
                        float _681 = _680.x;
                        float _682 = _680.y;
                        float _684 = _680.z;
                        _719 = Fwd_TiledLightsShadeInfo._m0[_631].resIndex != uint((((int(_681 > _682) * int(_681 > _684)) * int(_646.x == _681)) + ((int(_681 <= _682) * int(_682 > _684)) * (2 + int(_646.y == _682)))) + ((int(_681 <= _684) * int(_682 <= _684)) * (4 + int(_646.z == _684))));
                    }
                    else
                    {
                        _719 = false;
                    }
                    _769 = _672;
                    _770 = _677 ? true : false;
                    _771 = _719;
                }
                float3 _1745;
                float3 _1746;
                if (!_771)
                {
                    float _786;
                    if (_770)
                    {
                        uint3 _781 = uint3(int3(_257, _258, int(Fwd_TiledLightsShadeInfo._m0[_631].shadowMaskIndex)));
                        _786 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_781.xy), uint(_781.z), 0u)).x;
                    }
                    else
                    {
                        _786 = 1.0;
                    }
                    float3 _787 = _769 * _786;
                    float _794 = fast::clamp(dot(_244, _655), 0.0, 1.0);
                    float3 _1738;
                    float3 _1739;
                    if (_634 == 8)
                    {
                        float _850 = float(Fwd_TiledLightsShadeInfo._m0[_631].resIndex & 65535u);
                        float3 _1736;
                        float3 _1737;
                        do
                        {
                            float3 _857 = float3(Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[0].z);
                            float3 _861 = float3(Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[1].z);
                            float3 _865 = float3(Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[2].z);
                            float3 _869 = float3(Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[3].z);
                            uint _871 = uint(Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[0].w);
                            bool _873 = Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[1].w != 0.0;
                            bool _875 = Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[2].w != 0.0;
                            float3 _885 = _857 - in.in_var_TEXCOORD3.xyz;
                            bool _887 = dot(_885, cross(_861 - _857, _869 - _857)) < 0.0;
                            bool _888 = !_873;
                            if (_887 && _888)
                            {
                                _1736 = float3(0.0);
                                _1737 = float3(0.0);
                                break;
                            }
                            float _894 = fast::clamp(dot(_244, _377), 0.0, 1.0);
                            float2 _899 = (float2(precise::max(_317, 0.0199999995529651641845703125), sqrt(1.0 - _894)) * 0.984375) + float2(0.0078125);
                            float4 _903 = LTCTex_1.sample(SampStateTrilinearClamp, _899, level(0.0));
                            float4 _907 = LTCTex_2.sample(SampStateTrilinearClamp, _899, level(0.0));
                            float3x3 _914 = float3x3(float3(_903.x, 0.0, _903.z), float3(0.0, 1.0, 0.0), float3(_903.y, 0.0, _903.w));
                            float3 _917 = fast::normalize(_377 - (_244 * _894));
                            float3 _918 = cross(_244, _917);
                            float3 _1726;
                            float3 _1727;
                            if (_871 == 1u)
                            {
                                float3x3 _1416 = float3x3(_917, _918, _244);
                                float3x3 _1417 = _1416 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1418 = _885 * _1417;
                                float3 _1419 = _861 - in.in_var_TEXCOORD3.xyz;
                                float3 _1420 = _1419 * _1417;
                                float3 _1421 = _865 - in.in_var_TEXCOORD3.xyz;
                                float3 _1423 = _869 - in.in_var_TEXCOORD3.xyz;
                                float3 _1424 = _1423 * _1417;
                                float3 _1467;
                                if (_875)
                                {
                                    float3 _1427 = _1420 - _1418;
                                    float3 _1428 = _1424 - _1418;
                                    float3 _1429 = cross(_1427, _1428);
                                    float _1430 = dot(_1429, _1429);
                                    float _1431 = dot(_1429, _1418);
                                    float3 _1435 = ((_1429 * _1431) / float3(_1430)) - _1418;
                                    float _1436 = dot(_1427, _1428);
                                    float _1438 = 1.0 / dot(_1427, _1427);
                                    float3 _1441 = _1428 - ((_1427 * _1436) * _1438);
                                    float _1444 = dot(_1441, _1435) / dot(_1441, _1441);
                                    float3 _1459 = float3(float2(0.125) + (float2((dot(_1427, _1435) * _1438) - ((_1436 * _1438) * _1444), _1444) * 0.75), _850);
                                    _1467 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1459.xy, uint(rint(_1459.z)), level(log(2048.0 * (abs(_1431) / powr(_1430, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1467 = float3(1.0);
                                }
                                float3 _1468 = fast::normalize(_1418);
                                float3 _1469 = fast::normalize(_1420);
                                float3 _1470 = fast::normalize(_1421 * _1417);
                                float3 _1471 = fast::normalize(_1424);
                                float _1472 = dot(_1468, _1469);
                                float _1473 = abs(_1472);
                                float _1481 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1473)) * _1473)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1473) * _1473));
                                float _1492 = dot(_1469, _1470);
                                float _1493 = abs(_1492);
                                float _1501 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1493)) * _1493)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1493) * _1493));
                                float _1513 = dot(_1470, _1471);
                                float _1514 = abs(_1513);
                                float _1522 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1514)) * _1514)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1514) * _1514));
                                float _1534 = dot(_1471, _1468);
                                float _1535 = abs(_1534);
                                float _1543 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1535)) * _1535)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1535) * _1535));
                                float3 _1554 = (((cross(_1468, _1469) * ((_1472 > 0.0) ? _1481 : ((0.5 * rsqrt(precise::max(1.0 - (_1472 * _1472), 1.0000000116860974230803549289703e-07))) - _1481))) + (cross(_1469, _1470) * ((_1492 > 0.0) ? _1501 : ((0.5 * rsqrt(precise::max(1.0 - (_1492 * _1492), 1.0000000116860974230803549289703e-07))) - _1501)))) + (cross(_1470, _1471) * ((_1513 > 0.0) ? _1522 : ((0.5 * rsqrt(precise::max(1.0 - (_1513 * _1513), 1.0000000116860974230803549289703e-07))) - _1522)))) + (cross(_1471, _1468) * ((_1534 > 0.0) ? _1543 : ((0.5 * rsqrt(precise::max(1.0 - (_1534 * _1534), 1.0000000116860974230803549289703e-07))) - _1543)));
                                float _1555 = length(_1554);
                                float _1556 = _1554.z;
                                float3x3 _1573 = _1416 * _914;
                                float3 _1574 = _885 * _1573;
                                float3 _1575 = _1419 * _1573;
                                float3 _1577 = _1423 * _1573;
                                float3 _1620;
                                if (_875)
                                {
                                    float3 _1580 = _1575 - _1574;
                                    float3 _1581 = _1577 - _1574;
                                    float3 _1582 = cross(_1580, _1581);
                                    float _1583 = dot(_1582, _1582);
                                    float _1584 = dot(_1582, _1574);
                                    float3 _1588 = ((_1582 * _1584) / float3(_1583)) - _1574;
                                    float _1589 = dot(_1580, _1581);
                                    float _1591 = 1.0 / dot(_1580, _1580);
                                    float3 _1594 = _1581 - ((_1580 * _1589) * _1591);
                                    float _1597 = dot(_1594, _1588) / dot(_1594, _1594);
                                    float3 _1612 = float3(float2(0.125) + (float2((dot(_1580, _1588) * _1591) - ((_1589 * _1591) * _1597), _1597) * 0.75), _850);
                                    _1620 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1612.xy, uint(rint(_1612.z)), level(log(2048.0 * (abs(_1584) / powr(_1583, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1620 = float3(1.0);
                                }
                                float3 _1621 = fast::normalize(_1574);
                                float3 _1622 = fast::normalize(_1575);
                                float3 _1623 = fast::normalize(_1421 * _1573);
                                float3 _1624 = fast::normalize(_1577);
                                float _1625 = dot(_1621, _1622);
                                float _1626 = abs(_1625);
                                float _1634 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1626)) * _1626)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1626) * _1626));
                                float _1645 = dot(_1622, _1623);
                                float _1646 = abs(_1645);
                                float _1654 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1646)) * _1646)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1646) * _1646));
                                float _1666 = dot(_1623, _1624);
                                float _1667 = abs(_1666);
                                float _1675 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1667)) * _1667)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1667) * _1667));
                                float _1687 = dot(_1624, _1621);
                                float _1688 = abs(_1687);
                                float _1696 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1688)) * _1688)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1688) * _1688));
                                float3 _1707 = (((cross(_1621, _1622) * ((_1625 > 0.0) ? _1634 : ((0.5 * rsqrt(precise::max(1.0 - (_1625 * _1625), 1.0000000116860974230803549289703e-07))) - _1634))) + (cross(_1622, _1623) * ((_1645 > 0.0) ? _1654 : ((0.5 * rsqrt(precise::max(1.0 - (_1645 * _1645), 1.0000000116860974230803549289703e-07))) - _1654)))) + (cross(_1623, _1624) * ((_1666 > 0.0) ? _1675 : ((0.5 * rsqrt(precise::max(1.0 - (_1666 * _1666), 1.0000000116860974230803549289703e-07))) - _1675)))) + (cross(_1624, _1621) * ((_1687 > 0.0) ? _1696 : ((0.5 * rsqrt(precise::max(1.0 - (_1687 * _1687), 1.0000000116860974230803549289703e-07))) - _1696)));
                                float _1708 = length(_1707);
                                float _1709 = _1707.z;
                                _1726 = float3(_1555 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_887 ? (-_1556) : _1556) / _1555) * 0.5) + 0.5, _1555) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1467;
                                _1727 = float3(_1708 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_887 ? (-_1709) : _1709) / _1708) * 0.5) + 0.5, _1708) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1620;
                            }
                            else
                            {
                                float3 _1414;
                                float3 _1415;
                                if (_871 == 2u)
                                {
                                    float3 _937;
                                    float3 _939;
                                    float3 _941;
                                    float3 _1176;
                                    do
                                    {
                                        float3x3 _930 = float3x3(_917, _918, _244);
                                        float3 _931 = _885 * _930;
                                        float3 _933 = (_861 - in.in_var_TEXCOORD3.xyz) * _930;
                                        float3 _935 = (_865 - in.in_var_TEXCOORD3.xyz) * _930;
                                        _937 = (_931 + _935) * 0.5;
                                        _939 = (_933 - _935) * 0.5;
                                        _941 = (_933 - _931) * 0.5;
                                        float3 _942 = _937 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _943 = _939 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _944 = _941 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _946 = dot(cross(_943, _944), _942);
                                        bool _947 = _946 < 9.9999999747524270787835121154785e-07;
                                        if (_888 && _947)
                                        {
                                            _1176 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_873 && _947) && (_946 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1176 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _957 = dot(_943, _943);
                                        float _958 = dot(_944, _944);
                                        float _959 = dot(_943, _944);
                                        float _961 = _957 * _958;
                                        float _1014;
                                        float _1015;
                                        float3 _1016;
                                        float3 _1017;
                                        if ((abs(_959) / sqrt(_961)) > 0.001000000047497451305389404296875)
                                        {
                                            float _974 = _957 + _958;
                                            float _979 = 2.0 * sqrt(((-_959) * _959) + _961);
                                            float _982 = 0.5 * sqrt(_974 - _979);
                                            float _985 = 0.5 * sqrt(_974 + _979);
                                            float _986 = _982 + _985;
                                            float _987 = _982 - _985;
                                            float _988 = _986 * _986;
                                            float _989 = _987 * _987;
                                            float3 _1008;
                                            float3 _1009;
                                            if (_957 > _958)
                                            {
                                                float3 _1001 = _943 * _959;
                                                _1008 = _1001 + (_944 * (_989 - _957));
                                                _1009 = _1001 + (_944 * (_988 - _957));
                                            }
                                            else
                                            {
                                                float3 _994 = _944 * _959;
                                                _1008 = _994 + (_943 * (_989 - _958));
                                                _1009 = _994 + (_943 * (_988 - _958));
                                            }
                                            _1014 = 1.0 / _989;
                                            _1015 = 1.0 / _988;
                                            _1016 = fast::normalize(_1008);
                                            _1017 = fast::normalize(_1009);
                                        }
                                        else
                                        {
                                            float _968 = 1.0 / _957;
                                            float _969 = 1.0 / _958;
                                            _1014 = _969;
                                            _1015 = _968;
                                            _1016 = _944 * sqrt(_969);
                                            _1017 = _943 * sqrt(_968);
                                        }
                                        float3 _1018 = cross(_1017, _1016);
                                        float3 _1024;
                                        if (dot(_942, _1018) < 0.0)
                                        {
                                            _1024 = _1018 * (-1.0);
                                        }
                                        else
                                        {
                                            _1024 = _1018;
                                        }
                                        float _1025 = dot(_1024, _942);
                                        float _1027 = dot(_1017, _942) / _1025;
                                        float _1029 = dot(_1016, _942) / _1025;
                                        float _1030 = _1025 * _1025;
                                        float _1031 = _1015 * _1030;
                                        float _1032 = _1014 * _1030;
                                        float _1033 = _1031 * _1032;
                                        float _1035 = 1.0 + (_1027 * _1027);
                                        float _1036 = _1029 * _1029;
                                        float4 _1046 = float4(_1033, ((_1033 * (_1035 + _1036)) - _1031) - _1032, (1.0 - (_1031 * _1035)) - (_1032 * (1.0 + _1036)), 1.0);
                                        float2 _1048 = _1046.yz * float2(0.3333333432674407958984375);
                                        float _1050 = _1048.y;
                                        float _1051 = _1048.x;
                                        float _1052 = -_1050;
                                        float _1054 = (_1052 * _1050) + _1051;
                                        float _1055 = -_1051;
                                        float _1057 = (_1055 * _1050) + _1033;
                                        float _1060 = dot(float2(_1050, _1055), float4(_1046.x, _1048.x, _1048.y, _1046.w).xy);
                                        float _1070 = sqrt(dot(float2(4.0 * _1054, -_1057), float3(_1054, _1057, _1060).zy));
                                        float _1073 = precise::atan2(_1070, -((((-2.0) * _1050) * _1054) + _1057)) * 0.3333333432674407958984375;
                                        float _1076 = 2.0 * sqrt(-_1054);
                                        float _1078 = _1076 * cos(_1073);
                                        float _1081 = _1076 * cos(_1073 + 2.0943334102630615234375);
                                        float _1086 = (((_1078 + _1081) > (2.0 * _1050)) ? _1078 : _1081) - _1050;
                                        float _1087 = -_1033;
                                        float _1089 = 2.0 * _1051;
                                        float _1095 = precise::atan2(_1033 * _1070, -((_1087 * _1057) + (_1089 * _1060))) * 0.3333333432674407958984375;
                                        float _1098 = 2.0 * sqrt(-_1060);
                                        float _1100 = _1098 * cos(_1095);
                                        float _1103 = _1098 * cos(_1095 + 2.0943334102630615234375);
                                        float _1107 = (((_1100 + _1103) < _1089) ? _1100 : _1103) + _1051;
                                        float _1110 = ((-_1086) * _1107) - _1087;
                                        float _1118 = _1087 / _1107;
                                        float _1119 = ((_1051 * _1110) - (_1050 * (_1086 * _1087))) / ((_1052 * _1110) + (_1051 * _1107));
                                        float3 _1120 = float3(_1118, _1119, _1086);
                                        float3 _1135;
                                        if ((_1118 < _1119) && (_1118 < _1086))
                                        {
                                            _1135 = _1120.yxz;
                                        }
                                        else
                                        {
                                            float3 _1133;
                                            if ((_1086 < _1118) && (_1086 < _1119))
                                            {
                                                _1133 = _1120.xzy;
                                            }
                                            else
                                            {
                                                _1133 = _1120;
                                            }
                                            _1135 = _1133;
                                        }
                                        float _1150 = -_1135.y;
                                        float _1152 = sqrt(_1150 / _1135.z);
                                        float _1154 = sqrt(_1150 / _1135.x);
                                        float _1162 = (_1152 * _1154) * rsqrt((1.0 + (_1152 * _1152)) * (1.0 + (_1154 * _1154)));
                                        _1176 = float3(_1162 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1031 * _1027) / (_1031 - _1135.y), (_1032 * _1029) / (_1032 - _1135.y), 1.0) * transpose(float3x3(_1017, _1016, _1024))).z * 0.5) + 0.5, _1162) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1413;
                                    do
                                    {
                                        float3 _1179 = _937 * _914;
                                        float3 _1180 = _939 * _914;
                                        float3 _1181 = _941 * _914;
                                        float _1183 = dot(cross(_1180, _1181), _1179);
                                        bool _1184 = _1183 < 9.9999999747524270787835121154785e-07;
                                        if (_888 && _1184)
                                        {
                                            _1413 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_873 && _1184) && (_1183 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1413 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1194 = dot(_1180, _1180);
                                        float _1195 = dot(_1181, _1181);
                                        float _1196 = dot(_1180, _1181);
                                        float _1198 = _1194 * _1195;
                                        float _1251;
                                        float _1252;
                                        float3 _1253;
                                        float3 _1254;
                                        if ((abs(_1196) / sqrt(_1198)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1211 = _1194 + _1195;
                                            float _1216 = 2.0 * sqrt(((-_1196) * _1196) + _1198);
                                            float _1219 = 0.5 * sqrt(_1211 - _1216);
                                            float _1222 = 0.5 * sqrt(_1211 + _1216);
                                            float _1223 = _1219 + _1222;
                                            float _1224 = _1219 - _1222;
                                            float _1225 = _1223 * _1223;
                                            float _1226 = _1224 * _1224;
                                            float3 _1245;
                                            float3 _1246;
                                            if (_1194 > _1195)
                                            {
                                                float3 _1238 = _1180 * _1196;
                                                _1245 = _1238 + (_1181 * (_1226 - _1194));
                                                _1246 = _1238 + (_1181 * (_1225 - _1194));
                                            }
                                            else
                                            {
                                                float3 _1231 = _1181 * _1196;
                                                _1245 = _1231 + (_1180 * (_1226 - _1195));
                                                _1246 = _1231 + (_1180 * (_1225 - _1195));
                                            }
                                            _1251 = 1.0 / _1226;
                                            _1252 = 1.0 / _1225;
                                            _1253 = fast::normalize(_1245);
                                            _1254 = fast::normalize(_1246);
                                        }
                                        else
                                        {
                                            float _1205 = 1.0 / _1194;
                                            float _1206 = 1.0 / _1195;
                                            _1251 = _1206;
                                            _1252 = _1205;
                                            _1253 = _1181 * sqrt(_1206);
                                            _1254 = _1180 * sqrt(_1205);
                                        }
                                        float3 _1255 = cross(_1254, _1253);
                                        float3 _1261;
                                        if (dot(_1179, _1255) < 0.0)
                                        {
                                            _1261 = _1255 * (-1.0);
                                        }
                                        else
                                        {
                                            _1261 = _1255;
                                        }
                                        float _1262 = dot(_1261, _1179);
                                        float _1264 = dot(_1254, _1179) / _1262;
                                        float _1266 = dot(_1253, _1179) / _1262;
                                        float _1267 = _1262 * _1262;
                                        float _1268 = _1252 * _1267;
                                        float _1269 = _1251 * _1267;
                                        float _1270 = _1268 * _1269;
                                        float _1272 = 1.0 + (_1264 * _1264);
                                        float _1273 = _1266 * _1266;
                                        float4 _1283 = float4(_1270, ((_1270 * (_1272 + _1273)) - _1268) - _1269, (1.0 - (_1268 * _1272)) - (_1269 * (1.0 + _1273)), 1.0);
                                        float2 _1285 = _1283.yz * float2(0.3333333432674407958984375);
                                        float _1289 = -_1285.y;
                                        float _1291 = (_1289 * _1285.y) + _1285.x;
                                        float _1292 = -_1285.x;
                                        float _1294 = (_1292 * _1285.y) + _1270;
                                        float _1297 = dot(float2(_1285.y, _1292), float4(_1283.x, _1285.x, _1285.y, _1283.w).xy);
                                        float _1307 = sqrt(dot(float2(4.0 * _1291, -_1294), float3(_1291, _1294, _1297).zy));
                                        float _1310 = precise::atan2(_1307, -((((-2.0) * _1285.y) * _1291) + _1294)) * 0.3333333432674407958984375;
                                        float _1313 = 2.0 * sqrt(-_1291);
                                        float _1315 = _1313 * cos(_1310);
                                        float _1318 = _1313 * cos(_1310 + 2.0943334102630615234375);
                                        float _1323 = (((_1315 + _1318) > (2.0 * _1285.y)) ? _1315 : _1318) - _1285.y;
                                        float _1324 = -_1270;
                                        float _1326 = 2.0 * _1285.x;
                                        float _1332 = precise::atan2(_1270 * _1307, -((_1324 * _1294) + (_1326 * _1297))) * 0.3333333432674407958984375;
                                        float _1335 = 2.0 * sqrt(-_1297);
                                        float _1337 = _1335 * cos(_1332);
                                        float _1340 = _1335 * cos(_1332 + 2.0943334102630615234375);
                                        float _1344 = (((_1337 + _1340) < _1326) ? _1337 : _1340) + _1285.x;
                                        float _1347 = ((-_1323) * _1344) - _1324;
                                        float _1355 = _1324 / _1344;
                                        float _1356 = ((_1285.x * _1347) - (_1285.y * (_1323 * _1324))) / ((_1289 * _1347) + (_1285.x * _1344));
                                        float3 _1357 = float3(_1355, _1356, _1323);
                                        float3 _1372;
                                        if ((_1355 < _1356) && (_1355 < _1323))
                                        {
                                            _1372 = _1357.yxz;
                                        }
                                        else
                                        {
                                            float3 _1370;
                                            if ((_1323 < _1355) && (_1323 < _1356))
                                            {
                                                _1370 = _1357.xzy;
                                            }
                                            else
                                            {
                                                _1370 = _1357;
                                            }
                                            _1372 = _1370;
                                        }
                                        float _1387 = -_1372.y;
                                        float _1389 = sqrt(_1387 / _1372.z);
                                        float _1391 = sqrt(_1387 / _1372.x);
                                        float _1399 = (_1389 * _1391) * rsqrt((1.0 + (_1389 * _1389)) * (1.0 + (_1391 * _1391)));
                                        _1413 = float3(_1399 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1268 * _1264) / (_1268 - _1372.y), (_1269 * _1266) / (_1269 - _1372.y), 1.0) * transpose(float3x3(_1254, _1253, _1261))).z * 0.5) + 0.5, _1399) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1414 = _1176;
                                    _1415 = _1413;
                                }
                                else
                                {
                                    _1414 = float3(0.0);
                                    _1415 = float3(0.0);
                                }
                                _1726 = _1414;
                                _1727 = _1415;
                            }
                            _1736 = _1726;
                            _1737 = _1727 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_631].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _244), 0.0, 1.0)) * _907.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _907.y));
                            break;
                        } while(false);
                        _1738 = _1736;
                        _1739 = _1737;
                    }
                    else
                    {
                        float3 _800 = fast::normalize(_273 + _655);
                        float3 _803 = float3(_794);
                        float3 _804 = float3(fast::clamp(dot(_273, _800), 0.0, 1.0));
                        float3 _808 = _292 + (((_804 * 2.0) * _804) * _278);
                        float _809 = _808.x;
                        float3 _810 = float3(1.0) - _803;
                        float _811 = _810.x;
                        float3 _822;
                        _822.x = (_803 * ((mix(1.0, _809, (((_811 * _811) * _811) * _811) * _811) * mix(1.0, _809, _310)) * _291)).x;
                        float _824 = fast::clamp(dot(_244, _800), 0.0, 1.0);
                        float _828 = (((_824 * _319) - _824) * _824) + 1.0;
                        _1738 = _822;
                        _1739 = (mix(PER_MATERIAL.MatSpecColor.xyz, _348, float3(powr(1.0 - fast::clamp(dot(_655, _800), 0.0, 1.0), 5.0))) * ((_319 / (_828 * _828)) * (0.5 / ((_794 * _333) + (_285 * sqrt(((((-_794) * _319) + _794) * _794) + _319)))))) * _794;
                    }
                    _1745 = _607 + (_1739 * _787);
                    _1746 = _609 + (_787 * _1738.x);
                }
                else
                {
                    _1745 = _607;
                    _1746 = _609;
                }
                _608 = _1745;
                _610 = _1746;
            }
            else
            {
                _608 = _607;
                _610 = _609;
            }
            _605 = _604;
            _612 = _611;
            int _1749;
            uint _1751;
            uint _1752;
            int _1748 = _613;
            for (;;)
            {
                if (_612 < 8u)
                {
                    _1749 = int(spvFindLSB(_605 & uint((_1748 < 31) ? (~((1 << ((_1748 + 1) & 31)) - 1)) : 0)));
                    if (_1749 >= 0)
                    {
                        _614 = _1749;
                        break;
                    }
                    _1752 = _612 + 1u;
                    _1751 = Fwd_TileLightMask.read(uint((_1752 + _375))).x;
                    _1748 = _1749;
                    _605 = _1751;
                    _612 = _1752;
                    continue;
                }
                else
                {
                    _614 = _1748;
                    break;
                }
            }
            _604 = _605;
            _607 = _608;
            _609 = _610;
            _611 = _612;
            _613 = _614;
            continue;
        }
        float3 _625 = ((_609 * ((PER_MATERIAL.MatDifColor.xyz * _238.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _607) + _197;
        float4 _626 = float4(_625.x, _625.y, _625.z, float4(0.0).w);
        _626.w = 1.0;
        _1772 = float4(_626.x, _626.y, _626.z, _626.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1772;
    return out;
}

