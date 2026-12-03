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
    char _m7_pad[64];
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

constant float3 _157 = {};
constant float3 _158 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> LTCTex_2 [[texture(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texture2d<float> LTCTex_1 [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> Fwd_RandomRotations [[texture(9)]], texture2d<float> diffuseTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1784;
    do
    {
        float3 _173 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _175 = dot(_173, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _199;
        if (_175)
        {
            float4 _184 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _185 = _184.xyz;
            _199 = _173 * precise::max((_185 * powr(precise::max(dot(_185, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.x - 1.0)).xyz * _184.w, float3(0.0)).xyz;
        }
        else
        {
            _199 = _173;
        }
        if (_175 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1784 = float4(_199.x, _199.y, _199.z, float4(0.0).w);
            break;
        }
        if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
        {
            discard_fragment();
        }
        float4 _229 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _230 = float3(_229.y, _229.x, _157.z);
        float2 _231 = _229.yx;
        _230.z = sqrt(fast::clamp(1.0 + dot(_231, -_231), 0.0, 1.0));
        float4 _244 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float _246 = PER_MATERIAL.MatSpecColor.w * _244.x;
        float4 _252 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _259 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _230);
        float2 _264 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _269 = _264 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _272 = int(_269.x);
        int _273 = int(_269.y);
        int3 _275 = int4(_272, _273, 0, 0).xyz;
        float3 _286 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_275.xy), uint(_275.z), 0).x);
        float3 _288 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _290 = fast::clamp(dot(_259, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _292 = 1.0 - precise::min(_246, 1.0);
        float _293 = _292 * _292;
        float3 _295 = fast::normalize(_288 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _299 = abs(dot(_259, _288));
        float _300 = _299 + 9.9999997473787516355514526367188e-06;
        float3 _301 = float3(_290);
        float3 _303 = float3(fast::clamp(dot(_288, _295), 0.0, 1.0));
        float _306 = mix(1.0, 0.662251651287078857421875, _293);
        float3 _307 = float3(0.5 * _293);
        float3 _311 = _307 + (((_303 * 2.0) * _303) * _293);
        float _312 = _311.x;
        float3 _313 = float3(1.0) - _301;
        float _314 = _313.x;
        float3 _320 = float3(1.0) - precise::max(float3(_300), float3(0.100000001490116119384765625));
        float _321 = _320.x;
        float _325 = (((_321 * _321) * _321) * _321) * _321;
        float _331 = 1.0 - _246;
        float _332 = _331 * _331;
        float _333 = precise::max(_332, 0.001000000047497451305389404296875);
        float _334 = _333 * _333;
        float _336 = fast::clamp(dot(_259, _295), 0.0, 1.0);
        float _340 = (((_336 * _334) - _336) * _336) + 1.0;
        float _348 = sqrt((((((-9.9999997473787516355514526367188e-06) - _299) * _334) + _300) * _300) + _334);
        float3 _363 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _377 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _379 = _377.x;
        uint _390 = ((uint(_264.y * float(_377.y)) * _379) + uint(_264.x * float(_379))) * 8u;
        float3 _391 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _392 = -_391;
        float _394 = 6.0 - (_246 * 6.0);
        float _396 = fast::clamp(dot(_392, _259), 0.0, 1.0);
        float4 _400 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_396, _246), level(0.0));
        float3 _403 = mix(_400.xxx, _400.yyy, PER_MATERIAL.MatSpecColor.xyz);
        float4 _406 = Fwd_RandomRotations.read(uint2(uint2(_269)), 0u);
        float _407 = _406.w;
        float _409 = fast::clamp(1.0 - _407, 0.0, 1.0);
        float _412 = fast::clamp(1.0 - (_407 * 1.5), 0.0, 1.0);
        float _413 = _409 * _409;
        float _415 = precise::max(_412 * _412, 0.300000011920928955078125);
        float _420 = fast::clamp((powr(_396 + _415, _246) - 1.0) + _415, 0.0, 1.0);
        float3 _424;
        float3 _427;
        _424 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _363, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _295), 0.0, 1.0), 5.0))) * ((_334 / (_340 * _340)) * (0.5 / ((_290 * _348) + (_300 * sqrt(((((-_290) * _334) + _290) * _290) + _334)))))) * _290) * _286;
        _427 = _286 * (_301 * ((mix(1.0, _312, (((_314 * _314) * _314) * _314) * _314) * mix(1.0, _312, _325)) * _306)).x;
        float3 _425;
        float3 _428;
        float _430;
        int _432;
        uint _434;
        uint _436;
        int _439;
        float _429 = 0.0;
        int _431 = -1;
        uint _433 = Fwd_TileLightMask._m0[_390];
        uint _435 = 0u;
        for (;;)
        {
            _439 = _431;
            _434 = _433;
            _436 = _435;
            int _440;
            uint _442;
            uint _443;
            for (;;)
            {
                if (_436 < 8u)
                {
                    _440 = int(spvFindLSB(_434 & uint((_439 < 31) ? (~((1 << ((_439 + 1) & 31)) - 1)) : 0)));
                    if (_440 >= 0)
                    {
                        _432 = _440;
                        break;
                    }
                    _443 = _436 + 1u;
                    _442 = Fwd_TileLightMask._m0[_443 + _390];
                    _439 = _440;
                    _434 = _442;
                    _436 = _443;
                    continue;
                }
                else
                {
                    _432 = _439;
                    break;
                }
            }
            uint _464 = uint(_432) + (_436 * 32u);
            int _467 = int(Fwd_TiledLightsShadeInfo._m0[_464].lightType);
            if ((_432 < 0) || (_467 > 4))
            {
                break;
            }
            if (((_467 == 1) && (_429 < 1.0)) && true)
            {
                float3 _490 = Fwd_TiledLightsShadeInfo._m0[_464].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _494 = dot(Fwd_TiledLightsShadeInfo._m0[_464].projectorMatrix[0u].xyz, _490);
                float _498 = dot(Fwd_TiledLightsShadeInfo._m0[_464].projectorMatrix[1u].xyz, _490);
                float _502 = dot(Fwd_TiledLightsShadeInfo._m0[_464].projectorMatrix[2u].xyz, _490);
                float3 _503 = float3(_494, _498, _502);
                float3 _614;
                float3 _615;
                float _616;
                if (((abs(_494) < 1.0) && (abs(_498) < 1.0)) && (abs(_502) < 1.0))
                {
                    float3 _514 = _503 * _503;
                    float3 _515 = _514.yzx;
                    float3 _516 = _514.zxy;
                    float3 _529 = (_503 * sqrt((float3(1.0) - ((_515 + _516) * 0.5)) + ((_515 * _516) * 0.3333333432674407958984375))) * 1.0;
                    float _535 = fast::clamp(fast::clamp(1.0 + dot(_529, -_529), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_464].attenuationParams)[1], 0.0, 1.0);
                    float _551 = (1.0 - _429) * (((_535 * _535) * (3.0 - (2.0 * _535))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_464].attenuationParams)[0]);
                    float _553 = float(Fwd_TiledLightsShadeInfo._m0[_464].resIndex & 65535u);
                    float4 _557 = float4(_259, _553);
                    float3 _567 = Fwd_TiledLightsShadeInfo._m0[_464].color.xyz * _551;
                    float3 _578 = fast::normalize(reflect(_391, _259));
                    float3 _584 = select((_490 + Fwd_TiledLightsShadeInfo._m0[_464].shadowMatrix[0u].xyz) / _578, (_490 + Fwd_TiledLightsShadeInfo._m0[_464].shadowMatrix[1u].xyz) / _578, _578 > float3(0.0));
                    float4 _597 = float4((-_490) + (_578 * precise::min(precise::min(_584.x, _584.y), _584.z)), _553);
                    float4 _601 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _597.xyz, uint(rint(_597.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_464].resIndex >> 24u) & 255u), _394)));
                    _614 = _424 + ((((float3(_601.xyz) * _403).xyz * _567) * _420) * Fwd_TiledLightsShadeInfo._m0[_464].color.w);
                    _615 = _427 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _557.xyz, uint(rint(_557.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_464].resIndex >> 16u) & 255u))).xyz).xyz * _567) * _413);
                    _616 = _429 + _551;
                }
                else
                {
                    _614 = _424;
                    _615 = _427;
                    _616 = _429;
                }
                _425 = _614;
                _428 = _615;
                _430 = _616;
            }
            else
            {
                _425 = _424;
                _428 = _427;
                _430 = _429;
            }
            _424 = _425;
            _427 = _428;
            _429 = _430;
            _431 = _432;
            _433 = _434;
            _435 = _436;
            continue;
        }
        float3 _620;
        float3 _622;
        _620 = _424;
        _622 = _427;
        uint _618;
        float3 _621;
        float3 _623;
        uint _625;
        int _627;
        uint _617 = _434;
        uint _624 = _436;
        int _626 = _432;
        for (;;)
        {
            if (_626 < 0)
            {
                break;
            }
            uint _644 = uint(_626) + (_624 * 32u);
            int _647 = int(Fwd_TiledLightsShadeInfo._m0[_644].lightType);
            float3 _658 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _659 = Fwd_TiledLightsShadeInfo._m0[_644].posRad.xyz - _658;
            float _662 = length(_659);
            if ((true && (_647 > 4)) && (_662 < Fwd_TiledLightsShadeInfo._m0[_644].posRad.w))
            {
                float3 _668 = fast::normalize(_659);
                float _677 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_644].posRad.w - _662) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_644].posRad.w), 0.0, 1.0);
                float _681 = 1.0 + (precise::max(_662 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_644].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_644].attenuationParams)[0]);
                float _684 = (_677 * _677) / (_681 * _681);
                float3 _685 = Fwd_TiledLightsShadeInfo._m0[_644].color.xyz * _684;
                float3 _782;
                bool _783;
                bool _784;
                if (_647 == 6)
                {
                    float3 _779;
                    bool _780;
                    bool _781;
                    if (_684 > 0.0)
                    {
                        float4 _743 = float4(_658, 1.0) * Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix;
                        float _744 = _743.w;
                        float2 _747 = _743.xy / float2(_744);
                        float _749 = _747.x;
                        float _750 = _747.y;
                        bool _756 = ((_744 < 0.0) || (precise::min(_749, _750) < 0.0)) || (precise::max(_749, _750) > 1.0);
                        float3 _773;
                        if (_756)
                        {
                            _773 = _685;
                        }
                        else
                        {
                            float3 _767 = float3(_749, _750, float(Fwd_TiledLightsShadeInfo._m0[_644].resIndex & 65535u));
                            _773 = _685 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _767.xy, uint(rint(_767.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_644].resIndex >> 16u) & 255u))).xxx;
                        }
                        _779 = _773;
                        _780 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_644].shadowParams)[0] > 0.0) ? true : false;
                        _781 = _756 ? true : false;
                    }
                    else
                    {
                        _779 = _685;
                        _780 = false;
                        _781 = false;
                    }
                    _782 = _779;
                    _783 = _780;
                    _784 = _781;
                }
                else
                {
                    bool _690 = _647 == 7;
                    bool _732;
                    if (_690)
                    {
                        float3 _693 = abs(_659);
                        float _694 = _693.x;
                        float _695 = _693.y;
                        float _697 = _693.z;
                        _732 = Fwd_TiledLightsShadeInfo._m0[_644].resIndex != uint((((int(_694 > _695) * int(_694 > _697)) * int(_659.x == _694)) + ((int(_694 <= _695) * int(_695 > _697)) * (2 + int(_659.y == _695)))) + ((int(_694 <= _697) * int(_695 <= _697)) * (4 + int(_659.z == _697))));
                    }
                    else
                    {
                        _732 = false;
                    }
                    _782 = _685;
                    _783 = _690 ? true : false;
                    _784 = _732;
                }
                float3 _1758;
                float3 _1759;
                if (!_784)
                {
                    float _799;
                    if (_783)
                    {
                        uint3 _794 = uint3(int3(_272, _273, int(Fwd_TiledLightsShadeInfo._m0[_644].shadowMaskIndex)));
                        _799 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_794.xy), uint(_794.z), 0u)).x;
                    }
                    else
                    {
                        _799 = 1.0;
                    }
                    float3 _800 = _782 * _799;
                    float _807 = fast::clamp(dot(_259, _668), 0.0, 1.0);
                    float3 _1751;
                    float3 _1752;
                    if (_647 == 8)
                    {
                        float _863 = float(Fwd_TiledLightsShadeInfo._m0[_644].resIndex & 65535u);
                        float3 _1749;
                        float3 _1750;
                        do
                        {
                            float3 _870 = float3(Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[0].z);
                            float3 _874 = float3(Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[1].z);
                            float3 _878 = float3(Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[2].z);
                            float3 _882 = float3(Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[3].z);
                            uint _884 = uint(Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[0].w);
                            bool _886 = Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[1].w != 0.0;
                            bool _888 = Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[2].w != 0.0;
                            float3 _898 = _870 - in.in_var_TEXCOORD3.xyz;
                            bool _900 = dot(_898, cross(_874 - _870, _882 - _870)) < 0.0;
                            bool _901 = !_886;
                            if (_900 && _901)
                            {
                                _1749 = float3(0.0);
                                _1750 = float3(0.0);
                                break;
                            }
                            float _907 = fast::clamp(dot(_259, _392), 0.0, 1.0);
                            float2 _912 = (float2(precise::max(_332, 0.0199999995529651641845703125), sqrt(1.0 - _907)) * 0.984375) + float2(0.0078125);
                            float4 _916 = LTCTex_1.sample(SampStateTrilinearClamp, _912, level(0.0));
                            float4 _920 = LTCTex_2.sample(SampStateTrilinearClamp, _912, level(0.0));
                            float3x3 _927 = float3x3(float3(_916.x, 0.0, _916.z), float3(0.0, 1.0, 0.0), float3(_916.y, 0.0, _916.w));
                            float3 _930 = fast::normalize(_392 - (_259 * _907));
                            float3 _931 = cross(_259, _930);
                            float3 _1739;
                            float3 _1740;
                            if (_884 == 1u)
                            {
                                float3x3 _1429 = float3x3(_930, _931, _259);
                                float3x3 _1430 = _1429 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1431 = _898 * _1430;
                                float3 _1432 = _874 - in.in_var_TEXCOORD3.xyz;
                                float3 _1433 = _1432 * _1430;
                                float3 _1434 = _878 - in.in_var_TEXCOORD3.xyz;
                                float3 _1436 = _882 - in.in_var_TEXCOORD3.xyz;
                                float3 _1437 = _1436 * _1430;
                                float3 _1480;
                                if (_888)
                                {
                                    float3 _1440 = _1433 - _1431;
                                    float3 _1441 = _1437 - _1431;
                                    float3 _1442 = cross(_1440, _1441);
                                    float _1443 = dot(_1442, _1442);
                                    float _1444 = dot(_1442, _1431);
                                    float3 _1448 = ((_1442 * _1444) / float3(_1443)) - _1431;
                                    float _1449 = dot(_1440, _1441);
                                    float _1451 = 1.0 / dot(_1440, _1440);
                                    float3 _1454 = _1441 - ((_1440 * _1449) * _1451);
                                    float _1457 = dot(_1454, _1448) / dot(_1454, _1454);
                                    float3 _1472 = float3(float2(0.125) + (float2((dot(_1440, _1448) * _1451) - ((_1449 * _1451) * _1457), _1457) * 0.75), _863);
                                    _1480 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1472.xy, uint(rint(_1472.z)), level(log(2048.0 * (abs(_1444) / powr(_1443, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1480 = float3(1.0);
                                }
                                float3 _1481 = fast::normalize(_1431);
                                float3 _1482 = fast::normalize(_1433);
                                float3 _1483 = fast::normalize(_1434 * _1430);
                                float3 _1484 = fast::normalize(_1437);
                                float _1485 = dot(_1481, _1482);
                                float _1486 = abs(_1485);
                                float _1494 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1486)) * _1486)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1486) * _1486));
                                float _1505 = dot(_1482, _1483);
                                float _1506 = abs(_1505);
                                float _1514 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1506)) * _1506)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1506) * _1506));
                                float _1526 = dot(_1483, _1484);
                                float _1527 = abs(_1526);
                                float _1535 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1527)) * _1527)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1527) * _1527));
                                float _1547 = dot(_1484, _1481);
                                float _1548 = abs(_1547);
                                float _1556 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1548)) * _1548)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1548) * _1548));
                                float3 _1567 = (((cross(_1481, _1482) * ((_1485 > 0.0) ? _1494 : ((0.5 * rsqrt(precise::max(1.0 - (_1485 * _1485), 1.0000000116860974230803549289703e-07))) - _1494))) + (cross(_1482, _1483) * ((_1505 > 0.0) ? _1514 : ((0.5 * rsqrt(precise::max(1.0 - (_1505 * _1505), 1.0000000116860974230803549289703e-07))) - _1514)))) + (cross(_1483, _1484) * ((_1526 > 0.0) ? _1535 : ((0.5 * rsqrt(precise::max(1.0 - (_1526 * _1526), 1.0000000116860974230803549289703e-07))) - _1535)))) + (cross(_1484, _1481) * ((_1547 > 0.0) ? _1556 : ((0.5 * rsqrt(precise::max(1.0 - (_1547 * _1547), 1.0000000116860974230803549289703e-07))) - _1556)));
                                float _1568 = length(_1567);
                                float3x3 _1586 = _1429 * _927;
                                float3 _1587 = _898 * _1586;
                                float3 _1588 = _1432 * _1586;
                                float3 _1590 = _1436 * _1586;
                                float3 _1633;
                                if (_888)
                                {
                                    float3 _1593 = _1588 - _1587;
                                    float3 _1594 = _1590 - _1587;
                                    float3 _1595 = cross(_1593, _1594);
                                    float _1596 = dot(_1595, _1595);
                                    float _1597 = dot(_1595, _1587);
                                    float3 _1601 = ((_1595 * _1597) / float3(_1596)) - _1587;
                                    float _1602 = dot(_1593, _1594);
                                    float _1604 = 1.0 / dot(_1593, _1593);
                                    float3 _1607 = _1594 - ((_1593 * _1602) * _1604);
                                    float _1610 = dot(_1607, _1601) / dot(_1607, _1607);
                                    float3 _1625 = float3(float2(0.125) + (float2((dot(_1593, _1601) * _1604) - ((_1602 * _1604) * _1610), _1610) * 0.75), _863);
                                    _1633 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1625.xy, uint(rint(_1625.z)), level(log(2048.0 * (abs(_1597) / powr(_1596, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1633 = float3(1.0);
                                }
                                float3 _1634 = fast::normalize(_1587);
                                float3 _1635 = fast::normalize(_1588);
                                float3 _1636 = fast::normalize(_1434 * _1586);
                                float3 _1637 = fast::normalize(_1590);
                                float _1638 = dot(_1634, _1635);
                                float _1639 = abs(_1638);
                                float _1647 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1639)) * _1639)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1639) * _1639));
                                float _1658 = dot(_1635, _1636);
                                float _1659 = abs(_1658);
                                float _1667 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1659)) * _1659)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1659) * _1659));
                                float _1679 = dot(_1636, _1637);
                                float _1680 = abs(_1679);
                                float _1688 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1680)) * _1680)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1680) * _1680));
                                float _1700 = dot(_1637, _1634);
                                float _1701 = abs(_1700);
                                float _1709 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1701)) * _1701)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1701) * _1701));
                                float3 _1720 = (((cross(_1634, _1635) * ((_1638 > 0.0) ? _1647 : ((0.5 * rsqrt(precise::max(1.0 - (_1638 * _1638), 1.0000000116860974230803549289703e-07))) - _1647))) + (cross(_1635, _1636) * ((_1658 > 0.0) ? _1667 : ((0.5 * rsqrt(precise::max(1.0 - (_1658 * _1658), 1.0000000116860974230803549289703e-07))) - _1667)))) + (cross(_1636, _1637) * ((_1679 > 0.0) ? _1688 : ((0.5 * rsqrt(precise::max(1.0 - (_1679 * _1679), 1.0000000116860974230803549289703e-07))) - _1688)))) + (cross(_1637, _1634) * ((_1700 > 0.0) ? _1709 : ((0.5 * rsqrt(precise::max(1.0 - (_1700 * _1700), 1.0000000116860974230803549289703e-07))) - _1709)));
                                float _1721 = length(_1720);
                                float _1722 = _1720.z;
                                _1739 = float3(_1568 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_900 ? (-_1567.z) : _1567.z) / _1568) * 0.5) + 0.5, _1568) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1480;
                                _1740 = float3(_1721 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_900 ? (-_1722) : _1722) / _1721) * 0.5) + 0.5, _1721) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1633;
                            }
                            else
                            {
                                float3 _1427;
                                float3 _1428;
                                if (_884 == 2u)
                                {
                                    float3 _950;
                                    float3 _952;
                                    float3 _954;
                                    float3 _1189;
                                    do
                                    {
                                        float3x3 _943 = float3x3(_930, _931, _259);
                                        float3 _944 = _898 * _943;
                                        float3 _946 = (_874 - in.in_var_TEXCOORD3.xyz) * _943;
                                        float3 _948 = (_878 - in.in_var_TEXCOORD3.xyz) * _943;
                                        _950 = (_944 + _948) * 0.5;
                                        _952 = (_946 - _948) * 0.5;
                                        _954 = (_946 - _944) * 0.5;
                                        float3 _955 = _950 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _956 = _952 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _957 = _954 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _959 = dot(cross(_956, _957), _955);
                                        bool _960 = _959 < 9.9999999747524270787835121154785e-07;
                                        if (_901 && _960)
                                        {
                                            _1189 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_886 && _960) && (_959 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1189 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _970 = dot(_956, _956);
                                        float _971 = dot(_957, _957);
                                        float _972 = dot(_956, _957);
                                        float _974 = _970 * _971;
                                        float _1027;
                                        float _1028;
                                        float3 _1029;
                                        float3 _1030;
                                        if ((abs(_972) / sqrt(_974)) > 0.001000000047497451305389404296875)
                                        {
                                            float _987 = _970 + _971;
                                            float _992 = 2.0 * sqrt(((-_972) * _972) + _974);
                                            float _995 = 0.5 * sqrt(_987 - _992);
                                            float _998 = 0.5 * sqrt(_987 + _992);
                                            float _999 = _995 + _998;
                                            float _1000 = _995 - _998;
                                            float _1001 = _999 * _999;
                                            float _1002 = _1000 * _1000;
                                            float3 _1021;
                                            float3 _1022;
                                            if (_970 > _971)
                                            {
                                                float3 _1014 = _956 * _972;
                                                _1021 = _1014 + (_957 * (_1002 - _970));
                                                _1022 = _1014 + (_957 * (_1001 - _970));
                                            }
                                            else
                                            {
                                                float3 _1007 = _957 * _972;
                                                _1021 = _1007 + (_956 * (_1002 - _971));
                                                _1022 = _1007 + (_956 * (_1001 - _971));
                                            }
                                            _1027 = 1.0 / _1002;
                                            _1028 = 1.0 / _1001;
                                            _1029 = fast::normalize(_1021);
                                            _1030 = fast::normalize(_1022);
                                        }
                                        else
                                        {
                                            float _981 = 1.0 / _970;
                                            float _982 = 1.0 / _971;
                                            _1027 = _982;
                                            _1028 = _981;
                                            _1029 = _957 * sqrt(_982);
                                            _1030 = _956 * sqrt(_981);
                                        }
                                        float3 _1031 = cross(_1030, _1029);
                                        float3 _1037;
                                        if (dot(_955, _1031) < 0.0)
                                        {
                                            _1037 = _1031 * (-1.0);
                                        }
                                        else
                                        {
                                            _1037 = _1031;
                                        }
                                        float _1038 = dot(_1037, _955);
                                        float _1040 = dot(_1030, _955) / _1038;
                                        float _1042 = dot(_1029, _955) / _1038;
                                        float _1043 = _1038 * _1038;
                                        float _1044 = _1028 * _1043;
                                        float _1045 = _1027 * _1043;
                                        float _1046 = _1044 * _1045;
                                        float _1048 = 1.0 + (_1040 * _1040);
                                        float _1049 = _1042 * _1042;
                                        float4 _1059 = float4(_1046, ((_1046 * (_1048 + _1049)) - _1044) - _1045, (1.0 - (_1044 * _1048)) - (_1045 * (1.0 + _1049)), 1.0);
                                        float2 _1061 = _1059.yz * float2(0.3333333432674407958984375);
                                        float _1063 = _1061.y;
                                        float _1064 = _1061.x;
                                        float _1065 = -_1063;
                                        float _1067 = (_1065 * _1063) + _1064;
                                        float _1068 = -_1064;
                                        float _1070 = (_1068 * _1063) + _1046;
                                        float _1073 = dot(float2(_1063, _1068), float4(_1059.x, _1061.x, _1061.y, _1059.w).xy);
                                        float _1083 = sqrt(dot(float2(4.0 * _1067, -_1070), float3(_1067, _1070, _1073).zy));
                                        float _1086 = precise::atan2(_1083, -((((-2.0) * _1063) * _1067) + _1070)) * 0.3333333432674407958984375;
                                        float _1089 = 2.0 * sqrt(-_1067);
                                        float _1091 = _1089 * cos(_1086);
                                        float _1094 = _1089 * cos(_1086 + 2.0943334102630615234375);
                                        float _1099 = (((_1091 + _1094) > (2.0 * _1063)) ? _1091 : _1094) - _1063;
                                        float _1100 = -_1046;
                                        float _1102 = 2.0 * _1064;
                                        float _1108 = precise::atan2(_1046 * _1083, -((_1100 * _1070) + (_1102 * _1073))) * 0.3333333432674407958984375;
                                        float _1111 = 2.0 * sqrt(-_1073);
                                        float _1113 = _1111 * cos(_1108);
                                        float _1116 = _1111 * cos(_1108 + 2.0943334102630615234375);
                                        float _1120 = (((_1113 + _1116) < _1102) ? _1113 : _1116) + _1064;
                                        float _1123 = ((-_1099) * _1120) - _1100;
                                        float _1131 = _1100 / _1120;
                                        float _1132 = ((_1064 * _1123) - (_1063 * (_1099 * _1100))) / ((_1065 * _1123) + (_1064 * _1120));
                                        float3 _1133 = float3(_1131, _1132, _1099);
                                        float3 _1148;
                                        if ((_1131 < _1132) && (_1131 < _1099))
                                        {
                                            _1148 = _1133.yxz;
                                        }
                                        else
                                        {
                                            float3 _1146;
                                            if ((_1099 < _1131) && (_1099 < _1132))
                                            {
                                                _1146 = _1133.xzy;
                                            }
                                            else
                                            {
                                                _1146 = _1133;
                                            }
                                            _1148 = _1146;
                                        }
                                        float _1163 = -_1148.y;
                                        float _1165 = sqrt(_1163 / _1148.z);
                                        float _1167 = sqrt(_1163 / _1148.x);
                                        float _1175 = (_1165 * _1167) * rsqrt((1.0 + (_1165 * _1165)) * (1.0 + (_1167 * _1167)));
                                        _1189 = float3(_1175 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1044 * _1040) / (_1044 - _1148.y), (_1045 * _1042) / (_1045 - _1148.y), 1.0) * transpose(float3x3(_1030, _1029, _1037))).z * 0.5) + 0.5, _1175) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1426;
                                    do
                                    {
                                        float3 _1192 = _950 * _927;
                                        float3 _1193 = _952 * _927;
                                        float3 _1194 = _954 * _927;
                                        float _1196 = dot(cross(_1193, _1194), _1192);
                                        bool _1197 = _1196 < 9.9999999747524270787835121154785e-07;
                                        if (_901 && _1197)
                                        {
                                            _1426 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_886 && _1197) && (_1196 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1426 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1207 = dot(_1193, _1193);
                                        float _1208 = dot(_1194, _1194);
                                        float _1209 = dot(_1193, _1194);
                                        float _1211 = _1207 * _1208;
                                        float _1264;
                                        float _1265;
                                        float3 _1266;
                                        float3 _1267;
                                        if ((abs(_1209) / sqrt(_1211)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1224 = _1207 + _1208;
                                            float _1229 = 2.0 * sqrt(((-_1209) * _1209) + _1211);
                                            float _1232 = 0.5 * sqrt(_1224 - _1229);
                                            float _1235 = 0.5 * sqrt(_1224 + _1229);
                                            float _1236 = _1232 + _1235;
                                            float _1237 = _1232 - _1235;
                                            float _1238 = _1236 * _1236;
                                            float _1239 = _1237 * _1237;
                                            float3 _1258;
                                            float3 _1259;
                                            if (_1207 > _1208)
                                            {
                                                float3 _1251 = _1193 * _1209;
                                                _1258 = _1251 + (_1194 * (_1239 - _1207));
                                                _1259 = _1251 + (_1194 * (_1238 - _1207));
                                            }
                                            else
                                            {
                                                float3 _1244 = _1194 * _1209;
                                                _1258 = _1244 + (_1193 * (_1239 - _1208));
                                                _1259 = _1244 + (_1193 * (_1238 - _1208));
                                            }
                                            _1264 = 1.0 / _1239;
                                            _1265 = 1.0 / _1238;
                                            _1266 = fast::normalize(_1258);
                                            _1267 = fast::normalize(_1259);
                                        }
                                        else
                                        {
                                            float _1218 = 1.0 / _1207;
                                            float _1219 = 1.0 / _1208;
                                            _1264 = _1219;
                                            _1265 = _1218;
                                            _1266 = _1194 * sqrt(_1219);
                                            _1267 = _1193 * sqrt(_1218);
                                        }
                                        float3 _1268 = cross(_1267, _1266);
                                        float3 _1274;
                                        if (dot(_1192, _1268) < 0.0)
                                        {
                                            _1274 = _1268 * (-1.0);
                                        }
                                        else
                                        {
                                            _1274 = _1268;
                                        }
                                        float _1275 = dot(_1274, _1192);
                                        float _1277 = dot(_1267, _1192) / _1275;
                                        float _1279 = dot(_1266, _1192) / _1275;
                                        float _1280 = _1275 * _1275;
                                        float _1281 = _1265 * _1280;
                                        float _1282 = _1264 * _1280;
                                        float _1283 = _1281 * _1282;
                                        float _1285 = 1.0 + (_1277 * _1277);
                                        float _1286 = _1279 * _1279;
                                        float4 _1296 = float4(_1283, ((_1283 * (_1285 + _1286)) - _1281) - _1282, (1.0 - (_1281 * _1285)) - (_1282 * (1.0 + _1286)), 1.0);
                                        float2 _1298 = _1296.yz * float2(0.3333333432674407958984375);
                                        float _1300 = _1298.y;
                                        float _1301 = _1298.x;
                                        float _1302 = -_1300;
                                        float _1304 = (_1302 * _1300) + _1301;
                                        float _1305 = -_1301;
                                        float _1307 = (_1305 * _1300) + _1283;
                                        float _1310 = dot(float2(_1300, _1305), float4(_1296.x, _1298.x, _1298.y, _1296.w).xy);
                                        float _1320 = sqrt(dot(float2(4.0 * _1304, -_1307), float3(_1304, _1307, _1310).zy));
                                        float _1323 = precise::atan2(_1320, -((((-2.0) * _1300) * _1304) + _1307)) * 0.3333333432674407958984375;
                                        float _1326 = 2.0 * sqrt(-_1304);
                                        float _1328 = _1326 * cos(_1323);
                                        float _1331 = _1326 * cos(_1323 + 2.0943334102630615234375);
                                        float _1336 = (((_1328 + _1331) > (2.0 * _1300)) ? _1328 : _1331) - _1300;
                                        float _1337 = -_1283;
                                        float _1339 = 2.0 * _1301;
                                        float _1345 = precise::atan2(_1283 * _1320, -((_1337 * _1307) + (_1339 * _1310))) * 0.3333333432674407958984375;
                                        float _1348 = 2.0 * sqrt(-_1310);
                                        float _1350 = _1348 * cos(_1345);
                                        float _1353 = _1348 * cos(_1345 + 2.0943334102630615234375);
                                        float _1357 = (((_1350 + _1353) < _1339) ? _1350 : _1353) + _1301;
                                        float _1360 = ((-_1336) * _1357) - _1337;
                                        float _1368 = _1337 / _1357;
                                        float _1369 = ((_1301 * _1360) - (_1300 * (_1336 * _1337))) / ((_1302 * _1360) + (_1301 * _1357));
                                        float3 _1370 = float3(_1368, _1369, _1336);
                                        float3 _1385;
                                        if ((_1368 < _1369) && (_1368 < _1336))
                                        {
                                            _1385 = _1370.yxz;
                                        }
                                        else
                                        {
                                            float3 _1383;
                                            if ((_1336 < _1368) && (_1336 < _1369))
                                            {
                                                _1383 = _1370.xzy;
                                            }
                                            else
                                            {
                                                _1383 = _1370;
                                            }
                                            _1385 = _1383;
                                        }
                                        float _1400 = -_1385.y;
                                        float _1402 = sqrt(_1400 / _1385.z);
                                        float _1404 = sqrt(_1400 / _1385.x);
                                        float _1412 = (_1402 * _1404) * rsqrt((1.0 + (_1402 * _1402)) * (1.0 + (_1404 * _1404)));
                                        _1426 = float3(_1412 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1281 * _1277) / (_1281 - _1385.y), (_1282 * _1279) / (_1282 - _1385.y), 1.0) * transpose(float3x3(_1267, _1266, _1274))).z * 0.5) + 0.5, _1412) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1427 = _1189;
                                    _1428 = _1426;
                                }
                                else
                                {
                                    _1427 = float3(0.0);
                                    _1428 = float3(0.0);
                                }
                                _1739 = _1427;
                                _1740 = _1428;
                            }
                            _1749 = _1739;
                            _1750 = _1740 * (((PER_MATERIAL.MatSpecColor.xyz * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_644].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _259), 0.0, 1.0)) * _920.x) + ((float3(1.0) - PER_MATERIAL.MatSpecColor.xyz) * _920.y));
                            break;
                        } while(false);
                        _1751 = _1749;
                        _1752 = _1750;
                    }
                    else
                    {
                        float3 _813 = fast::normalize(_288 + _668);
                        float3 _816 = float3(_807);
                        float3 _817 = float3(fast::clamp(dot(_288, _813), 0.0, 1.0));
                        float3 _821 = _307 + (((_817 * 2.0) * _817) * _293);
                        float _822 = _821.x;
                        float3 _823 = float3(1.0) - _816;
                        float _824 = _823.x;
                        float3 _835;
                        _835.x = (_816 * ((mix(1.0, _822, (((_824 * _824) * _824) * _824) * _824) * mix(1.0, _822, _325)) * _306)).x;
                        float _837 = fast::clamp(dot(_259, _813), 0.0, 1.0);
                        float _841 = (((_837 * _334) - _837) * _837) + 1.0;
                        _1751 = _835;
                        _1752 = (mix(PER_MATERIAL.MatSpecColor.xyz, _363, float3(powr(1.0 - fast::clamp(dot(_668, _813), 0.0, 1.0), 5.0))) * ((_334 / (_841 * _841)) * (0.5 / ((_807 * _348) + (_300 * sqrt(((((-_807) * _334) + _807) * _807) + _334)))))) * _807;
                    }
                    _1758 = _620 + (_1752 * _800);
                    _1759 = _622 + (_800 * _1751.x);
                }
                else
                {
                    _1758 = _620;
                    _1759 = _622;
                }
                _621 = _1758;
                _623 = _1759;
            }
            else
            {
                _621 = _620;
                _623 = _622;
            }
            _618 = _617;
            _625 = _624;
            int _1762;
            uint _1764;
            uint _1765;
            int _1761 = _626;
            for (;;)
            {
                if (_625 < 8u)
                {
                    _1762 = int(spvFindLSB(_618 & uint((_1761 < 31) ? (~((1 << ((_1761 + 1) & 31)) - 1)) : 0)));
                    if (_1762 >= 0)
                    {
                        _627 = _1762;
                        break;
                    }
                    _1765 = _625 + 1u;
                    _1764 = Fwd_TileLightMask._m0[_1765 + _390];
                    _1761 = _1762;
                    _618 = _1764;
                    _625 = _1765;
                    continue;
                }
                else
                {
                    _627 = _1761;
                    break;
                }
            }
            _617 = _618;
            _620 = _621;
            _622 = _623;
            _624 = _625;
            _626 = _627;
            continue;
        }
        float3 _638 = ((_622 * ((PER_MATERIAL.MatDifColor.xyz * _252.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _620) + _199;
        float4 _639 = float4(_638.x, _638.y, _638.z, float4(0.0).w);
        _639.w = 1.0;
        _1784 = float4(_639.x, _639.y, _639.z, _639.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1784;
    return out;
}

