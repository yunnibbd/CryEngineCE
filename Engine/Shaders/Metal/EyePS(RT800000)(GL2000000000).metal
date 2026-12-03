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
    float4 _0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing;
    float4 IrisColor;
    float2 _0CorneaRefraction_1CorneaSmoothness_2_3;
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

constant float3 _132 = {};

struct EyePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct EyePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment EyePS_out EyePS(EyePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], depth2d<float> Fwd_ShadowPool [[texture(0)]], texture2d<float> corneaBumpTex [[texture(1)]], texture2d_array<float> sunShadowMask [[texture(2)]], texture2d<float> normalsTex [[texture(3)]], texture2d<float> Fwd_EyeOverlayTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(6)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(7)]], texture2d_array<float> Fwd_SpotTexArray [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], texture2d<float> heightTex [[texture(10)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(11)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssFwdComparison [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    EyePS_out out = {};
    float3 _144 = cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w;
    float2 _149 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
    float3x3 _151 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, _144);
    float4 _161 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float4 _167 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _171 = mix(PER_MATERIAL.MatSpecColor.w * _161.x, PER_MATERIAL._0CorneaRefraction_1CorneaSmoothness_2_3.y, _167.w);
    float3 _172 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _173 = -_172;
    float3 _174 = _173 * _151;
    uint2 _181 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float2 _187 = in.in_var_TEXCOORD0.xy * float2(float(_181.x), float(_181.y));
    float2 _188 = dfdx(_187);
    float2 _189 = dfdy(_187);
    float2 _192 = abs(_188) + abs(_189);
    float _196 = log2(precise::max(_192.x, _192.y));
    float2 _199 = float2(in.in_var_TEXCOORD0.xy);
    float2 _210 = (float2(_174.xy) * (PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.x * 10.0)) / float2(_174.z * (-8.0));
    float4 _214 = float4(_199 + _210, 0.0, _196);
    float4 _222;
    float _225;
    float _227;
    float _227_copy;
    float _231;
    _222 = _214;
    _225 = 0.875;
    _227 = heightTex.sample(ssMaterialTrilinear, _214.xy, level(_196)).x;
    _231 = heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float4 _223;
    float _226;
    float _228;
    for (int _229 = 0; _229 < 8; _222 = _223, _225 = _226, _227_copy = _227, _227 = _228, _229++, _231 = _227_copy)
    {
        if (_227 >= _225)
        {
            break;
        }
        _226 = _225 - 0.125;
        float2 _239 = _222.xy + _210;
        _223 = float4(_239.x, _239.y, _222.z, _222.w);
        _228 = heightTex.sample(ssMaterialTrilinear, _239.xy, level(_222.w)).x;
    }
    float _246 = _225 + 0.125;
    float _247 = _225 - _227;
    float _248 = _246 - _231;
    float2 _249 = _210 * 8.0;
    float4 _255 = float4(_249, _249 + _199);
    float4 _257;
    _257 = _222;
    float4 _258;
    float _261;
    float _263;
    float _265;
    float _267;
    float _269;
    float _260 = _225;
    float _262 = _246;
    float _264 = _248;
    float _266 = _247;
    float _268 = 1.0;
    int _270 = 0;
    for (; _270 < 10; _257 = _258, _260 = _261, _262 = _263, _264 = _265, _266 = _267, _268 = _269, _270++)
    {
        if (abs(_268) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _283 = ((_262 * _266) - (_260 * _264)) / (_266 - _264);
        float2 _288 = (_255.xy * (-_283)) + _255.zw;
        _258 = float4(_288.x, _288.y, _257.z, _257.w);
        _269 = _283 - heightTex.sample(ssMaterialTrilinear, _288.xy, level(_257.w)).x;
        bool _296 = _269 < 0.0;
        _261 = _296 ? _283 : _260;
        _263 = _296 ? _262 : _283;
        _265 = _296 ? _264 : _269;
        _267 = _296 ? _269 : _266;
    }
    float2 _298 = _257.xy - _199;
    float4 _302 = corneaBumpTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _303 = float3(_302.y, _302.x, _132.z);
    float2 _304 = _302.yx;
    _303.z = sqrt(fast::clamp(1.0 + dot(_304, -_304), 0.0, 1.0));
    float3 _312 = fast::normalize(_151 * _303);
    float4 _317 = diffuseTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy + _298));
    float2 _328 = in.in_var_TEXCOORD0.xy + (_298 + float2(((refract(_174, _303, 0.75) * PER_MATERIAL._0CorneaRefraction_1CorneaSmoothness_2_3.x) * _317.w).xy));
    float4 _332 = diffuseTex.sample(ssMaterialAnisoHigh, _328);
    float _333 = _332.w;
    float3 _341 = _332.xyz;
    float4 _355 = normalsTex.sample(ssMaterialAnisoHigh, _328);
    float3 _356 = float3(_355.y, _355.x, _132.z);
    float2 _357 = _355.yx;
    _356.z = sqrt(fast::clamp(1.0 + dot(_357, -_357), 0.0, 1.0));
    float3 _365 = fast::normalize(_151 * _356);
    float2 _372 = (-corneaBumpTex.sample(ssMaterialAnisoHigh, _328).yx) * 4.0;
    float3 _373 = float3(_372.x, _372.y, _132.z);
    float2 _374 = _372.xy;
    _373.z = sqrt(fast::clamp(1.0 + dot(_374, -_374), 0.0, 1.0));
    float3 _381 = fast::normalize(_373);
    float2 _391 = _149 * CBPerViewGlobal.CV_ScreenSize.xy;
    int3 _397 = int4(int(_391.x), int(_391.y), 0, 0).xyz;
    float3 _402 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - sunShadowMask.read(uint2(_397.xy), uint(_397.z), 0).x);
    float _403 = dot(CBPerViewGlobal.CV_SunLightDir.xyz, _144);
    float _409 = 1.0 + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.z;
    float _414 = 2.0 * _409;
    float3 _416 = CBPerViewGlobal.CV_SunLightDir.xyz * _151;
    float _429 = 1.0 + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.y;
    float _431 = _429 * _429;
    float _440 = exp2((10.0 * _171) + 1.0);
    float _442 = (_440 * 0.125) + 0.25;
    float2 _452 = float2(_416.xy) * PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.x;
    float2 _458 = float4(_328, 0.0, _196).xy;
    float4 _460 = heightTex.sample(ssMaterialTrilinear, _458, level(_196));
    float _461 = _460.x;
    float3 _506 = (float3(mix(fast::clamp((_403 + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.y) / _431, 0.0, 1.0), ((powr(fast::clamp((dot(_365, CBPerViewGlobal.CV_SunLightDir.xyz) + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.z) / _409, 0.0, 1.0), 2.0) * 3.0) / _414) * mix(1.0, 0.5 + (fast::clamp(powr(dot(_416, _381), 8.0), 0.0, 1.0) * 2.0), powr(fast::clamp(_403 + 0.20000000298023223876953125, 0.0, 1.0), 0.20000000298023223876953125)), _333)) * (1.0 - (fast::clamp((precise::max(precise::max(precise::max(_461, heightTex.sample(ssMaterialTrilinear, float4(_328 + (_452 * 1.0), 0.0, _196).xy, level(_196)).x), heightTex.sample(ssMaterialTrilinear, float4(_328 + (_452 * 0.66600000858306884765625), 0.0, _196).xy, level(_196)).x), heightTex.sample(ssMaterialTrilinear, float4(_328 + (_452 * 0.333000004291534423828125), 0.0, _196).xy, level(_196)).x) - _461) * PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.w, 0.0, 1.0) * _333))) * _402;
    uint2 _512 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _514 = _512.x;
    uint _525 = ((uint(_149.y * float(_512.y)) * _514) + uint(_149.x * float(_514))) * 8u;
    float _527 = 6.0 - (_171 * 6.0);
    float4 _533 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(fast::clamp(dot(_173, _312), 0.0, 1.0), _171), level(0.0));
    float3 _536 = mix(_533.xxx, _533.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float3 _540;
    float3 _543;
    _540 = ((PER_MATERIAL.MatSpecColor.xyz * (_442 * powr(fast::clamp(dot(_312, fast::normalize(_173 + CBPerViewGlobal.CV_SunLightDir.xyz)), 0.0, 1.0), _440))) * dot(CBPerViewGlobal.CV_SunLightDir.xyz, _312)) * _402;
    _543 = _506;
    float3 _541;
    float3 _544;
    float _546;
    int _548;
    uint _550;
    uint _552;
    int _555;
    float _545 = 0.0;
    int _547 = -1;
    uint _549 = Fwd_TileLightMask._m0[_525];
    uint _551 = 0u;
    for (;;)
    {
        _555 = _547;
        _550 = _549;
        _552 = _551;
        int _556;
        uint _558;
        uint _559;
        for (;;)
        {
            if (_552 < 8u)
            {
                _556 = int(spvFindLSB(_550 & uint((_555 < 31) ? (~((1 << ((_555 + 1) & 31)) - 1)) : 0)));
                if (_556 >= 0)
                {
                    _548 = _556;
                    break;
                }
                _559 = _552 + 1u;
                _558 = Fwd_TileLightMask._m0[_559 + _525];
                _555 = _556;
                _550 = _558;
                _552 = _559;
                continue;
            }
            else
            {
                _548 = _555;
                break;
            }
        }
        uint _580 = uint(_548) + (_552 * 32u);
        int _583 = int(Fwd_TiledLightsShadeInfo._m0[_580].lightType);
        if ((_548 < 0) || (_583 > 4))
        {
            break;
        }
        if (((_583 == 1) && (_545 < 1.0)) && true)
        {
            float3 _606 = Fwd_TiledLightsShadeInfo._m0[_580].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _610 = dot(Fwd_TiledLightsShadeInfo._m0[_580].projectorMatrix[0u].xyz, _606);
            float _614 = dot(Fwd_TiledLightsShadeInfo._m0[_580].projectorMatrix[1u].xyz, _606);
            float _618 = dot(Fwd_TiledLightsShadeInfo._m0[_580].projectorMatrix[2u].xyz, _606);
            float3 _619 = float3(_610, _614, _618);
            float3 _730;
            float3 _731;
            float _732;
            if (((abs(_610) < 1.0) && (abs(_614) < 1.0)) && (abs(_618) < 1.0))
            {
                float3 _630 = _619 * _619;
                float3 _631 = _630.yzx;
                float3 _632 = _630.zxy;
                float3 _645 = (_619 * sqrt((float3(1.0) - ((_631 + _632) * 0.5)) + ((_631 * _632) * 0.3333333432674407958984375))) * 1.0;
                float _651 = fast::clamp(fast::clamp(1.0 + dot(_645, -_645), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_580].attenuationParams)[1], 0.0, 1.0);
                float _667 = (1.0 - _545) * (((_651 * _651) * (3.0 - (2.0 * _651))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_580].attenuationParams)[0]);
                float _669 = float(Fwd_TiledLightsShadeInfo._m0[_580].resIndex & 65535u);
                float4 _673 = float4(_365, _669);
                float3 _683 = Fwd_TiledLightsShadeInfo._m0[_580].color.xyz * _667;
                float3 _694 = fast::normalize(reflect(_172, _312));
                float3 _700 = select((_606 + Fwd_TiledLightsShadeInfo._m0[_580].shadowMatrix[0u].xyz) / _694, (_606 + Fwd_TiledLightsShadeInfo._m0[_580].shadowMatrix[1u].xyz) / _694, _694 > float3(0.0));
                float4 _713 = float4((-_606) + (_694 * precise::min(precise::min(_700.x, _700.y), _700.z)), _669);
                float4 _717 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _713.xyz, uint(rint(_713.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_580].resIndex >> 24u) & 255u), _527)));
                _730 = _540 + ((((float3(_717.xyz) * _536).xyz * _683) * 1.0) * Fwd_TiledLightsShadeInfo._m0[_580].color.w);
                _731 = _543 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _673.xyz, uint(rint(_673.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_580].resIndex >> 16u) & 255u))).xyz).xyz * _683) * 1.0);
                _732 = _545 + _667;
            }
            else
            {
                _730 = _540;
                _731 = _543;
                _732 = _545;
            }
            _541 = _730;
            _544 = _731;
            _546 = _732;
        }
        else
        {
            _541 = _540;
            _544 = _543;
            _546 = _545;
        }
        _540 = _541;
        _543 = _544;
        _545 = _546;
        _547 = _548;
        _549 = _550;
        _551 = _552;
        continue;
    }
    float3 _736;
    float3 _738;
    _736 = _540;
    _738 = _543;
    uint _734;
    float3 _737;
    float3 _739;
    uint _741;
    int _743;
    uint _733 = _550;
    uint _740 = _552;
    int _742 = _548;
    for (;;)
    {
        if (_742 < 0)
        {
            break;
        }
        uint _765 = uint(_742) + (_740 * 32u);
        int _768 = int(Fwd_TiledLightsShadeInfo._m0[_765].lightType);
        float3 _779 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _780 = Fwd_TiledLightsShadeInfo._m0[_765].posRad.xyz - _779;
        float _783 = length(_780);
        if ((true && (_768 > 4)) && (_783 < Fwd_TiledLightsShadeInfo._m0[_765].posRad.w))
        {
            float3 _789 = fast::normalize(_780);
            float _798 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_765].posRad.w - _783) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_765].posRad.w), 0.0, 1.0);
            float _802 = 1.0 + (precise::max(_783 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_765].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_765].attenuationParams)[0]);
            float _805 = (_798 * _798) / (_802 * _802);
            float3 _806 = Fwd_TiledLightsShadeInfo._m0[_765].color.xyz * _805;
            float3 _903;
            bool _904;
            bool _905;
            if (_768 == 6)
            {
                float3 _900;
                bool _901;
                bool _902;
                if (_805 > 0.0)
                {
                    float4 _864 = float4(_779, 1.0) * Fwd_TiledLightsShadeInfo._m0[_765].projectorMatrix;
                    float _865 = _864.w;
                    float2 _868 = _864.xy / float2(_865);
                    float _870 = _868.x;
                    float _871 = _868.y;
                    bool _877 = ((_865 < 0.0) || (precise::min(_870, _871) < 0.0)) || (precise::max(_870, _871) > 1.0);
                    float3 _894;
                    if (_877)
                    {
                        _894 = _806;
                    }
                    else
                    {
                        float3 _888 = float3(_870, _871, float(Fwd_TiledLightsShadeInfo._m0[_765].resIndex & 65535u));
                        _894 = _806 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _888.xy, uint(rint(_888.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_765].resIndex >> 16u) & 255u))).xxx;
                    }
                    _900 = _894;
                    _901 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_765].shadowParams)[0] > 0.0) ? true : false;
                    _902 = _877 ? true : false;
                }
                else
                {
                    _900 = _806;
                    _901 = false;
                    _902 = false;
                }
                _903 = _900;
                _904 = _901;
                _905 = _902;
            }
            else
            {
                bool _811 = _768 == 7;
                bool _853;
                if (_811)
                {
                    float3 _814 = abs(_780);
                    float _815 = _814.x;
                    float _816 = _814.y;
                    float _818 = _814.z;
                    _853 = Fwd_TiledLightsShadeInfo._m0[_765].resIndex != uint((((int(_815 > _816) * int(_815 > _818)) * int(_780.x == _815)) + ((int(_815 <= _816) * int(_816 > _818)) * (2 + int(_780.y == _816)))) + ((int(_815 <= _818) * int(_816 <= _818)) * (4 + int(_780.z == _818))));
                }
                else
                {
                    _853 = false;
                }
                _903 = _806;
                _904 = _811 ? true : false;
                _905 = _853;
            }
            float3 _1024;
            float3 _1025;
            if (!_905)
            {
                float _930;
                if (_904)
                {
                    float4 _917 = float4(_779, 1.0) * Fwd_TiledLightsShadeInfo._m0[_765].shadowMatrix;
                    _930 = Fwd_ShadowPool.sample_compare(ssFwdComparison, (_917.xy / float2(_917.w)).xy, _917.z - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_765].shadowParams)[1], level(0.0));
                }
                else
                {
                    _930 = 1.0;
                }
                float3 _931 = _903 * _930;
                float _932 = dot(_789, _144);
                float3 _941 = _789 * _151;
                float3 _956 = float3(mix(fast::clamp((_932 + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.y) / _431, 0.0, 1.0), ((powr(fast::clamp((dot(_365, _789) + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.z) / _409, 0.0, 1.0), 2.0) * 3.0) / _414) * mix(1.0, 0.5 + (fast::clamp(powr(dot(_941, _381), 8.0), 0.0, 1.0) * 2.0), powr(fast::clamp(_932 + 0.20000000298023223876953125, 0.0, 1.0), 0.20000000298023223876953125)), _333));
                float3 _1019;
                if (_768 == 9)
                {
                    float2 _971 = float2(_941.xy) * PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.x;
                    float4 _975 = heightTex.sample(ssMaterialTrilinear, _458, level(_196));
                    float _976 = _975.x;
                    _1019 = _956 * (1.0 - (fast::clamp((precise::max(precise::max(precise::max(_976, heightTex.sample(ssMaterialTrilinear, float4(_328 + (_971 * 1.0), 0.0, _196).xy, level(_196)).x), heightTex.sample(ssMaterialTrilinear, float4(_328 + (_971 * 0.66600000858306884765625), 0.0, _196).xy, level(_196)).x), heightTex.sample(ssMaterialTrilinear, float4(_328 + (_971 * 0.333000004291534423828125), 0.0, _196).xy, level(_196)).x) - _976) * PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.w, 0.0, 1.0) * _333));
                }
                else
                {
                    _1019 = _956;
                }
                _1024 = _736 + (((PER_MATERIAL.MatSpecColor.xyz * (_442 * powr(fast::clamp(dot(_312, fast::normalize(_173 + _789)), 0.0, 1.0), _440))) * dot(_789, _312)) * _931);
                _1025 = _738 + (_1019 * _931);
            }
            else
            {
                _1024 = _736;
                _1025 = _738;
            }
            _737 = _1024;
            _739 = _1025;
        }
        else
        {
            _737 = _736;
            _739 = _738;
        }
        _734 = _733;
        _741 = _740;
        int _1028;
        uint _1030;
        uint _1031;
        int _1027 = _742;
        for (;;)
        {
            if (_741 < 8u)
            {
                _1028 = int(spvFindLSB(_734 & uint((_1027 < 31) ? (~((1 << ((_1027 + 1) & 31)) - 1)) : 0)));
                if (_1028 >= 0)
                {
                    _743 = _1028;
                    break;
                }
                _1031 = _741 + 1u;
                _1030 = Fwd_TileLightMask._m0[_1031 + _525];
                _1027 = _1028;
                _734 = _1030;
                _741 = _1031;
                continue;
            }
            else
            {
                _743 = _1027;
                break;
            }
        }
        _733 = _734;
        _736 = _737;
        _738 = _739;
        _740 = _741;
        _742 = _743;
        continue;
    }
    float4 _753 = Fwd_EyeOverlayTex.sample(ssFwdBilinearWrap, (in.in_var_TEXCOORD4.xy * (1.0 / in.in_var_TEXCOORD4.w)));
    float3 _761 = ((_738 * (float3(1.0) - (_753.xxx * float3(0.85000002384185791015625, 0.949999988079071044921875, 1.0)))) * (mix(fast::clamp(float3((PER_MATERIAL.IrisColor * 2.0).xyz) * _341, float3(0.0), float3(1.0)), _341, float3(powr(1.0 - _333, 8.0))) * PER_MATERIAL.MatDifColor.xyz)) + (_736 * _753.y);
    out.out_var_SV_Target0 = float4(_761.x, _761.y, _761.z, float4(0.0, 0.0, 0.0, 1.0).w);
    return out;
}

