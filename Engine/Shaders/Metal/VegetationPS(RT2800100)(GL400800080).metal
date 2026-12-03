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
    char _m2_pad[96];
    float4 CM_DetailTilingAndAlphaRef;
    char _m3_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m4_pad[48];
    float _0CapOpacityFalloff_1_2_3;
    float4 TransmittanceColor;
    float2 _0NormalViewDependency_1BackDiffuseMultiplier_2_3;
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m8_pad[16];
    float _0VertexAlphaBlendFactor_1_2_3;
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

struct VegetationPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct VegetationPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> detailTex [[texture(1)]], texture2d<float> opacityTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(5)]], texture2d_array<float> Fwd_SpotTexArray [[texture(6)]], texture2d<float> Fwd_RandomRotations [[texture(7)]], texture2d<float> diffuseTex [[texture(8)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(9)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float3 _158 = fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _161 = fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07));
    float4 _171 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _173 = PER_MATERIAL.MatSpecColor.w * _171.x;
    float4 _180 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _182 = PER_MATERIAL.MatDifColor.xyz * _180.xyz;
    float4 _198 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
    float4 _203 = ((_198.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float _207 = _173 + (_173 * _203.w);
    float3 _214 = fast::normalize(in.in_var_TEXCOORD1.xyz);
    float3 _219 = fast::normalize(fast::normalize(float3x3(_158, _161, cross(_158, _161) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) * float3(_203.x, _203.y, float3(0.0, 0.0, 1.0).z)) - (_214 * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x));
    float4 _225 = opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _232 = PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * _225.x, 0.0, 1.0);
    float2 _237 = in.in_var_TEXCOORD2.xy / float2(in.in_var_TEXCOORD2.w);
    float2 _241 = _237 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _244 = int(_241.x);
    int _245 = int(_241.y);
    int3 _247 = int4(_244, _245, 0, 0).xyz;
    float3 _258 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_247.xy), uint(_247.z), 0).x);
    float3 _260 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _261 = dot(_219, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _262 = fast::clamp(_261, 0.0, 1.0);
    float _263 = 1.0 - _207;
    float _265 = precise::max(_263 * _263, 0.001000000047497451305389404296875);
    float _266 = _265 * _265;
    float3 _268 = fast::normalize(_260 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _270 = fast::clamp(dot(_219, _268), 0.0, 1.0);
    float _274 = (((_270 * _266) - _270) * _270) + 1.0;
    float _278 = abs(dot(_219, _260));
    float _279 = _278 + 9.9999997473787516355514526367188e-06;
    float _285 = sqrt((((((-9.9999997473787516355514526367188e-06) - _278) * _266) + _279) * _279) + _266);
    float3 _300 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    float _310 = mix(0.0, 0.5, dot(_232, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float _311 = 1.0 + _310;
    float _313 = 1.0 / (_311 * _311);
    uint2 _330 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _332 = _330.x;
    uint _343 = ((uint(_237.y * float(_330.y)) * _332) + uint(_237.x * float(_332))) * 8u;
    float _346 = 6.0 - (_207 * 6.0);
    float _348 = fast::clamp(dot(-_214, _219), 0.0, 1.0);
    float4 _352 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_348, _207), level(0.0));
    float3 _355 = mix(_352.xxx, _352.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _358 = Fwd_RandomRotations.read(uint2(uint2(_241)), 0u);
    float _359 = _358.w;
    float _361 = fast::clamp(1.0 - _359, 0.0, 1.0);
    float _364 = fast::clamp(1.0 - (_359 * 1.5), 0.0, 1.0);
    float _365 = _361 * _361;
    float _367 = precise::max(_364 * _364, 0.300000011920928955078125);
    float _372 = fast::clamp((powr(_348 + _367, _207) - 1.0) + _367, 0.0, 1.0);
    float3 _376;
    float3 _379;
    _376 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _300, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _268), 0.0, 1.0), 5.0))) * ((_266 / (_274 * _274)) * (0.5 / ((_262 * _285) + (_279 * sqrt(((((-_262) * _266) + _262) * _262) + _266)))))) * _262) * _258;
    _379 = _258 * ((_232 * fast::clamp(((-_261) + _310) * _313, 0.0, 1.0)) + float3(fast::clamp((_261 + _310) * _313, 0.0, 1.0))).x;
    float3 _377;
    float3 _380;
    float _382;
    int _384;
    uint _386;
    uint _388;
    int _391;
    float _381 = 0.0;
    int _383 = -1;
    uint _385 = Fwd_TileLightMask._m0[_343];
    uint _387 = 0u;
    for (;;)
    {
        _391 = _383;
        _386 = _385;
        _388 = _387;
        int _392;
        uint _394;
        uint _395;
        for (;;)
        {
            if (_388 < 8u)
            {
                _392 = int(spvFindLSB(_386 & uint((_391 < 31) ? (~((1 << ((_391 + 1) & 31)) - 1)) : 0)));
                if (_392 >= 0)
                {
                    _384 = _392;
                    break;
                }
                _395 = _388 + 1u;
                _394 = Fwd_TileLightMask._m0[_395 + _343];
                _391 = _392;
                _386 = _394;
                _388 = _395;
                continue;
            }
            else
            {
                _384 = _391;
                break;
            }
        }
        uint _416 = uint(_384) + (_388 * 32u);
        int _419 = int(Fwd_TiledLightsShadeInfo._m0[_416].lightType);
        if ((_384 < 0) || (_419 > 4))
        {
            break;
        }
        if (((_419 == 1) && (_381 < 1.0)) && true)
        {
            float3 _442 = Fwd_TiledLightsShadeInfo._m0[_416].posRad.xyz - (in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _446 = dot(Fwd_TiledLightsShadeInfo._m0[_416].projectorMatrix[0u].xyz, _442);
            float _450 = dot(Fwd_TiledLightsShadeInfo._m0[_416].projectorMatrix[1u].xyz, _442);
            float _454 = dot(Fwd_TiledLightsShadeInfo._m0[_416].projectorMatrix[2u].xyz, _442);
            float3 _455 = float3(_446, _450, _454);
            float3 _566;
            float3 _567;
            float _568;
            if (((abs(_446) < 1.0) && (abs(_450) < 1.0)) && (abs(_454) < 1.0))
            {
                float3 _466 = _455 * _455;
                float3 _467 = _466.yzx;
                float3 _468 = _466.zxy;
                float3 _481 = (_455 * sqrt((float3(1.0) - ((_467 + _468) * 0.5)) + ((_467 * _468) * 0.3333333432674407958984375))) * 1.0;
                float _487 = fast::clamp(fast::clamp(1.0 + dot(_481, -_481), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_416].attenuationParams)[1], 0.0, 1.0);
                float _503 = (1.0 - _381) * (((_487 * _487) * (3.0 - (2.0 * _487))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_416].attenuationParams)[0]);
                float _505 = float(Fwd_TiledLightsShadeInfo._m0[_416].resIndex & 65535u);
                float4 _509 = float4(_219, _505);
                float3 _519 = Fwd_TiledLightsShadeInfo._m0[_416].color.xyz * _503;
                float3 _530 = fast::normalize(reflect(_214, _219));
                float3 _536 = select((_442 + Fwd_TiledLightsShadeInfo._m0[_416].shadowMatrix[0u].xyz) / _530, (_442 + Fwd_TiledLightsShadeInfo._m0[_416].shadowMatrix[1u].xyz) / _530, _530 > float3(0.0));
                float3 _544 = (-_442) + (_530 * precise::min(precise::min(_536.x, _536.y), _536.z));
                float4 _549 = float4(_544, _505);
                _566 = _376 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _549.xyz, uint(rint(_549.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_416].resIndex >> 24u) & 255u), _346))).xyz) * _355).xyz * _519) * _372) * Fwd_TiledLightsShadeInfo._m0[_416].color.w);
                _567 = _379 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _509.xyz, uint(rint(_509.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_416].resIndex >> 16u) & 255u))).xyz).xyz * _519) * _365);
                _568 = _381 + _503;
            }
            else
            {
                _566 = _376;
                _567 = _379;
                _568 = _381;
            }
            _377 = _566;
            _380 = _567;
            _382 = _568;
        }
        else
        {
            _377 = _376;
            _380 = _379;
            _382 = _381;
        }
        _376 = _377;
        _379 = _380;
        _381 = _382;
        _383 = _384;
        _385 = _386;
        _387 = _388;
        continue;
    }
    float3 _572;
    float3 _574;
    _572 = _376;
    _574 = _379;
    uint _570;
    float3 _573;
    float3 _575;
    uint _577;
    int _579;
    uint _569 = _386;
    uint _576 = _388;
    int _578 = _384;
    for (;;)
    {
        if (_578 < 0)
        {
            break;
        }
        uint _594 = uint(_578) + (_576 * 32u);
        int _597 = int(Fwd_TiledLightsShadeInfo._m0[_594].lightType);
        float3 _608 = in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _609 = Fwd_TiledLightsShadeInfo._m0[_594].posRad.xyz - _608;
        float _612 = length(_609);
        if ((true && (_597 > 4)) && (_612 < Fwd_TiledLightsShadeInfo._m0[_594].posRad.w))
        {
            float3 _618 = fast::normalize(_609);
            float _627 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_594].posRad.w - _612) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_594].posRad.w), 0.0, 1.0);
            float _631 = 1.0 + (precise::max(_612 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_594].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_594].attenuationParams)[0]);
            float _634 = (_627 * _627) / (_631 * _631);
            float3 _635 = Fwd_TiledLightsShadeInfo._m0[_594].color.xyz * _634;
            float3 _732;
            bool _733;
            bool _734;
            if (_597 == 6)
            {
                float3 _729;
                bool _730;
                bool _731;
                if (_634 > 0.0)
                {
                    float4 _693 = float4(_608, 1.0) * Fwd_TiledLightsShadeInfo._m0[_594].projectorMatrix;
                    float _694 = _693.w;
                    float2 _697 = _693.xy / float2(_694);
                    float _699 = _697.x;
                    float _700 = _697.y;
                    bool _706 = ((_694 < 0.0) || (precise::min(_699, _700) < 0.0)) || (precise::max(_699, _700) > 1.0);
                    float3 _723;
                    if (_706)
                    {
                        _723 = _635;
                    }
                    else
                    {
                        float3 _717 = float3(_699, _700, float(Fwd_TiledLightsShadeInfo._m0[_594].resIndex & 65535u));
                        _723 = _635 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _717.xy, uint(rint(_717.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_594].resIndex >> 16u) & 255u))).xxx;
                    }
                    _729 = _723;
                    _730 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_594].shadowParams)[0] > 0.0) ? true : false;
                    _731 = _706 ? true : false;
                }
                else
                {
                    _729 = _635;
                    _730 = false;
                    _731 = false;
                }
                _732 = _729;
                _733 = _730;
                _734 = _731;
            }
            else
            {
                bool _640 = _597 == 7;
                bool _682;
                if (_640)
                {
                    float3 _643 = abs(_609);
                    float _644 = _643.x;
                    float _645 = _643.y;
                    float _647 = _643.z;
                    _682 = Fwd_TiledLightsShadeInfo._m0[_594].resIndex != uint((((int(_644 > _645) * int(_644 > _647)) * int(_609.x == _644)) + ((int(_644 <= _645) * int(_645 > _647)) * (2 + int(_609.y == _645)))) + ((int(_644 <= _647) * int(_645 <= _647)) * (4 + int(_609.z == _647))));
                }
                else
                {
                    _682 = false;
                }
                _732 = _635;
                _733 = _640 ? true : false;
                _734 = _682;
            }
            float3 _797;
            float3 _798;
            if (!_734)
            {
                float _749;
                if (_733)
                {
                    uint3 _744 = uint3(int3(_244, _245, int(Fwd_TiledLightsShadeInfo._m0[_594].shadowMaskIndex)));
                    _749 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_744.xy), uint(_744.z), 0u)).x;
                }
                else
                {
                    _749 = 1.0;
                }
                float3 _750 = _732 * _749;
                float _751 = dot(_219, _618);
                float _752 = fast::clamp(_751, 0.0, 1.0);
                float3 _754 = fast::normalize(_260 + _618);
                float _756 = fast::clamp(dot(_219, _754), 0.0, 1.0);
                float _760 = (((_756 * _266) - _756) * _756) + 1.0;
                _797 = _572 + (((mix(PER_MATERIAL.MatSpecColor.xyz, _300, float3(powr(1.0 - fast::clamp(dot(_618, _754), 0.0, 1.0), 5.0))) * ((_266 / (_760 * _760)) * (0.5 / ((_752 * _285) + (_279 * sqrt(((((-_752) * _266) + _752) * _752) + _266)))))) * _752) * _750);
                _798 = _574 + (_750 * ((_232 * fast::clamp(((-_751) + _310) * _313, 0.0, 1.0)) + float3(fast::clamp((_751 + _310) * _313, 0.0, 1.0))).x);
            }
            else
            {
                _797 = _572;
                _798 = _574;
            }
            _573 = _797;
            _575 = _798;
        }
        else
        {
            _573 = _572;
            _575 = _574;
        }
        _570 = _569;
        _577 = _576;
        int _801;
        uint _803;
        uint _804;
        int _800 = _578;
        for (;;)
        {
            if (_577 < 8u)
            {
                _801 = int(spvFindLSB(_570 & uint((_800 < 31) ? (~((1 << ((_800 + 1) & 31)) - 1)) : 0)));
                if (_801 >= 0)
                {
                    _579 = _801;
                    break;
                }
                _804 = _577 + 1u;
                _803 = Fwd_TileLightMask._m0[_804 + _343];
                _800 = _801;
                _570 = _803;
                _577 = _804;
                continue;
            }
            else
            {
                _579 = _800;
                break;
            }
        }
        _569 = _570;
        _572 = _573;
        _574 = _575;
        _576 = _577;
        _578 = _579;
        continue;
    }
    float3 _589 = (_574 * ((_182 + (_182 * _203.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _572;
    float4 _590 = float4(_589.x, _589.y, _589.z, float4(0.0).w);
    _590.w = 1.0;
    out.out_var_SV_Target0 = _590;
    return out;
}

