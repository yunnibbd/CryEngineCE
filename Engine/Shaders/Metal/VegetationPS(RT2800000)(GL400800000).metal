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
    char _m7_pad[40];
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

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> opacityTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(3)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(4)]], texture2d_array<float> Fwd_SpotTexArray [[texture(5)]], texture2d<float> Fwd_RandomRotations [[texture(6)]], texture2d<float> diffuseTex [[texture(7)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(8)]], texture_buffer<uint> Fwd_TileLightMask [[texture(9)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    float4 _156 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _158 = PER_MATERIAL.MatSpecColor.w * _156.x;
    float4 _165 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _171 = fast::normalize(in.in_var_TEXCOORD1.xyz);
    float3 _176 = fast::normalize(fast::normalize(cross(fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07)), fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07))) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) - (_171 * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x));
    float4 _182 = opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _189 = PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * _182.x, 0.0, 1.0);
    float2 _194 = in.in_var_TEXCOORD2.xy / float2(in.in_var_TEXCOORD2.w);
    float2 _198 = _194 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _201 = int(_198.x);
    int _202 = int(_198.y);
    int3 _204 = int4(_201, _202, 0, 0).xyz;
    float3 _215 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_204.xy), uint(_204.z), 0).x);
    float3 _217 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _218 = dot(_176, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _219 = fast::clamp(_218, 0.0, 1.0);
    float _220 = 1.0 - _158;
    float _222 = precise::max(_220 * _220, 0.001000000047497451305389404296875);
    float _223 = _222 * _222;
    float3 _225 = fast::normalize(_217 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _227 = fast::clamp(dot(_176, _225), 0.0, 1.0);
    float _231 = (((_227 * _223) - _227) * _227) + 1.0;
    float _235 = abs(dot(_176, _217));
    float _236 = _235 + 9.9999997473787516355514526367188e-06;
    float _242 = sqrt((((((-9.9999997473787516355514526367188e-06) - _235) * _223) + _236) * _236) + _223);
    float3 _257 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    float _267 = mix(0.0, 0.5, dot(_189, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float _268 = 1.0 + _267;
    float _270 = 1.0 / (_268 * _268);
    uint2 _287 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _289 = _287.x;
    uint _300 = ((uint(_194.y * float(_287.y)) * _289) + uint(_194.x * float(_289))) * 8u;
    float _303 = 6.0 - (_158 * 6.0);
    float _305 = fast::clamp(dot(-_171, _176), 0.0, 1.0);
    float4 _309 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_305, _158), level(0.0));
    float3 _312 = mix(_309.xxx, _309.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _315 = Fwd_RandomRotations.read(uint2(uint2(_198)), 0u);
    float _316 = _315.w;
    float _318 = fast::clamp(1.0 - _316, 0.0, 1.0);
    float _321 = fast::clamp(1.0 - (_316 * 1.5), 0.0, 1.0);
    float _322 = _318 * _318;
    float _324 = precise::max(_321 * _321, 0.300000011920928955078125);
    float _329 = fast::clamp((powr(_305 + _324, _158) - 1.0) + _324, 0.0, 1.0);
    uint4 _331 = Fwd_TileLightMask.read(uint(_300));
    uint _332 = _331.x;
    float3 _334;
    float3 _337;
    _334 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _257, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _225), 0.0, 1.0), 5.0))) * ((_223 / (_231 * _231)) * (0.5 / ((_219 * _242) + (_236 * sqrt(((((-_219) * _223) + _219) * _219) + _223)))))) * _219) * _215;
    _337 = _215 * ((_189 * fast::clamp(((-_218) + _267) * _270, 0.0, 1.0)) + float3(fast::clamp((_218 + _267) * _270, 0.0, 1.0))).x;
    float3 _335;
    float3 _338;
    float _340;
    int _342;
    uint _344;
    uint _346;
    int _349;
    float _339 = 0.0;
    int _341 = -1;
    uint _343 = _332;
    uint _345 = 0u;
    for (;;)
    {
        _349 = _341;
        _344 = _343;
        _346 = _345;
        int _350;
        uint _352;
        uint _353;
        for (;;)
        {
            if (_346 < 8u)
            {
                _350 = int(spvFindLSB(_344 & uint((_349 < 31) ? (~((1 << ((_349 + 1) & 31)) - 1)) : 0)));
                if (_350 >= 0)
                {
                    _342 = _350;
                    break;
                }
                _353 = _346 + 1u;
                _352 = Fwd_TileLightMask.read(uint((_353 + _300))).x;
                _349 = _350;
                _344 = _352;
                _346 = _353;
                continue;
            }
            else
            {
                _342 = _349;
                break;
            }
        }
        uint _375 = uint(_342) + (_346 * 32u);
        int _378 = int(Fwd_TiledLightsShadeInfo._m0[_375].lightType);
        if ((_342 < 0) || (_378 > 4))
        {
            break;
        }
        if (((_378 == 1) && (_339 < 1.0)) && true)
        {
            float3 _401 = Fwd_TiledLightsShadeInfo._m0[_375].posRad.xyz - (in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _405 = dot(Fwd_TiledLightsShadeInfo._m0[_375].projectorMatrix[0u].xyz, _401);
            float _409 = dot(Fwd_TiledLightsShadeInfo._m0[_375].projectorMatrix[1u].xyz, _401);
            float _413 = dot(Fwd_TiledLightsShadeInfo._m0[_375].projectorMatrix[2u].xyz, _401);
            float3 _414 = float3(_405, _409, _413);
            float3 _525;
            float3 _526;
            float _527;
            if (((abs(_405) < 1.0) && (abs(_409) < 1.0)) && (abs(_413) < 1.0))
            {
                float3 _425 = _414 * _414;
                float3 _426 = _425.yzx;
                float3 _427 = _425.zxy;
                float3 _440 = (_414 * sqrt((float3(1.0) - ((_426 + _427) * 0.5)) + ((_426 * _427) * 0.3333333432674407958984375))) * 1.0;
                float _446 = fast::clamp(fast::clamp(1.0 + dot(_440, -_440), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_375].attenuationParams)[1], 0.0, 1.0);
                float _462 = (1.0 - _339) * (((_446 * _446) * (3.0 - (2.0 * _446))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_375].attenuationParams)[0]);
                float _464 = float(Fwd_TiledLightsShadeInfo._m0[_375].resIndex & 65535u);
                float4 _468 = float4(_176, _464);
                float3 _478 = Fwd_TiledLightsShadeInfo._m0[_375].color.xyz * _462;
                float3 _489 = fast::normalize(reflect(_171, _176));
                float3 _495 = select((_401 + Fwd_TiledLightsShadeInfo._m0[_375].shadowMatrix[0u].xyz) / _489, (_401 + Fwd_TiledLightsShadeInfo._m0[_375].shadowMatrix[1u].xyz) / _489, _489 > float3(0.0));
                float4 _508 = float4((-_401) + (_489 * precise::min(precise::min(_495.x, _495.y), _495.z)), _464);
                _525 = _334 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _508.xyz, uint(rint(_508.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_375].resIndex >> 24u) & 255u), _303))).xyz) * _312).xyz * _478) * _329) * Fwd_TiledLightsShadeInfo._m0[_375].color.w);
                _526 = _337 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _468.xyz, uint(rint(_468.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_375].resIndex >> 16u) & 255u))).xyz).xyz * _478) * _322);
                _527 = _339 + _462;
            }
            else
            {
                _525 = _334;
                _526 = _337;
                _527 = _339;
            }
            _335 = _525;
            _338 = _526;
            _340 = _527;
        }
        else
        {
            _335 = _334;
            _338 = _337;
            _340 = _339;
        }
        _334 = _335;
        _337 = _338;
        _339 = _340;
        _341 = _342;
        _343 = _344;
        _345 = _346;
        continue;
    }
    float3 _531;
    float3 _533;
    _531 = _334;
    _533 = _337;
    uint _529;
    float3 _532;
    float3 _534;
    uint _536;
    int _538;
    uint _528 = _344;
    uint _535 = _346;
    int _537 = _342;
    for (;;)
    {
        if (_537 < 0)
        {
            break;
        }
        uint _553 = uint(_537) + (_535 * 32u);
        int _556 = int(Fwd_TiledLightsShadeInfo._m0[_553].lightType);
        float3 _567 = in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _568 = Fwd_TiledLightsShadeInfo._m0[_553].posRad.xyz - _567;
        float _571 = length(_568);
        if ((true && (_556 > 4)) && (_571 < Fwd_TiledLightsShadeInfo._m0[_553].posRad.w))
        {
            float3 _577 = fast::normalize(_568);
            float _586 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_553].posRad.w - _571) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_553].posRad.w), 0.0, 1.0);
            float _590 = 1.0 + (precise::max(_571 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_553].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_553].attenuationParams)[0]);
            float _593 = (_586 * _586) / (_590 * _590);
            float3 _594 = Fwd_TiledLightsShadeInfo._m0[_553].color.xyz * _593;
            float3 _691;
            bool _692;
            bool _693;
            if (_556 == 6)
            {
                float3 _688;
                bool _689;
                bool _690;
                if (_593 > 0.0)
                {
                    float4 _652 = float4(_567, 1.0) * Fwd_TiledLightsShadeInfo._m0[_553].projectorMatrix;
                    float _653 = _652.w;
                    float2 _656 = _652.xy / float2(_653);
                    float _658 = _656.x;
                    float _659 = _656.y;
                    bool _665 = ((_653 < 0.0) || (precise::min(_658, _659) < 0.0)) || (precise::max(_658, _659) > 1.0);
                    float3 _682;
                    if (_665)
                    {
                        _682 = _594;
                    }
                    else
                    {
                        float3 _676 = float3(_658, _659, float(Fwd_TiledLightsShadeInfo._m0[_553].resIndex & 65535u));
                        _682 = _594 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _676.xy, uint(rint(_676.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_553].resIndex >> 16u) & 255u))).xxx;
                    }
                    _688 = _682;
                    _689 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_553].shadowParams)[0] > 0.0) ? true : false;
                    _690 = _665 ? true : false;
                }
                else
                {
                    _688 = _594;
                    _689 = false;
                    _690 = false;
                }
                _691 = _688;
                _692 = _689;
                _693 = _690;
            }
            else
            {
                bool _599 = _556 == 7;
                bool _641;
                if (_599)
                {
                    float3 _602 = abs(_568);
                    float _603 = _602.x;
                    float _604 = _602.y;
                    float _606 = _602.z;
                    _641 = Fwd_TiledLightsShadeInfo._m0[_553].resIndex != uint((((int(_603 > _604) * int(_603 > _606)) * int(_568.x == _603)) + ((int(_603 <= _604) * int(_604 > _606)) * (2 + int(_568.y == _604)))) + ((int(_603 <= _606) * int(_604 <= _606)) * (4 + int(_568.z == _606))));
                }
                else
                {
                    _641 = false;
                }
                _691 = _594;
                _692 = _599 ? true : false;
                _693 = _641;
            }
            float3 _756;
            float3 _757;
            if (!_693)
            {
                float _708;
                if (_692)
                {
                    uint3 _703 = uint3(int3(_201, _202, int(Fwd_TiledLightsShadeInfo._m0[_553].shadowMaskIndex)));
                    _708 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_703.xy), uint(_703.z), 0u)).x;
                }
                else
                {
                    _708 = 1.0;
                }
                float3 _709 = _691 * _708;
                float _710 = dot(_176, _577);
                float _711 = fast::clamp(_710, 0.0, 1.0);
                float3 _713 = fast::normalize(_217 + _577);
                float _715 = fast::clamp(dot(_176, _713), 0.0, 1.0);
                float _719 = (((_715 * _223) - _715) * _715) + 1.0;
                _756 = _531 + (((mix(PER_MATERIAL.MatSpecColor.xyz, _257, float3(powr(1.0 - fast::clamp(dot(_577, _713), 0.0, 1.0), 5.0))) * ((_223 / (_719 * _719)) * (0.5 / ((_711 * _242) + (_236 * sqrt(((((-_711) * _223) + _711) * _711) + _223)))))) * _711) * _709);
                _757 = _533 + (_709 * ((_189 * fast::clamp(((-_710) + _267) * _270, 0.0, 1.0)) + float3(fast::clamp((_710 + _267) * _270, 0.0, 1.0))).x);
            }
            else
            {
                _756 = _531;
                _757 = _533;
            }
            _532 = _756;
            _534 = _757;
        }
        else
        {
            _532 = _531;
            _534 = _533;
        }
        _529 = _528;
        _536 = _535;
        int _760;
        uint _762;
        uint _763;
        int _759 = _537;
        for (;;)
        {
            if (_536 < 8u)
            {
                _760 = int(spvFindLSB(_529 & uint((_759 < 31) ? (~((1 << ((_759 + 1) & 31)) - 1)) : 0)));
                if (_760 >= 0)
                {
                    _538 = _760;
                    break;
                }
                _763 = _536 + 1u;
                _762 = Fwd_TileLightMask.read(uint((_763 + _300))).x;
                _759 = _760;
                _529 = _762;
                _536 = _763;
                continue;
            }
            else
            {
                _538 = _759;
                break;
            }
        }
        _528 = _529;
        _531 = _532;
        _533 = _534;
        _535 = _536;
        _537 = _538;
        continue;
    }
    float3 _548 = (_533 * ((PER_MATERIAL.MatDifColor.xyz * _165.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _531;
    float4 _549 = float4(_548.x, _548.y, _548.z, float4(0.0).w);
    _549.w = 1.0;
    out.out_var_SV_Target0 = _549;
    return out;
}

