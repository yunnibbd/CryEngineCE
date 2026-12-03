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
    char _m4_pad[128];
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

constant float3 _134 = {};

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

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(2)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(2)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(3)]], texture2d_array<float> Fwd_SpotTexArray [[texture(4)]], texture2d<float> Fwd_RandomRotations [[texture(5)]], texture2d<float> diffuseTex [[texture(6)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(7)]], texture_buffer<uint> Fwd_TileLightMask [[texture(8)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    float4 _161 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _163 = PER_MATERIAL.MatSpecColor.w * _161.x;
    float4 _170 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _175 = fast::normalize(cross(fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07)), fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07))) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1))));
    float2 _179 = in.in_var_TEXCOORD2.xy / float2(in.in_var_TEXCOORD2.w);
    float2 _184 = _179 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _187 = int(_184.x);
    int _188 = int(_184.y);
    int3 _190 = int4(_187, _188, 0, 0).xyz;
    float3 _201 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_190.xy), uint(_190.z), 0).x);
    float3 _203 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _205 = fast::clamp(dot(_175, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _206 = 1.0 - _163;
    float _208 = fast::max(_206 * _206, 0.001000000047497451305389404296875);
    float _209 = _208 * _208;
    float3 _211 = fast::normalize(_203 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _213 = fast::clamp(dot(_175, _211), 0.0, 1.0);
    float _217 = (((_213 * _209) - _213) * _213) + 1.0;
    float _221 = abs(dot(_175, _203));
    float _222 = _221 + 9.9999997473787516355514526367188e-06;
    float _228 = sqrt((((((-9.9999997473787516355514526367188e-06) - _221) * _209) + _222) * _222) + _209);
    float3 _243 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    float _253 = 1.0 - fast::min(_163, 1.0);
    float _254 = _253 * _253;
    float3 _257 = float3(_205);
    float3 _259 = float3(fast::clamp(dot(_203, _211), 0.0, 1.0));
    float _262 = mix(1.0, 0.662251651287078857421875, _254);
    float3 _263 = float3(0.5 * _254);
    float3 _267 = _263 + (((_259 * 2.0) * _259) * _254);
    float _268 = _267.x;
    float3 _269 = float3(1.0) - _257;
    float _270 = _269.x;
    float3 _276 = float3(1.0) - fast::max(float3(_222), float3(0.100000001490116119384765625));
    float _277 = _276.x;
    float _281 = (((_277 * _277) * _277) * _277) * _277;
    uint2 _292 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _294 = _292.x;
    uint _305 = ((uint(_179.y * float(_292.y)) * _294) + uint(_179.x * float(_294))) * 8u;
    float3 _306 = fast::normalize(in.in_var_TEXCOORD1.xyz);
    float _309 = 6.0 - (_163 * 6.0);
    float _311 = fast::clamp(dot(-_306, _175), 0.0, 1.0);
    float4 _315 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_311, _163), level(0.0));
    float3 _318 = mix(_315.xxx, _315.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _321 = Fwd_RandomRotations.read(uint2(uint2(_184)), 0u);
    float _322 = _321.w;
    float _324 = fast::clamp(1.0 - _322, 0.0, 1.0);
    float _327 = fast::clamp(1.0 - (_322 * 1.5), 0.0, 1.0);
    float _328 = _324 * _324;
    float _330 = fast::max(_327 * _327, 0.300000011920928955078125);
    float _335 = fast::clamp((powr(_311 + _330, _163) - 1.0) + _330, 0.0, 1.0);
    uint4 _337 = Fwd_TileLightMask.read(uint(_305));
    uint _338 = _337.x;
    float3 _340;
    float3 _343;
    float3 _345;
    _340 = _201 * (_257 * ((mix(1.0, _268, (((_270 * _270) * _270) * _270) * _270) * mix(1.0, _268, _281)) * _262)).x;
    _343 = _134;
    _345 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _243, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _211), 0.0, 1.0), 5.0))) * ((_209 / (_217 * _217)) * (0.5 / ((_205 * _228) + (_222 * sqrt(((((-_205) * _209) + _205) * _205) + _209)))))) * _205) * _201;
    float3 _341;
    float3 _344;
    float3 _346;
    float _348;
    int _350;
    uint _352;
    uint _354;
    int _357;
    float _347 = 0.0;
    int _349 = -1;
    uint _351 = _338;
    uint _353 = 0u;
    for (;;)
    {
        _357 = _349;
        _352 = _351;
        _354 = _353;
        int _358;
        for (;;)
        {
            if (_354 < 8u)
            {
                _358 = int(spvFindLSB(_352 & ((_357 < 31) ? (~((1u << (uint(_357 + 1) & 31u)) - 1u)) : 0u)));
                if (_358 >= 0)
                {
                    _350 = _358;
                    break;
                }
                uint _361 = _354 + 1u;
                _357 = _358;
                _352 = Fwd_TileLightMask.read(uint((_361 + _305))).x;
                _354 = _361;
                continue;
            }
            else
            {
                _350 = _357;
                break;
            }
        }
        uint _381 = uint(_350) + (_354 * 32u);
        int _384 = int(Fwd_TiledLightsShadeInfo._m0[_381].lightType);
        if ((_350 < 0) || (_384 > 4))
        {
            break;
        }
        if (((_384 == 1) && (_347 < 1.0)) && true)
        {
            float3 _407 = Fwd_TiledLightsShadeInfo._m0[_381].posRad.xyz - (in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _411 = dot(Fwd_TiledLightsShadeInfo._m0[_381].projectorMatrix[0u].xyz, _407);
            float3 _412 = _343;
            _412.x = _411;
            float _416 = dot(Fwd_TiledLightsShadeInfo._m0[_381].projectorMatrix[1u].xyz, _407);
            _412.y = _416;
            float _421 = dot(Fwd_TiledLightsShadeInfo._m0[_381].projectorMatrix[2u].xyz, _407);
            _412.z = _421;
            float3 _534;
            float3 _535;
            float3 _536;
            float _537;
            if (((abs(_411) < 1.0) && (abs(_416) < 1.0)) && (abs(_421) < 1.0))
            {
                float3 _433 = _412 * _412;
                float3 _434 = _433.yzx;
                float3 _435 = _433.zxy;
                float3 _443 = _412 * sqrt((float3(1.0) - ((_434 + _435) * 0.5)) + ((_434 * _435) * 0.3333333432674407958984375));
                float3 _449 = _443 * 1.0;
                float _455 = fast::clamp(fast::clamp(1.0 + dot(_449, -_449), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_381].attenuationParams)[1], 0.0, 1.0);
                float _471 = (1.0 - _347) * (((_455 * _455) * (3.0 - (2.0 * _455))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_381].attenuationParams)[0]);
                float _476 = float(Fwd_TiledLightsShadeInfo._m0[_381].resIndex & 65535u);
                float4 _477 = float4(_175, _476);
                float3 _487 = Fwd_TiledLightsShadeInfo._m0[_381].color.xyz * _471;
                float3 _498 = fast::normalize(reflect(_306, _175));
                float3 _504 = select((_407 + Fwd_TiledLightsShadeInfo._m0[_381].shadowMatrix[0u].xyz) / _498, (_407 + Fwd_TiledLightsShadeInfo._m0[_381].shadowMatrix[1u].xyz) / _498, _498 > float3(0.0));
                float4 _517 = float4((-_407) + (_498 * fast::min(fast::min(_504.x, _504.y), _504.z)), _476);
                _534 = _340 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _477.xyz, uint(rint(_477.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_381].resIndex >> 16u) & 255u))).xyz).xyz * _487) * _328);
                _535 = _443;
                _536 = _345 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _517.xyz, uint(rint(_517.w)), level(fast::max(float((Fwd_TiledLightsShadeInfo._m0[_381].resIndex >> 24u) & 255u), _309))).xyz) * _318).xyz * _487) * _335) * Fwd_TiledLightsShadeInfo._m0[_381].color.w);
                _537 = _347 + _471;
            }
            else
            {
                _534 = _340;
                _535 = _412;
                _536 = _345;
                _537 = _347;
            }
            _341 = _534;
            _344 = _535;
            _346 = _536;
            _348 = _537;
        }
        else
        {
            _341 = _340;
            _344 = _343;
            _346 = _345;
            _348 = _347;
        }
        _340 = _341;
        _343 = _344;
        _345 = _346;
        _347 = _348;
        _349 = _350;
        _351 = _352;
        _353 = _354;
        continue;
    }
    float3 _538;
    float3 _543;
    _538 = _340;
    _543 = _345;
    float3 _539;
    uint _542;
    float3 _544;
    uint _546;
    int _548;
    uint _541 = _352;
    uint _545 = _354;
    int _547 = _350;
    for (;;)
    {
        if (_547 < 0)
        {
            break;
        }
        uint _563 = uint(_547) + (_545 * 32u);
        int _566 = int(Fwd_TiledLightsShadeInfo._m0[_563].lightType);
        float3 _578 = in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _579 = Fwd_TiledLightsShadeInfo._m0[_563].posRad.xyz - _578;
        float _582 = length(_579);
        if ((true && (_566 > 4)) && (_582 < Fwd_TiledLightsShadeInfo._m0[_563].posRad.w))
        {
            float3 _588 = fast::normalize(_579);
            float _598 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_563].posRad.w - _582) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_563].posRad.w), 0.0, 1.0);
            float _602 = 1.0 + (fast::max(_582 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_563].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_563].attenuationParams)[0]);
            float _605 = (_598 * _598) / (_602 * _602);
            float3 _606 = Fwd_TiledLightsShadeInfo._m0[_563].color.xyz * _605;
            float3 _705;
            bool _706;
            bool _707;
            if (_566 == 6)
            {
                float3 _657;
                bool _658;
                bool _659;
                if (_605 > 0.0)
                {
                    float4 _620 = float4(_578, 1.0) * Fwd_TiledLightsShadeInfo._m0[_563].projectorMatrix;
                    float _621 = _620.w;
                    float2 _624 = _620.xy / float2(_621);
                    float _626 = _624.x;
                    float _627 = _624.y;
                    bool _633 = ((_621 < 0.0) || (fast::min(_626, _627) < 0.0)) || (fast::max(_626, _627) > 1.0);
                    float3 _650;
                    if (_633)
                    {
                        _650 = _606;
                    }
                    else
                    {
                        float3 _644 = float3(_626, _627, float(Fwd_TiledLightsShadeInfo._m0[_563].resIndex & 65535u));
                        _650 = _606 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _644.xy, uint(rint(_644.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_563].resIndex >> 16u) & 255u))).xxx;
                    }
                    _657 = _650;
                    _658 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_563].shadowParams)[0] > 0.0) ? true : false;
                    _659 = _633 ? true : false;
                }
                else
                {
                    _657 = _606;
                    _658 = false;
                    _659 = false;
                }
                _705 = _657;
                _706 = _658;
                _707 = _659;
            }
            else
            {
                bool _660 = _566 == 7;
                bool _703;
                if (_660)
                {
                    float3 _663 = abs(_579);
                    float _664 = _663.x;
                    float _665 = _663.y;
                    float _667 = _663.z;
                    _703 = Fwd_TiledLightsShadeInfo._m0[_563].resIndex != uint((((int(_664 > _665) * int(_664 > _667)) * (0 + int(_579.x == _664))) + ((int(_664 <= _665) * int(_665 > _667)) * (2 + int(_579.y == _665)))) + ((int(_664 <= _667) * int(_665 <= _667)) * (4 + int(_579.z == _667))));
                }
                else
                {
                    _703 = false;
                }
                _705 = _606;
                _706 = _660 ? true : false;
                _707 = _703;
            }
            float3 _779;
            float3 _780;
            if (!_707)
            {
                float _721;
                if (_706)
                {
                    uint3 _717 = uint3(int3(_187, _188, int(Fwd_TiledLightsShadeInfo._m0[_563].shadowMaskIndex)));
                    _721 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_717.xy), uint(_717.z), 0u)).x;
                }
                else
                {
                    _721 = 1.0;
                }
                float3 _722 = _705 * _721;
                float _724 = fast::clamp(dot(_175, _588), 0.0, 1.0);
                float3 _726 = fast::normalize(_203 + _588);
                float _728 = fast::clamp(dot(_175, _726), 0.0, 1.0);
                float _732 = (((_728 * _209) - _728) * _728) + 1.0;
                float3 _756 = float3(_724);
                float3 _757 = float3(fast::clamp(dot(_203, _726), 0.0, 1.0));
                float3 _761 = _263 + (((_757 * 2.0) * _757) * _254);
                float _762 = _761.x;
                float3 _763 = float3(1.0) - _756;
                float _764 = _763.x;
                _779 = _538 + (_722 * (_756 * ((mix(1.0, _762, (((_764 * _764) * _764) * _764) * _764) * mix(1.0, _762, _281)) * _262)).x);
                _780 = _543 + (((mix(PER_MATERIAL.MatSpecColor.xyz, _243, float3(powr(1.0 - fast::clamp(dot(_588, _726), 0.0, 1.0), 5.0))) * ((_209 / (_732 * _732)) * (0.5 / ((_724 * _228) + (_222 * sqrt(((((-_724) * _209) + _724) * _724) + _209)))))) * _724) * _722);
            }
            else
            {
                _779 = _538;
                _780 = _543;
            }
            _539 = _779;
            _544 = _780;
        }
        else
        {
            _539 = _538;
            _544 = _543;
        }
        _542 = _541;
        _546 = _545;
        int _783;
        int _782 = _547;
        for (;;)
        {
            if (_546 < 8u)
            {
                _783 = int(spvFindLSB(_542 & ((_782 < 31) ? (~((1u << (uint(_782 + 1) & 31u)) - 1u)) : 0u)));
                if (_783 >= 0)
                {
                    _548 = _783;
                    break;
                }
                uint _786 = _546 + 1u;
                _782 = _783;
                _542 = Fwd_TileLightMask.read(uint((_786 + _305))).x;
                _546 = _786;
                continue;
            }
            else
            {
                _548 = _782;
                break;
            }
        }
        _538 = _539;
        _541 = _542;
        _543 = _544;
        _545 = _546;
        _547 = _548;
        continue;
    }
    float3 _558 = (_538 * ((PER_MATERIAL.MatDifColor.xyz * _170.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _543;
    float4 _559 = float4(_558.x, _558.y, _558.z, float4(0.0).w);
    _559.w = 1.0;
    out.out_var_SV_Target0 = _559;
    return out;
}

