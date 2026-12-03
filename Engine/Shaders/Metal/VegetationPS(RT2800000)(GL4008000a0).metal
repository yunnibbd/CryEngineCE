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

constant float3 _132 = {};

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

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> detailTex [[texture(2)]], texture2d<float> opacityTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(5)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(6)]], texture2d_array<float> Fwd_SpotTexArray [[texture(7)]], texture2d<float> Fwd_RandomRotations [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(10)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    float3 _147 = fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _150 = fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07));
    float4 _158 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _159 = float3(_158.y, _158.x, _132.z);
    float2 _160 = _158.yx;
    _159.z = sqrt(fast::clamp(1.0 + dot(_160, -_160), 0.0, 1.0));
    float4 _173 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _175 = PER_MATERIAL.MatSpecColor.w * _173.x;
    float4 _182 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _184 = PER_MATERIAL.MatDifColor.xyz * _182.xyz;
    float4 _201 = detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy));
    float4 _206 = ((_201.ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _209 = _159.xy + _206.xy;
    float _213 = _175 + (_175 * _206.w);
    float3 _220 = fast::normalize(in.in_var_TEXCOORD1.xyz);
    float3 _225 = fast::normalize(fast::normalize(float3x3(_147, _150, cross(_147, _150) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) * float3(_209.x, _209.y, _159.z)) - (_220 * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x));
    float4 _231 = opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _238 = PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * _231.x, 0.0, 1.0);
    float2 _243 = in.in_var_TEXCOORD2.xy / float2(in.in_var_TEXCOORD2.w);
    float2 _247 = _243 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _250 = int(_247.x);
    int _251 = int(_247.y);
    int3 _253 = int4(_250, _251, 0, 0).xyz;
    float3 _264 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_253.xy), uint(_253.z), 0).x);
    float3 _266 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _267 = dot(_225, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _268 = fast::clamp(_267, 0.0, 1.0);
    float _269 = 1.0 - _213;
    float _271 = precise::max(_269 * _269, 0.001000000047497451305389404296875);
    float _272 = _271 * _271;
    float3 _274 = fast::normalize(_266 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _276 = fast::clamp(dot(_225, _274), 0.0, 1.0);
    float _280 = (((_276 * _272) - _276) * _276) + 1.0;
    float _284 = abs(dot(_225, _266));
    float _285 = _284 + 9.9999997473787516355514526367188e-06;
    float _291 = sqrt((((((-9.9999997473787516355514526367188e-06) - _284) * _272) + _285) * _285) + _272);
    float3 _306 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    float _316 = mix(0.0, 0.5, dot(_238, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float _317 = 1.0 + _316;
    float _319 = 1.0 / (_317 * _317);
    uint2 _336 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _338 = _336.x;
    uint _349 = ((uint(_243.y * float(_336.y)) * _338) + uint(_243.x * float(_338))) * 8u;
    float _352 = 6.0 - (_213 * 6.0);
    float _354 = fast::clamp(dot(-_220, _225), 0.0, 1.0);
    float4 _358 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_354, _213), level(0.0));
    float3 _361 = mix(_358.xxx, _358.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _364 = Fwd_RandomRotations.read(uint2(uint2(_247)), 0u);
    float _365 = _364.w;
    float _367 = fast::clamp(1.0 - _365, 0.0, 1.0);
    float _370 = fast::clamp(1.0 - (_365 * 1.5), 0.0, 1.0);
    float _371 = _367 * _367;
    float _373 = precise::max(_370 * _370, 0.300000011920928955078125);
    float _378 = fast::clamp((powr(_354 + _373, _213) - 1.0) + _373, 0.0, 1.0);
    float3 _382;
    float3 _385;
    _382 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _306, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _274), 0.0, 1.0), 5.0))) * ((_272 / (_280 * _280)) * (0.5 / ((_268 * _291) + (_285 * sqrt(((((-_268) * _272) + _268) * _268) + _272)))))) * _268) * _264;
    _385 = _264 * ((_238 * fast::clamp(((-_267) + _316) * _319, 0.0, 1.0)) + float3(fast::clamp((_267 + _316) * _319, 0.0, 1.0))).x;
    float3 _383;
    float3 _386;
    float _388;
    int _390;
    uint _392;
    uint _394;
    int _397;
    float _387 = 0.0;
    int _389 = -1;
    uint _391 = Fwd_TileLightMask._m0[_349];
    uint _393 = 0u;
    for (;;)
    {
        _397 = _389;
        _392 = _391;
        _394 = _393;
        int _398;
        uint _400;
        uint _401;
        for (;;)
        {
            if (_394 < 8u)
            {
                _398 = int(spvFindLSB(_392 & uint((_397 < 31) ? (~((1 << ((_397 + 1) & 31)) - 1)) : 0)));
                if (_398 >= 0)
                {
                    _390 = _398;
                    break;
                }
                _401 = _394 + 1u;
                _400 = Fwd_TileLightMask._m0[_401 + _349];
                _397 = _398;
                _392 = _400;
                _394 = _401;
                continue;
            }
            else
            {
                _390 = _397;
                break;
            }
        }
        uint _422 = uint(_390) + (_394 * 32u);
        int _425 = int(Fwd_TiledLightsShadeInfo._m0[_422].lightType);
        if ((_390 < 0) || (_425 > 4))
        {
            break;
        }
        if (((_425 == 1) && (_387 < 1.0)) && true)
        {
            float3 _448 = Fwd_TiledLightsShadeInfo._m0[_422].posRad.xyz - (in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _452 = dot(Fwd_TiledLightsShadeInfo._m0[_422].projectorMatrix[0u].xyz, _448);
            float _456 = dot(Fwd_TiledLightsShadeInfo._m0[_422].projectorMatrix[1u].xyz, _448);
            float _460 = dot(Fwd_TiledLightsShadeInfo._m0[_422].projectorMatrix[2u].xyz, _448);
            float3 _461 = float3(_452, _456, _460);
            float3 _572;
            float3 _573;
            float _574;
            if (((abs(_452) < 1.0) && (abs(_456) < 1.0)) && (abs(_460) < 1.0))
            {
                float3 _472 = _461 * _461;
                float3 _473 = _472.yzx;
                float3 _474 = _472.zxy;
                float3 _487 = (_461 * sqrt((float3(1.0) - ((_473 + _474) * 0.5)) + ((_473 * _474) * 0.3333333432674407958984375))) * 1.0;
                float _493 = fast::clamp(fast::clamp(1.0 + dot(_487, -_487), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_422].attenuationParams)[1], 0.0, 1.0);
                float _509 = (1.0 - _387) * (((_493 * _493) * (3.0 - (2.0 * _493))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_422].attenuationParams)[0]);
                float _511 = float(Fwd_TiledLightsShadeInfo._m0[_422].resIndex & 65535u);
                float4 _515 = float4(_225, _511);
                float4 _518 = Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _515.xyz, uint(rint(_515.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_422].resIndex >> 16u) & 255u)));
                float3 _525 = Fwd_TiledLightsShadeInfo._m0[_422].color.xyz * _509;
                float3 _536 = fast::normalize(reflect(_220, _225));
                float3 _542 = select((_448 + Fwd_TiledLightsShadeInfo._m0[_422].shadowMatrix[0u].xyz) / _536, (_448 + Fwd_TiledLightsShadeInfo._m0[_422].shadowMatrix[1u].xyz) / _536, _536 > float3(0.0));
                float3 _550 = (-_448) + (_536 * precise::min(precise::min(_542.x, _542.y), _542.z));
                float4 _555 = float4(_550, _511);
                _572 = _382 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _555.xyz, uint(rint(_555.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_422].resIndex >> 24u) & 255u), _352))).xyz) * _361).xyz * _525) * _378) * Fwd_TiledLightsShadeInfo._m0[_422].color.w);
                _573 = _385 + ((float3(_518.xyz).xyz * _525) * _371);
                _574 = _387 + _509;
            }
            else
            {
                _572 = _382;
                _573 = _385;
                _574 = _387;
            }
            _383 = _572;
            _386 = _573;
            _388 = _574;
        }
        else
        {
            _383 = _382;
            _386 = _385;
            _388 = _387;
        }
        _382 = _383;
        _385 = _386;
        _387 = _388;
        _389 = _390;
        _391 = _392;
        _393 = _394;
        continue;
    }
    float3 _578;
    float3 _580;
    _578 = _382;
    _580 = _385;
    uint _576;
    float3 _579;
    float3 _581;
    uint _583;
    int _585;
    uint _575 = _392;
    uint _582 = _394;
    int _584 = _390;
    for (;;)
    {
        if (_584 < 0)
        {
            break;
        }
        uint _600 = uint(_584) + (_582 * 32u);
        int _603 = int(Fwd_TiledLightsShadeInfo._m0[_600].lightType);
        float3 _614 = in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _615 = Fwd_TiledLightsShadeInfo._m0[_600].posRad.xyz - _614;
        float _618 = length(_615);
        if ((true && (_603 > 4)) && (_618 < Fwd_TiledLightsShadeInfo._m0[_600].posRad.w))
        {
            float3 _624 = fast::normalize(_615);
            float _633 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_600].posRad.w - _618) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_600].posRad.w), 0.0, 1.0);
            float _637 = 1.0 + (precise::max(_618 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_600].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_600].attenuationParams)[0]);
            float _640 = (_633 * _633) / (_637 * _637);
            float3 _641 = Fwd_TiledLightsShadeInfo._m0[_600].color.xyz * _640;
            float3 _738;
            bool _739;
            bool _740;
            if (_603 == 6)
            {
                float3 _735;
                bool _736;
                bool _737;
                if (_640 > 0.0)
                {
                    float4 _699 = float4(_614, 1.0) * Fwd_TiledLightsShadeInfo._m0[_600].projectorMatrix;
                    float _700 = _699.w;
                    float2 _703 = _699.xy / float2(_700);
                    float _705 = _703.x;
                    float _706 = _703.y;
                    bool _712 = ((_700 < 0.0) || (precise::min(_705, _706) < 0.0)) || (precise::max(_705, _706) > 1.0);
                    float3 _729;
                    if (_712)
                    {
                        _729 = _641;
                    }
                    else
                    {
                        float3 _723 = float3(_705, _706, float(Fwd_TiledLightsShadeInfo._m0[_600].resIndex & 65535u));
                        _729 = _641 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _723.xy, uint(rint(_723.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_600].resIndex >> 16u) & 255u))).xxx;
                    }
                    _735 = _729;
                    _736 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_600].shadowParams)[0] > 0.0) ? true : false;
                    _737 = _712 ? true : false;
                }
                else
                {
                    _735 = _641;
                    _736 = false;
                    _737 = false;
                }
                _738 = _735;
                _739 = _736;
                _740 = _737;
            }
            else
            {
                bool _646 = _603 == 7;
                bool _688;
                if (_646)
                {
                    float3 _649 = abs(_615);
                    float _650 = _649.x;
                    float _651 = _649.y;
                    float _653 = _649.z;
                    _688 = Fwd_TiledLightsShadeInfo._m0[_600].resIndex != uint((((int(_650 > _651) * int(_650 > _653)) * int(_615.x == _650)) + ((int(_650 <= _651) * int(_651 > _653)) * (2 + int(_615.y == _651)))) + ((int(_650 <= _653) * int(_651 <= _653)) * (4 + int(_615.z == _653))));
                }
                else
                {
                    _688 = false;
                }
                _738 = _641;
                _739 = _646 ? true : false;
                _740 = _688;
            }
            float3 _803;
            float3 _804;
            if (!_740)
            {
                float _755;
                if (_739)
                {
                    uint3 _750 = uint3(int3(_250, _251, int(Fwd_TiledLightsShadeInfo._m0[_600].shadowMaskIndex)));
                    _755 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_750.xy), uint(_750.z), 0u)).x;
                }
                else
                {
                    _755 = 1.0;
                }
                float3 _756 = _738 * _755;
                float _757 = dot(_225, _624);
                float _758 = fast::clamp(_757, 0.0, 1.0);
                float3 _760 = fast::normalize(_266 + _624);
                float _762 = fast::clamp(dot(_225, _760), 0.0, 1.0);
                float _766 = (((_762 * _272) - _762) * _762) + 1.0;
                _803 = _578 + (((mix(PER_MATERIAL.MatSpecColor.xyz, _306, float3(powr(1.0 - fast::clamp(dot(_624, _760), 0.0, 1.0), 5.0))) * ((_272 / (_766 * _766)) * (0.5 / ((_758 * _291) + (_285 * sqrt(((((-_758) * _272) + _758) * _758) + _272)))))) * _758) * _756);
                _804 = _580 + (_756 * ((_238 * fast::clamp(((-_757) + _316) * _319, 0.0, 1.0)) + float3(fast::clamp((_757 + _316) * _319, 0.0, 1.0))).x);
            }
            else
            {
                _803 = _578;
                _804 = _580;
            }
            _579 = _803;
            _581 = _804;
        }
        else
        {
            _579 = _578;
            _581 = _580;
        }
        _576 = _575;
        _583 = _582;
        int _807;
        uint _809;
        uint _810;
        int _806 = _584;
        for (;;)
        {
            if (_583 < 8u)
            {
                _807 = int(spvFindLSB(_576 & uint((_806 < 31) ? (~((1 << ((_806 + 1) & 31)) - 1)) : 0)));
                if (_807 >= 0)
                {
                    _585 = _807;
                    break;
                }
                _810 = _583 + 1u;
                _809 = Fwd_TileLightMask._m0[_810 + _349];
                _806 = _807;
                _576 = _809;
                _583 = _810;
                continue;
            }
            else
            {
                _585 = _806;
                break;
            }
        }
        _575 = _576;
        _578 = _579;
        _580 = _581;
        _582 = _583;
        _584 = _585;
        continue;
    }
    float3 _595 = (_580 * ((_184 + (_184 * _206.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _578;
    float4 _596 = float4(_595.x, _595.y, _595.z, float4(0.0).w);
    _596.w = 1.0;
    out.out_var_SV_Target0 = _596;
    return out;
}

