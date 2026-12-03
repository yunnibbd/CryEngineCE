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

constant float3 _163 = {};
constant float3 _164 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> LTCTex_2 [[texture(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> detailTex [[texture(5)]], texture2d<float> Bump2Tex [[texture(6)]], texture2d<float> smoothnessTex [[texture(7)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(8)]], texture2d<float> BlendTex [[texture(9)]], texture2d<float> LTCTex_1 [[texture(10)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(11)]], texture2d_array<float> Fwd_SpotTexArray [[texture(12)]], texture2d<float> smoothness2Tex [[texture(13)]], texture2d<float> Fwd_RandomRotations [[texture(14)]], texture2d<float> diffuseTex [[texture(15)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(16)]], sampler SampStateTrilinearClamp [[sampler(0)]], sampler ssFwdBilinearWrap [[sampler(1)]], sampler ssMaterialTrilinear [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    IlluminationPS_out out = {};
    float4 _1864;
    do
    {
        float3 _179 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
        bool _181 = dot(_179, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0;
        float3 _205;
        if (_181)
        {
            float4 _190 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
            float3 _191 = _190.xyz;
            _205 = _179 * precise::max((_191 * powr(precise::max(dot(_191, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _190.w, float3(0.0)).xyz;
        }
        else
        {
            _205 = _179;
        }
        if (_181 && (PER_MATERIAL.MatDifColor.w == 1.0))
        {
            _1864 = float4(_205.x, _205.y, _205.z, float4(0.0).w);
            break;
        }
        float4 _224 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float3 _225 = float3(_224.y, _224.x, _163.z);
        float2 _226 = _224.yx;
        _225.z = sqrt(fast::clamp(1.0 + dot(_226, -_226), 0.0, 1.0));
        float4 _239 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
        float4 _247 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
        float4 _264 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
        float _270 = fast::clamp(powr((in.in_var_COLOR0.w * _264.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
        float2 _274 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float4 _277 = Diffuse2Tex.sample(ssMaterialAnisoHigh, _274);
        float3 _282 = float3(_270);
        float3 _283 = mix(PER_MATERIAL.MatDifColor.xyz * _247.xyz, float3(_277.xyz), _282);
        float4 _287 = smoothness2Tex.sample(ssMaterialTrilinear, _274);
        float _289 = mix(PER_MATERIAL.MatSpecColor.w * _239.x, _287.x, _270);
        float3 _293 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _282);
        float4 _297 = Bump2Tex.sample(ssMaterialAnisoHigh, _274);
        float3 _298 = float3(_297.y, _297.x, _163.z);
        float2 _299 = _297.yx;
        _298.z = sqrt(fast::clamp(1.0 + dot(_299, -_299), 0.0, 1.0));
        float3 _306 = mix(_225, _298, _282);
        float4 _321 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
        float4 _326 = ((_321.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
        float2 _329 = _306.xy + _326.xy;
        float _333 = _289 + (_289 * _326.w);
        float3 _339 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_329.x, _329.y, _306.z));
        float2 _344 = in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w);
        float2 _349 = _344 * CBPerViewGlobal.CV_ScreenSize.xy;
        int _352 = int(_349.x);
        int _353 = int(_349.y);
        int3 _355 = int4(_352, _353, 0, 0).xyz;
        float3 _366 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_355.xy), uint(_355.z), 0).x);
        float3 _368 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
        float _370 = fast::clamp(dot(_339, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _372 = 1.0 - precise::min(_333, 1.0);
        float _373 = _372 * _372;
        float3 _375 = fast::normalize(_368 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _379 = abs(dot(_339, _368));
        float _380 = _379 + 9.9999997473787516355514526367188e-06;
        float3 _381 = float3(_370);
        float3 _383 = float3(fast::clamp(dot(_368, _375), 0.0, 1.0));
        float _386 = mix(1.0, 0.662251651287078857421875, _373);
        float3 _387 = float3(0.5 * _373);
        float3 _391 = _387 + (((_383 * 2.0) * _383) * _373);
        float _392 = _391.x;
        float3 _393 = float3(1.0) - _381;
        float _394 = _393.x;
        float3 _400 = float3(1.0) - precise::max(float3(_380), float3(0.100000001490116119384765625));
        float _401 = _400.x;
        float _405 = (((_401 * _401) * _401) * _401) * _401;
        float _411 = 1.0 - _333;
        float _412 = _411 * _411;
        float _413 = precise::max(_412, 0.001000000047497451305389404296875);
        float _414 = _413 * _413;
        float _416 = fast::clamp(dot(_339, _375), 0.0, 1.0);
        float _420 = (((_416 * _414) - _416) * _416) + 1.0;
        float _428 = sqrt((((((-9.9999997473787516355514526367188e-06) - _379) * _414) + _380) * _380) + _414);
        float3 _443 = float3(fast::clamp(dot(_293, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _457 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _459 = _457.x;
        uint _470 = ((uint(_344.y * float(_457.y)) * _459) + uint(_344.x * float(_459))) * 8u;
        float3 _471 = fast::normalize(in.in_var_TEXCOORD3.xyz);
        float3 _472 = -_471;
        float _474 = 6.0 - (_333 * 6.0);
        float _476 = fast::clamp(dot(_472, _339), 0.0, 1.0);
        float4 _480 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_476, _333), level(0.0));
        float3 _483 = mix(_480.xxx, _480.yyy, _293);
        float4 _486 = Fwd_RandomRotations.read(uint2(uint2(_349)), 0u);
        float _487 = _486.w;
        float _489 = fast::clamp(1.0 - _487, 0.0, 1.0);
        float _492 = fast::clamp(1.0 - (_487 * 1.5), 0.0, 1.0);
        float _493 = _489 * _489;
        float _495 = precise::max(_492 * _492, 0.300000011920928955078125);
        float _500 = fast::clamp((powr(_476 + _495, _333) - 1.0) + _495, 0.0, 1.0);
        float3 _504;
        float3 _507;
        _504 = ((mix(_293, _443, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _375), 0.0, 1.0), 5.0))) * ((_414 / (_420 * _420)) * (0.5 / ((_370 * _428) + (_380 * sqrt(((((-_370) * _414) + _370) * _370) + _414)))))) * _370) * _366;
        _507 = _366 * (_381 * ((mix(1.0, _392, (((_394 * _394) * _394) * _394) * _394) * mix(1.0, _392, _405)) * _386)).x;
        float3 _505;
        float3 _508;
        float _510;
        int _512;
        uint _514;
        uint _516;
        int _519;
        float _509 = 0.0;
        int _511 = -1;
        uint _513 = Fwd_TileLightMask._m0[_470];
        uint _515 = 0u;
        for (;;)
        {
            _519 = _511;
            _514 = _513;
            _516 = _515;
            int _520;
            uint _522;
            uint _523;
            for (;;)
            {
                if (_516 < 8u)
                {
                    _520 = int(spvFindLSB(_514 & uint((_519 < 31) ? (~((1 << ((_519 + 1) & 31)) - 1)) : 0)));
                    if (_520 >= 0)
                    {
                        _512 = _520;
                        break;
                    }
                    _523 = _516 + 1u;
                    _522 = Fwd_TileLightMask._m0[_523 + _470];
                    _519 = _520;
                    _514 = _522;
                    _516 = _523;
                    continue;
                }
                else
                {
                    _512 = _519;
                    break;
                }
            }
            uint _544 = uint(_512) + (_516 * 32u);
            int _547 = int(Fwd_TiledLightsShadeInfo._m0[_544].lightType);
            if ((_512 < 0) || (_547 > 4))
            {
                break;
            }
            if (((_547 == 1) && (_509 < 1.0)) && true)
            {
                float3 _570 = Fwd_TiledLightsShadeInfo._m0[_544].posRad.xyz - (in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _574 = dot(Fwd_TiledLightsShadeInfo._m0[_544].projectorMatrix[0u].xyz, _570);
                float _578 = dot(Fwd_TiledLightsShadeInfo._m0[_544].projectorMatrix[1u].xyz, _570);
                float _582 = dot(Fwd_TiledLightsShadeInfo._m0[_544].projectorMatrix[2u].xyz, _570);
                float3 _583 = float3(_574, _578, _582);
                float3 _694;
                float3 _695;
                float _696;
                if (((abs(_574) < 1.0) && (abs(_578) < 1.0)) && (abs(_582) < 1.0))
                {
                    float3 _594 = _583 * _583;
                    float3 _595 = _594.yzx;
                    float3 _596 = _594.zxy;
                    float3 _609 = (_583 * sqrt((float3(1.0) - ((_595 + _596) * 0.5)) + ((_595 * _596) * 0.3333333432674407958984375))) * 1.0;
                    float _615 = fast::clamp(fast::clamp(1.0 + dot(_609, -_609), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_544].attenuationParams)[1], 0.0, 1.0);
                    float _631 = (1.0 - _509) * (((_615 * _615) * (3.0 - (2.0 * _615))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_544].attenuationParams)[0]);
                    float _633 = float(Fwd_TiledLightsShadeInfo._m0[_544].resIndex & 65535u);
                    float4 _637 = float4(_339, _633);
                    float3 _647 = Fwd_TiledLightsShadeInfo._m0[_544].color.xyz * _631;
                    float3 _658 = fast::normalize(reflect(_471, _339));
                    float3 _664 = select((_570 + Fwd_TiledLightsShadeInfo._m0[_544].shadowMatrix[0u].xyz) / _658, (_570 + Fwd_TiledLightsShadeInfo._m0[_544].shadowMatrix[1u].xyz) / _658, _658 > float3(0.0));
                    float4 _677 = float4((-_570) + (_658 * precise::min(precise::min(_664.x, _664.y), _664.z)), _633);
                    float4 _681 = Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _677.xyz, uint(rint(_677.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_544].resIndex >> 24u) & 255u), _474)));
                    _694 = _504 + ((((float3(_681.xyz) * _483).xyz * _647) * _500) * Fwd_TiledLightsShadeInfo._m0[_544].color.w);
                    _695 = _507 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _637.xyz, uint(rint(_637.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_544].resIndex >> 16u) & 255u))).xyz).xyz * _647) * _493);
                    _696 = _509 + _631;
                }
                else
                {
                    _694 = _504;
                    _695 = _507;
                    _696 = _509;
                }
                _505 = _694;
                _508 = _695;
                _510 = _696;
            }
            else
            {
                _505 = _504;
                _508 = _507;
                _510 = _509;
            }
            _504 = _505;
            _507 = _508;
            _509 = _510;
            _511 = _512;
            _513 = _514;
            _515 = _516;
            continue;
        }
        float3 _700;
        float3 _702;
        _700 = _504;
        _702 = _507;
        uint _698;
        float3 _701;
        float3 _703;
        uint _705;
        int _707;
        uint _697 = _514;
        uint _704 = _516;
        int _706 = _512;
        for (;;)
        {
            if (_706 < 0)
            {
                break;
            }
            uint _724 = uint(_706) + (_704 * 32u);
            int _727 = int(Fwd_TiledLightsShadeInfo._m0[_724].lightType);
            float3 _738 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _739 = Fwd_TiledLightsShadeInfo._m0[_724].posRad.xyz - _738;
            float _742 = length(_739);
            if ((true && (_727 > 4)) && (_742 < Fwd_TiledLightsShadeInfo._m0[_724].posRad.w))
            {
                float3 _748 = fast::normalize(_739);
                float _757 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_724].posRad.w - _742) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_724].posRad.w), 0.0, 1.0);
                float _761 = 1.0 + (precise::max(_742 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_724].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_724].attenuationParams)[0]);
                float _764 = (_757 * _757) / (_761 * _761);
                float3 _765 = Fwd_TiledLightsShadeInfo._m0[_724].color.xyz * _764;
                float3 _862;
                bool _863;
                bool _864;
                if (_727 == 6)
                {
                    float3 _859;
                    bool _860;
                    bool _861;
                    if (_764 > 0.0)
                    {
                        float4 _823 = float4(_738, 1.0) * Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix;
                        float _824 = _823.w;
                        float2 _827 = _823.xy / float2(_824);
                        float _829 = _827.x;
                        float _830 = _827.y;
                        bool _836 = ((_824 < 0.0) || (precise::min(_829, _830) < 0.0)) || (precise::max(_829, _830) > 1.0);
                        float3 _853;
                        if (_836)
                        {
                            _853 = _765;
                        }
                        else
                        {
                            float3 _847 = float3(_829, _830, float(Fwd_TiledLightsShadeInfo._m0[_724].resIndex & 65535u));
                            _853 = _765 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _847.xy, uint(rint(_847.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_724].resIndex >> 16u) & 255u))).xxx;
                        }
                        _859 = _853;
                        _860 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_724].shadowParams)[0] > 0.0) ? true : false;
                        _861 = _836 ? true : false;
                    }
                    else
                    {
                        _859 = _765;
                        _860 = false;
                        _861 = false;
                    }
                    _862 = _859;
                    _863 = _860;
                    _864 = _861;
                }
                else
                {
                    bool _770 = _727 == 7;
                    bool _812;
                    if (_770)
                    {
                        float3 _773 = abs(_739);
                        float _774 = _773.x;
                        float _775 = _773.y;
                        float _777 = _773.z;
                        _812 = Fwd_TiledLightsShadeInfo._m0[_724].resIndex != uint((((int(_774 > _775) * int(_774 > _777)) * int(_739.x == _774)) + ((int(_774 <= _775) * int(_775 > _777)) * (2 + int(_739.y == _775)))) + ((int(_774 <= _777) * int(_775 <= _777)) * (4 + int(_739.z == _777))));
                    }
                    else
                    {
                        _812 = false;
                    }
                    _862 = _765;
                    _863 = _770 ? true : false;
                    _864 = _812;
                }
                float3 _1838;
                float3 _1839;
                if (!_864)
                {
                    float _879;
                    if (_863)
                    {
                        uint3 _874 = uint3(int3(_352, _353, int(Fwd_TiledLightsShadeInfo._m0[_724].shadowMaskIndex)));
                        _879 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_874.xy), uint(_874.z), 0u)).x;
                    }
                    else
                    {
                        _879 = 1.0;
                    }
                    float3 _880 = _862 * _879;
                    float _887 = fast::clamp(dot(_339, _748), 0.0, 1.0);
                    float3 _1831;
                    float3 _1832;
                    if (_727 == 8)
                    {
                        float _943 = float(Fwd_TiledLightsShadeInfo._m0[_724].resIndex & 65535u);
                        float3 _1829;
                        float3 _1830;
                        do
                        {
                            float3 _950 = float3(Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[0].x, Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[0].y, Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[0].z);
                            float3 _954 = float3(Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[1].x, Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[1].y, Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[1].z);
                            float3 _958 = float3(Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[2].x, Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[2].y, Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[2].z);
                            float3 _962 = float3(Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[3].x, Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[3].y, Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[3].z);
                            uint _964 = uint(Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[0].w);
                            bool _966 = Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[1].w != 0.0;
                            bool _968 = Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[2].w != 0.0;
                            float3 _978 = _950 - in.in_var_TEXCOORD3.xyz;
                            bool _980 = dot(_978, cross(_954 - _950, _962 - _950)) < 0.0;
                            bool _981 = !_966;
                            if (_980 && _981)
                            {
                                _1829 = float3(0.0);
                                _1830 = float3(0.0);
                                break;
                            }
                            float _987 = fast::clamp(dot(_339, _472), 0.0, 1.0);
                            float2 _992 = (float2(precise::max(_412, 0.0199999995529651641845703125), sqrt(1.0 - _987)) * 0.984375) + float2(0.0078125);
                            float4 _996 = LTCTex_1.sample(SampStateTrilinearClamp, _992, level(0.0));
                            float4 _1000 = LTCTex_2.sample(SampStateTrilinearClamp, _992, level(0.0));
                            float3x3 _1007 = float3x3(float3(_996.x, 0.0, _996.z), float3(0.0, 1.0, 0.0), float3(_996.y, 0.0, _996.w));
                            float3 _1010 = fast::normalize(_472 - (_339 * _987));
                            float3 _1011 = cross(_339, _1010);
                            float3 _1819;
                            float3 _1820;
                            if (_964 == 1u)
                            {
                                float3x3 _1509 = float3x3(_1010, _1011, _339);
                                float3x3 _1510 = _1509 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                float3 _1511 = _978 * _1510;
                                float3 _1512 = _954 - in.in_var_TEXCOORD3.xyz;
                                float3 _1513 = _1512 * _1510;
                                float3 _1514 = _958 - in.in_var_TEXCOORD3.xyz;
                                float3 _1516 = _962 - in.in_var_TEXCOORD3.xyz;
                                float3 _1517 = _1516 * _1510;
                                float3 _1560;
                                if (_968)
                                {
                                    float3 _1520 = _1513 - _1511;
                                    float3 _1521 = _1517 - _1511;
                                    float3 _1522 = cross(_1520, _1521);
                                    float _1523 = dot(_1522, _1522);
                                    float _1524 = dot(_1522, _1511);
                                    float3 _1528 = ((_1522 * _1524) / float3(_1523)) - _1511;
                                    float _1529 = dot(_1520, _1521);
                                    float _1531 = 1.0 / dot(_1520, _1520);
                                    float3 _1534 = _1521 - ((_1520 * _1529) * _1531);
                                    float _1537 = dot(_1534, _1528) / dot(_1534, _1534);
                                    float3 _1552 = float3(float2(0.125) + (float2((dot(_1520, _1528) * _1531) - ((_1529 * _1531) * _1537), _1537) * 0.75), _943);
                                    _1560 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1552.xy, uint(rint(_1552.z)), level(log(2048.0 * (abs(_1524) / powr(_1523, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1560 = float3(1.0);
                                }
                                float3 _1561 = fast::normalize(_1511);
                                float3 _1562 = fast::normalize(_1513);
                                float3 _1563 = fast::normalize(_1514 * _1510);
                                float3 _1564 = fast::normalize(_1517);
                                float _1565 = dot(_1561, _1562);
                                float _1566 = abs(_1565);
                                float _1574 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1566)) * _1566)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1566) * _1566));
                                float _1585 = dot(_1562, _1563);
                                float _1586 = abs(_1585);
                                float _1594 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1586)) * _1586)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1586) * _1586));
                                float _1606 = dot(_1563, _1564);
                                float _1607 = abs(_1606);
                                float _1615 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1607)) * _1607)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1607) * _1607));
                                float _1627 = dot(_1564, _1561);
                                float _1628 = abs(_1627);
                                float _1636 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1628)) * _1628)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1628) * _1628));
                                float3 _1647 = (((cross(_1561, _1562) * ((_1565 > 0.0) ? _1574 : ((0.5 * rsqrt(precise::max(1.0 - (_1565 * _1565), 1.0000000116860974230803549289703e-07))) - _1574))) + (cross(_1562, _1563) * ((_1585 > 0.0) ? _1594 : ((0.5 * rsqrt(precise::max(1.0 - (_1585 * _1585), 1.0000000116860974230803549289703e-07))) - _1594)))) + (cross(_1563, _1564) * ((_1606 > 0.0) ? _1615 : ((0.5 * rsqrt(precise::max(1.0 - (_1606 * _1606), 1.0000000116860974230803549289703e-07))) - _1615)))) + (cross(_1564, _1561) * ((_1627 > 0.0) ? _1636 : ((0.5 * rsqrt(precise::max(1.0 - (_1627 * _1627), 1.0000000116860974230803549289703e-07))) - _1636)));
                                float _1648 = length(_1647);
                                float _1649 = _1647.z;
                                float3x3 _1666 = _1509 * _1007;
                                float3 _1667 = _978 * _1666;
                                float3 _1668 = _1512 * _1666;
                                float3 _1670 = _1516 * _1666;
                                float3 _1713;
                                if (_968)
                                {
                                    float3 _1673 = _1668 - _1667;
                                    float3 _1674 = _1670 - _1667;
                                    float3 _1675 = cross(_1673, _1674);
                                    float _1676 = dot(_1675, _1675);
                                    float _1677 = dot(_1675, _1667);
                                    float3 _1681 = ((_1675 * _1677) / float3(_1676)) - _1667;
                                    float _1682 = dot(_1673, _1674);
                                    float _1684 = 1.0 / dot(_1673, _1673);
                                    float3 _1687 = _1674 - ((_1673 * _1682) * _1684);
                                    float _1690 = dot(_1687, _1681) / dot(_1687, _1687);
                                    float3 _1705 = float3(float2(0.125) + (float2((dot(_1673, _1681) * _1684) - ((_1682 * _1684) * _1690), _1690) * 0.75), _943);
                                    _1713 = float3(Fwd_SpotTexArray.sample(SampStateTrilinearClamp, _1705.xy, uint(rint(_1705.z)), level(log(2048.0 * (abs(_1677) / powr(_1676, 0.75))) * 0.91023921966552734375)).x);
                                }
                                else
                                {
                                    _1713 = float3(1.0);
                                }
                                float3 _1714 = fast::normalize(_1667);
                                float3 _1715 = fast::normalize(_1668);
                                float3 _1716 = fast::normalize(_1514 * _1666);
                                float3 _1717 = fast::normalize(_1670);
                                float _1718 = dot(_1714, _1715);
                                float _1719 = abs(_1718);
                                float _1727 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1719)) * _1719)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1719) * _1719));
                                float _1738 = dot(_1715, _1716);
                                float _1739 = abs(_1738);
                                float _1747 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1739)) * _1739)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1739) * _1739));
                                float _1759 = dot(_1716, _1717);
                                float _1760 = abs(_1759);
                                float _1768 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1760)) * _1760)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1760) * _1760));
                                float _1780 = dot(_1717, _1714);
                                float _1781 = abs(_1780);
                                float _1789 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1781)) * _1781)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1781) * _1781));
                                float3 _1800 = (((cross(_1714, _1715) * ((_1718 > 0.0) ? _1727 : ((0.5 * rsqrt(precise::max(1.0 - (_1718 * _1718), 1.0000000116860974230803549289703e-07))) - _1727))) + (cross(_1715, _1716) * ((_1738 > 0.0) ? _1747 : ((0.5 * rsqrt(precise::max(1.0 - (_1738 * _1738), 1.0000000116860974230803549289703e-07))) - _1747)))) + (cross(_1716, _1717) * ((_1759 > 0.0) ? _1768 : ((0.5 * rsqrt(precise::max(1.0 - (_1759 * _1759), 1.0000000116860974230803549289703e-07))) - _1768)))) + (cross(_1717, _1714) * ((_1780 > 0.0) ? _1789 : ((0.5 * rsqrt(precise::max(1.0 - (_1780 * _1780), 1.0000000116860974230803549289703e-07))) - _1789)));
                                float _1801 = length(_1800);
                                float _1802 = _1800.z;
                                _1819 = float3(_1648 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_980 ? (-_1649) : _1649) / _1648) * 0.5) + 0.5, _1648) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1560;
                                _1820 = float3(_1801 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_980 ? (-_1802) : _1802) / _1801) * 0.5) + 0.5, _1801) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1713;
                            }
                            else
                            {
                                float3 _1507;
                                float3 _1508;
                                if (_964 == 2u)
                                {
                                    float3 _1030;
                                    float3 _1032;
                                    float3 _1034;
                                    float3 _1269;
                                    do
                                    {
                                        float3x3 _1023 = float3x3(_1010, _1011, _339);
                                        float3 _1024 = _978 * _1023;
                                        float3 _1026 = (_954 - in.in_var_TEXCOORD3.xyz) * _1023;
                                        float3 _1028 = (_958 - in.in_var_TEXCOORD3.xyz) * _1023;
                                        _1030 = (_1024 + _1028) * 0.5;
                                        _1032 = (_1026 - _1028) * 0.5;
                                        _1034 = (_1026 - _1024) * 0.5;
                                        float3 _1035 = _1030 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1036 = _1032 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1037 = _1034 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1039 = dot(cross(_1036, _1037), _1035);
                                        bool _1040 = _1039 < 9.9999999747524270787835121154785e-07;
                                        if (_981 && _1040)
                                        {
                                            _1269 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_966 && _1040) && (_1039 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1269 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1050 = dot(_1036, _1036);
                                        float _1051 = dot(_1037, _1037);
                                        float _1052 = dot(_1036, _1037);
                                        float _1054 = _1050 * _1051;
                                        float _1107;
                                        float _1108;
                                        float3 _1109;
                                        float3 _1110;
                                        if ((abs(_1052) / sqrt(_1054)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1067 = _1050 + _1051;
                                            float _1072 = 2.0 * sqrt(((-_1052) * _1052) + _1054);
                                            float _1075 = 0.5 * sqrt(_1067 - _1072);
                                            float _1078 = 0.5 * sqrt(_1067 + _1072);
                                            float _1079 = _1075 + _1078;
                                            float _1080 = _1075 - _1078;
                                            float _1081 = _1079 * _1079;
                                            float _1082 = _1080 * _1080;
                                            float3 _1101;
                                            float3 _1102;
                                            if (_1050 > _1051)
                                            {
                                                float3 _1094 = _1036 * _1052;
                                                _1101 = _1094 + (_1037 * (_1082 - _1050));
                                                _1102 = _1094 + (_1037 * (_1081 - _1050));
                                            }
                                            else
                                            {
                                                float3 _1087 = _1037 * _1052;
                                                _1101 = _1087 + (_1036 * (_1082 - _1051));
                                                _1102 = _1087 + (_1036 * (_1081 - _1051));
                                            }
                                            _1107 = 1.0 / _1082;
                                            _1108 = 1.0 / _1081;
                                            _1109 = fast::normalize(_1101);
                                            _1110 = fast::normalize(_1102);
                                        }
                                        else
                                        {
                                            float _1061 = 1.0 / _1050;
                                            float _1062 = 1.0 / _1051;
                                            _1107 = _1062;
                                            _1108 = _1061;
                                            _1109 = _1037 * sqrt(_1062);
                                            _1110 = _1036 * sqrt(_1061);
                                        }
                                        float3 _1111 = cross(_1110, _1109);
                                        float3 _1117;
                                        if (dot(_1035, _1111) < 0.0)
                                        {
                                            _1117 = _1111 * (-1.0);
                                        }
                                        else
                                        {
                                            _1117 = _1111;
                                        }
                                        float _1118 = dot(_1117, _1035);
                                        float _1120 = dot(_1110, _1035) / _1118;
                                        float _1122 = dot(_1109, _1035) / _1118;
                                        float _1123 = _1118 * _1118;
                                        float _1124 = _1108 * _1123;
                                        float _1125 = _1107 * _1123;
                                        float _1126 = _1124 * _1125;
                                        float _1128 = 1.0 + (_1120 * _1120);
                                        float _1129 = _1122 * _1122;
                                        float4 _1139 = float4(_1126, ((_1126 * (_1128 + _1129)) - _1124) - _1125, (1.0 - (_1124 * _1128)) - (_1125 * (1.0 + _1129)), 1.0);
                                        float2 _1141 = _1139.yz * float2(0.3333333432674407958984375);
                                        float _1143 = _1141.y;
                                        float _1144 = _1141.x;
                                        float _1145 = -_1143;
                                        float _1147 = (_1145 * _1143) + _1144;
                                        float _1148 = -_1144;
                                        float _1150 = (_1148 * _1143) + _1126;
                                        float _1153 = dot(float2(_1143, _1148), float4(_1139.x, _1141.x, _1141.y, _1139.w).xy);
                                        float _1163 = sqrt(dot(float2(4.0 * _1147, -_1150), float3(_1147, _1150, _1153).zy));
                                        float _1166 = precise::atan2(_1163, -((((-2.0) * _1143) * _1147) + _1150)) * 0.3333333432674407958984375;
                                        float _1169 = 2.0 * sqrt(-_1147);
                                        float _1171 = _1169 * cos(_1166);
                                        float _1174 = _1169 * cos(_1166 + 2.0943334102630615234375);
                                        float _1179 = (((_1171 + _1174) > (2.0 * _1143)) ? _1171 : _1174) - _1143;
                                        float _1180 = -_1126;
                                        float _1182 = 2.0 * _1144;
                                        float _1188 = precise::atan2(_1126 * _1163, -((_1180 * _1150) + (_1182 * _1153))) * 0.3333333432674407958984375;
                                        float _1191 = 2.0 * sqrt(-_1153);
                                        float _1193 = _1191 * cos(_1188);
                                        float _1196 = _1191 * cos(_1188 + 2.0943334102630615234375);
                                        float _1200 = (((_1193 + _1196) < _1182) ? _1193 : _1196) + _1144;
                                        float _1203 = ((-_1179) * _1200) - _1180;
                                        float _1211 = _1180 / _1200;
                                        float _1212 = ((_1144 * _1203) - (_1143 * (_1179 * _1180))) / ((_1145 * _1203) + (_1144 * _1200));
                                        float3 _1213 = float3(_1211, _1212, _1179);
                                        float3 _1228;
                                        if ((_1211 < _1212) && (_1211 < _1179))
                                        {
                                            _1228 = _1213.yxz;
                                        }
                                        else
                                        {
                                            float3 _1226;
                                            if ((_1179 < _1211) && (_1179 < _1212))
                                            {
                                                _1226 = _1213.xzy;
                                            }
                                            else
                                            {
                                                _1226 = _1213;
                                            }
                                            _1228 = _1226;
                                        }
                                        float _1243 = -_1228.y;
                                        float _1245 = sqrt(_1243 / _1228.z);
                                        float _1247 = sqrt(_1243 / _1228.x);
                                        float _1255 = (_1245 * _1247) * rsqrt((1.0 + (_1245 * _1245)) * (1.0 + (_1247 * _1247)));
                                        _1269 = float3(_1255 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1124 * _1120) / (_1124 - _1228.y), (_1125 * _1122) / (_1125 - _1228.y), 1.0) * transpose(float3x3(_1110, _1109, _1117))).z * 0.5) + 0.5, _1255) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    float3 _1506;
                                    do
                                    {
                                        float3 _1272 = _1030 * _1007;
                                        float3 _1273 = _1032 * _1007;
                                        float3 _1274 = _1034 * _1007;
                                        float _1276 = dot(cross(_1273, _1274), _1272);
                                        bool _1277 = _1276 < 9.9999999747524270787835121154785e-07;
                                        if (_981 && _1277)
                                        {
                                            _1506 = float3(0.0);
                                            break;
                                        }
                                        else
                                        {
                                            if ((_966 && _1277) && (_1276 > (-9.9999999747524270787835121154785e-07)))
                                            {
                                                _1506 = float3(0.0);
                                                break;
                                            }
                                        }
                                        float _1287 = dot(_1273, _1273);
                                        float _1288 = dot(_1274, _1274);
                                        float _1289 = dot(_1273, _1274);
                                        float _1291 = _1287 * _1288;
                                        float _1344;
                                        float _1345;
                                        float3 _1346;
                                        float3 _1347;
                                        if ((abs(_1289) / sqrt(_1291)) > 0.001000000047497451305389404296875)
                                        {
                                            float _1304 = _1287 + _1288;
                                            float _1309 = 2.0 * sqrt(((-_1289) * _1289) + _1291);
                                            float _1312 = 0.5 * sqrt(_1304 - _1309);
                                            float _1315 = 0.5 * sqrt(_1304 + _1309);
                                            float _1316 = _1312 + _1315;
                                            float _1317 = _1312 - _1315;
                                            float _1318 = _1316 * _1316;
                                            float _1319 = _1317 * _1317;
                                            float3 _1338;
                                            float3 _1339;
                                            if (_1287 > _1288)
                                            {
                                                float3 _1331 = _1273 * _1289;
                                                _1338 = _1331 + (_1274 * (_1319 - _1287));
                                                _1339 = _1331 + (_1274 * (_1318 - _1287));
                                            }
                                            else
                                            {
                                                float3 _1324 = _1274 * _1289;
                                                _1338 = _1324 + (_1273 * (_1319 - _1288));
                                                _1339 = _1324 + (_1273 * (_1318 - _1288));
                                            }
                                            _1344 = 1.0 / _1319;
                                            _1345 = 1.0 / _1318;
                                            _1346 = fast::normalize(_1338);
                                            _1347 = fast::normalize(_1339);
                                        }
                                        else
                                        {
                                            float _1298 = 1.0 / _1287;
                                            float _1299 = 1.0 / _1288;
                                            _1344 = _1299;
                                            _1345 = _1298;
                                            _1346 = _1274 * sqrt(_1299);
                                            _1347 = _1273 * sqrt(_1298);
                                        }
                                        float3 _1348 = cross(_1347, _1346);
                                        float3 _1354;
                                        if (dot(_1272, _1348) < 0.0)
                                        {
                                            _1354 = _1348 * (-1.0);
                                        }
                                        else
                                        {
                                            _1354 = _1348;
                                        }
                                        float _1355 = dot(_1354, _1272);
                                        float _1357 = dot(_1347, _1272) / _1355;
                                        float _1359 = dot(_1346, _1272) / _1355;
                                        float _1360 = _1355 * _1355;
                                        float _1361 = _1345 * _1360;
                                        float _1362 = _1344 * _1360;
                                        float _1363 = _1361 * _1362;
                                        float _1365 = 1.0 + (_1357 * _1357);
                                        float _1366 = _1359 * _1359;
                                        float4 _1376 = float4(_1363, ((_1363 * (_1365 + _1366)) - _1361) - _1362, (1.0 - (_1361 * _1365)) - (_1362 * (1.0 + _1366)), 1.0);
                                        float2 _1378 = _1376.yz * float2(0.3333333432674407958984375);
                                        float _1380 = _1378.y;
                                        float _1381 = _1378.x;
                                        float _1382 = -_1380;
                                        float _1384 = (_1382 * _1380) + _1381;
                                        float _1385 = -_1381;
                                        float _1387 = (_1385 * _1380) + _1363;
                                        float _1390 = dot(float2(_1380, _1385), float4(_1376.x, _1378.x, _1378.y, _1376.w).xy);
                                        float _1400 = sqrt(dot(float2(4.0 * _1384, -_1387), float3(_1384, _1387, _1390).zy));
                                        float _1403 = precise::atan2(_1400, -((((-2.0) * _1380) * _1384) + _1387)) * 0.3333333432674407958984375;
                                        float _1406 = 2.0 * sqrt(-_1384);
                                        float _1408 = _1406 * cos(_1403);
                                        float _1411 = _1406 * cos(_1403 + 2.0943334102630615234375);
                                        float _1416 = (((_1408 + _1411) > (2.0 * _1380)) ? _1408 : _1411) - _1380;
                                        float _1417 = -_1363;
                                        float _1419 = 2.0 * _1381;
                                        float _1425 = precise::atan2(_1363 * _1400, -((_1417 * _1387) + (_1419 * _1390))) * 0.3333333432674407958984375;
                                        float _1428 = 2.0 * sqrt(-_1390);
                                        float _1430 = _1428 * cos(_1425);
                                        float _1433 = _1428 * cos(_1425 + 2.0943334102630615234375);
                                        float _1437 = (((_1430 + _1433) < _1419) ? _1430 : _1433) + _1381;
                                        float _1440 = ((-_1416) * _1437) - _1417;
                                        float _1448 = _1417 / _1437;
                                        float _1449 = ((_1381 * _1440) - (_1380 * (_1416 * _1417))) / ((_1382 * _1440) + (_1381 * _1437));
                                        float3 _1450 = float3(_1448, _1449, _1416);
                                        float3 _1465;
                                        if ((_1448 < _1449) && (_1448 < _1416))
                                        {
                                            _1465 = _1450.yxz;
                                        }
                                        else
                                        {
                                            float3 _1463;
                                            if ((_1416 < _1448) && (_1416 < _1449))
                                            {
                                                _1463 = _1450.xzy;
                                            }
                                            else
                                            {
                                                _1463 = _1450;
                                            }
                                            _1465 = _1463;
                                        }
                                        float _1480 = -_1465.y;
                                        float _1482 = sqrt(_1480 / _1465.z);
                                        float _1484 = sqrt(_1480 / _1465.x);
                                        float _1492 = (_1482 * _1484) * rsqrt((1.0 + (_1482 * _1482)) * (1.0 + (_1484 * _1484)));
                                        _1506 = float3(_1492 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1361 * _1357) / (_1361 - _1465.y), (_1362 * _1359) / (_1362 - _1465.y), 1.0) * transpose(float3x3(_1347, _1346, _1354))).z * 0.5) + 0.5, _1492) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        break;
                                    } while(false);
                                    _1507 = _1269;
                                    _1508 = _1506;
                                }
                                else
                                {
                                    _1507 = float3(0.0);
                                    _1508 = float3(0.0);
                                }
                                _1819 = _1507;
                                _1820 = _1508;
                            }
                            _1829 = _1819;
                            _1830 = _1820 * (((_293 * fast::clamp(dot(float3((Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[0].x + Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[1].x) * 0.5, Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[0].y, (Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[0].z + Fwd_TiledLightsShadeInfo._m0[_724].projectorMatrix[2].z) * 0.5) - in.in_var_TEXCOORD3.xyz, _339), 0.0, 1.0)) * _1000.x) + ((float3(1.0) - _293) * _1000.y));
                            break;
                        } while(false);
                        _1831 = _1829;
                        _1832 = _1830;
                    }
                    else
                    {
                        float3 _893 = fast::normalize(_368 + _748);
                        float3 _896 = float3(_887);
                        float3 _897 = float3(fast::clamp(dot(_368, _893), 0.0, 1.0));
                        float3 _901 = _387 + (((_897 * 2.0) * _897) * _373);
                        float _902 = _901.x;
                        float3 _903 = float3(1.0) - _896;
                        float _904 = _903.x;
                        float3 _915;
                        _915.x = (_896 * ((mix(1.0, _902, (((_904 * _904) * _904) * _904) * _904) * mix(1.0, _902, _405)) * _386)).x;
                        float _917 = fast::clamp(dot(_339, _893), 0.0, 1.0);
                        float _921 = (((_917 * _414) - _917) * _917) + 1.0;
                        _1831 = _915;
                        _1832 = (mix(_293, _443, float3(powr(1.0 - fast::clamp(dot(_748, _893), 0.0, 1.0), 5.0))) * ((_414 / (_921 * _921)) * (0.5 / ((_887 * _428) + (_380 * sqrt(((((-_887) * _414) + _887) * _887) + _414)))))) * _887;
                    }
                    _1838 = _700 + (_1832 * _880);
                    _1839 = _702 + (_880 * _1831.x);
                }
                else
                {
                    _1838 = _700;
                    _1839 = _702;
                }
                _701 = _1838;
                _703 = _1839;
            }
            else
            {
                _701 = _700;
                _703 = _702;
            }
            _698 = _697;
            _705 = _704;
            int _1842;
            uint _1844;
            uint _1845;
            int _1841 = _706;
            for (;;)
            {
                if (_705 < 8u)
                {
                    _1842 = int(spvFindLSB(_698 & uint((_1841 < 31) ? (~((1 << ((_1841 + 1) & 31)) - 1)) : 0)));
                    if (_1842 >= 0)
                    {
                        _707 = _1842;
                        break;
                    }
                    _1845 = _705 + 1u;
                    _1844 = Fwd_TileLightMask._m0[_1845 + _470];
                    _1841 = _1842;
                    _698 = _1844;
                    _705 = _1845;
                    continue;
                }
                else
                {
                    _707 = _1841;
                    break;
                }
            }
            _697 = _698;
            _700 = _701;
            _702 = _703;
            _704 = _705;
            _706 = _707;
            continue;
        }
        float3 _718 = ((_702 * ((_283 + (_283 * _326.z)) * fast::clamp(1.0 - dot(_293, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _700) + _205;
        float4 _719 = float4(_718.x, _718.y, _718.z, float4(0.0).w);
        _719.w = 1.0;
        _1864 = float4(_719.x, _719.y, _719.z, _719.w);
        break;
    } while(false);
    out.out_var_SV_Target0 = _1864;
    return out;
}

