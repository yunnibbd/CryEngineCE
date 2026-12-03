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

constant float3 _131 = {};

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

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& Fwd_TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> opacityTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> Fwd_EnvironmentBRDF [[texture(4)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(5)]], texture2d_array<float> Fwd_SpotTexArray [[texture(6)]], texture2d<float> Fwd_RandomRotations [[texture(7)]], texture2d<float> diffuseTex [[texture(8)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(9)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    float3 _146 = fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _149 = fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07));
    float4 _157 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _158 = float3(_157.y, _157.x, _131.z);
    float2 _159 = _157.yx;
    _158.z = sqrt(fast::clamp(1.0 + dot(_159, -_159), 0.0, 1.0));
    float4 _172 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _174 = PER_MATERIAL.MatSpecColor.w * _172.x;
    float4 _181 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _189 = fast::normalize(in.in_var_TEXCOORD1.xyz);
    float3 _194 = fast::normalize(fast::normalize(float3x3(_146, _149, cross(_146, _149) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) * _158) - (_189 * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x));
    float4 _200 = opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _207 = PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * _200.x, 0.0, 1.0);
    float2 _212 = in.in_var_TEXCOORD2.xy / float2(in.in_var_TEXCOORD2.w);
    float2 _216 = _212 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _219 = int(_216.x);
    int _220 = int(_216.y);
    int3 _222 = int4(_219, _220, 0, 0).xyz;
    float3 _233 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_222.xy), uint(_222.z), 0).x);
    float3 _235 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _236 = dot(_194, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _237 = fast::clamp(_236, 0.0, 1.0);
    float _238 = 1.0 - _174;
    float _240 = precise::max(_238 * _238, 0.001000000047497451305389404296875);
    float _241 = _240 * _240;
    float3 _243 = fast::normalize(_235 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _245 = fast::clamp(dot(_194, _243), 0.0, 1.0);
    float _249 = (((_245 * _241) - _245) * _245) + 1.0;
    float _253 = abs(dot(_194, _235));
    float _254 = _253 + 9.9999997473787516355514526367188e-06;
    float _260 = sqrt((((((-9.9999997473787516355514526367188e-06) - _253) * _241) + _254) * _254) + _241);
    float3 _275 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    float _285 = mix(0.0, 0.5, dot(_207, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float _286 = 1.0 + _285;
    float _288 = 1.0 / (_286 * _286);
    uint2 _305 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _307 = _305.x;
    uint _318 = ((uint(_212.y * float(_305.y)) * _307) + uint(_212.x * float(_307))) * 8u;
    float _321 = 6.0 - (_174 * 6.0);
    float _323 = fast::clamp(dot(-_189, _194), 0.0, 1.0);
    float4 _327 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_323, _174), level(0.0));
    float3 _330 = mix(_327.xxx, _327.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _333 = Fwd_RandomRotations.read(uint2(uint2(_216)), 0u);
    float _334 = _333.w;
    float _336 = fast::clamp(1.0 - _334, 0.0, 1.0);
    float _339 = fast::clamp(1.0 - (_334 * 1.5), 0.0, 1.0);
    float _340 = _336 * _336;
    float _342 = precise::max(_339 * _339, 0.300000011920928955078125);
    float _347 = fast::clamp((powr(_323 + _342, _174) - 1.0) + _342, 0.0, 1.0);
    float3 _351;
    float3 _354;
    _351 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _275, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _243), 0.0, 1.0), 5.0))) * ((_241 / (_249 * _249)) * (0.5 / ((_237 * _260) + (_254 * sqrt(((((-_237) * _241) + _237) * _237) + _241)))))) * _237) * _233;
    _354 = _233 * ((_207 * fast::clamp(((-_236) + _285) * _288, 0.0, 1.0)) + float3(fast::clamp((_236 + _285) * _288, 0.0, 1.0))).x;
    float3 _352;
    float3 _355;
    float _357;
    int _359;
    uint _361;
    uint _363;
    int _366;
    float _356 = 0.0;
    int _358 = -1;
    uint _360 = Fwd_TileLightMask._m0[_318];
    uint _362 = 0u;
    for (;;)
    {
        _366 = _358;
        _361 = _360;
        _363 = _362;
        int _367;
        uint _369;
        uint _370;
        for (;;)
        {
            if (_363 < 8u)
            {
                _367 = int(spvFindLSB(_361 & uint((_366 < 31) ? (~((1 << ((_366 + 1) & 31)) - 1)) : 0)));
                if (_367 >= 0)
                {
                    _359 = _367;
                    break;
                }
                _370 = _363 + 1u;
                _369 = Fwd_TileLightMask._m0[_370 + _318];
                _366 = _367;
                _361 = _369;
                _363 = _370;
                continue;
            }
            else
            {
                _359 = _366;
                break;
            }
        }
        uint _391 = uint(_359) + (_363 * 32u);
        int _394 = int(Fwd_TiledLightsShadeInfo._m0[_391].lightType);
        if ((_359 < 0) || (_394 > 4))
        {
            break;
        }
        if (((_394 == 1) && (_356 < 1.0)) && true)
        {
            float3 _417 = Fwd_TiledLightsShadeInfo._m0[_391].posRad.xyz - (in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _421 = dot(Fwd_TiledLightsShadeInfo._m0[_391].projectorMatrix[0u].xyz, _417);
            float _425 = dot(Fwd_TiledLightsShadeInfo._m0[_391].projectorMatrix[1u].xyz, _417);
            float _429 = dot(Fwd_TiledLightsShadeInfo._m0[_391].projectorMatrix[2u].xyz, _417);
            float3 _430 = float3(_421, _425, _429);
            float3 _541;
            float3 _542;
            float _543;
            if (((abs(_421) < 1.0) && (abs(_425) < 1.0)) && (abs(_429) < 1.0))
            {
                float3 _441 = _430 * _430;
                float3 _442 = _441.yzx;
                float3 _443 = _441.zxy;
                float3 _456 = (_430 * sqrt((float3(1.0) - ((_442 + _443) * 0.5)) + ((_442 * _443) * 0.3333333432674407958984375))) * 1.0;
                float _462 = fast::clamp(fast::clamp(1.0 + dot(_456, -_456), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_391].attenuationParams)[1], 0.0, 1.0);
                float _478 = (1.0 - _356) * (((_462 * _462) * (3.0 - (2.0 * _462))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_391].attenuationParams)[0]);
                float _480 = float(Fwd_TiledLightsShadeInfo._m0[_391].resIndex & 65535u);
                float4 _484 = float4(_194, _480);
                float3 _494 = Fwd_TiledLightsShadeInfo._m0[_391].color.xyz * _478;
                float3 _505 = fast::normalize(reflect(_189, _194));
                float3 _511 = select((_417 + Fwd_TiledLightsShadeInfo._m0[_391].shadowMatrix[0u].xyz) / _505, (_417 + Fwd_TiledLightsShadeInfo._m0[_391].shadowMatrix[1u].xyz) / _505, _505 > float3(0.0));
                float3 _519 = (-_417) + (_505 * precise::min(precise::min(_511.x, _511.y), _511.z));
                float4 _524 = float4(_519, _480);
                _541 = _351 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _524.xyz, uint(rint(_524.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_391].resIndex >> 24u) & 255u), _321))).xyz) * _330).xyz * _494) * _347) * Fwd_TiledLightsShadeInfo._m0[_391].color.w);
                _542 = _354 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _484.xyz, uint(rint(_484.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_391].resIndex >> 16u) & 255u))).xyz).xyz * _494) * _340);
                _543 = _356 + _478;
            }
            else
            {
                _541 = _351;
                _542 = _354;
                _543 = _356;
            }
            _352 = _541;
            _355 = _542;
            _357 = _543;
        }
        else
        {
            _352 = _351;
            _355 = _354;
            _357 = _356;
        }
        _351 = _352;
        _354 = _355;
        _356 = _357;
        _358 = _359;
        _360 = _361;
        _362 = _363;
        continue;
    }
    float3 _547;
    float3 _549;
    _547 = _351;
    _549 = _354;
    uint _545;
    float3 _548;
    float3 _550;
    uint _552;
    int _554;
    uint _544 = _361;
    uint _551 = _363;
    int _553 = _359;
    for (;;)
    {
        if (_553 < 0)
        {
            break;
        }
        uint _569 = uint(_553) + (_551 * 32u);
        int _572 = int(Fwd_TiledLightsShadeInfo._m0[_569].lightType);
        float3 _583 = in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _584 = Fwd_TiledLightsShadeInfo._m0[_569].posRad.xyz - _583;
        float _587 = length(_584);
        if ((true && (_572 > 4)) && (_587 < Fwd_TiledLightsShadeInfo._m0[_569].posRad.w))
        {
            float3 _593 = fast::normalize(_584);
            float _602 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_569].posRad.w - _587) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_569].posRad.w), 0.0, 1.0);
            float _606 = 1.0 + (precise::max(_587 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_569].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_569].attenuationParams)[0]);
            float _609 = (_602 * _602) / (_606 * _606);
            float3 _610 = Fwd_TiledLightsShadeInfo._m0[_569].color.xyz * _609;
            float3 _707;
            bool _708;
            bool _709;
            if (_572 == 6)
            {
                float3 _704;
                bool _705;
                bool _706;
                if (_609 > 0.0)
                {
                    float4 _668 = float4(_583, 1.0) * Fwd_TiledLightsShadeInfo._m0[_569].projectorMatrix;
                    float _669 = _668.w;
                    float2 _672 = _668.xy / float2(_669);
                    float _674 = _672.x;
                    float _675 = _672.y;
                    bool _681 = ((_669 < 0.0) || (precise::min(_674, _675) < 0.0)) || (precise::max(_674, _675) > 1.0);
                    float3 _698;
                    if (_681)
                    {
                        _698 = _610;
                    }
                    else
                    {
                        float3 _692 = float3(_674, _675, float(Fwd_TiledLightsShadeInfo._m0[_569].resIndex & 65535u));
                        _698 = _610 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _692.xy, uint(rint(_692.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_569].resIndex >> 16u) & 255u))).xxx;
                    }
                    _704 = _698;
                    _705 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_569].shadowParams)[0] > 0.0) ? true : false;
                    _706 = _681 ? true : false;
                }
                else
                {
                    _704 = _610;
                    _705 = false;
                    _706 = false;
                }
                _707 = _704;
                _708 = _705;
                _709 = _706;
            }
            else
            {
                bool _615 = _572 == 7;
                bool _657;
                if (_615)
                {
                    float3 _618 = abs(_584);
                    float _619 = _618.x;
                    float _620 = _618.y;
                    float _622 = _618.z;
                    _657 = Fwd_TiledLightsShadeInfo._m0[_569].resIndex != uint((((int(_619 > _620) * int(_619 > _622)) * int(_584.x == _619)) + ((int(_619 <= _620) * int(_620 > _622)) * (2 + int(_584.y == _620)))) + ((int(_619 <= _622) * int(_620 <= _622)) * (4 + int(_584.z == _622))));
                }
                else
                {
                    _657 = false;
                }
                _707 = _610;
                _708 = _615 ? true : false;
                _709 = _657;
            }
            float3 _772;
            float3 _773;
            if (!_709)
            {
                float _724;
                if (_708)
                {
                    uint3 _719 = uint3(int3(_219, _220, int(Fwd_TiledLightsShadeInfo._m0[_569].shadowMaskIndex)));
                    _724 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_719.xy), uint(_719.z), 0u)).x;
                }
                else
                {
                    _724 = 1.0;
                }
                float3 _725 = _707 * _724;
                float _726 = dot(_194, _593);
                float _727 = fast::clamp(_726, 0.0, 1.0);
                float3 _729 = fast::normalize(_235 + _593);
                float _731 = fast::clamp(dot(_194, _729), 0.0, 1.0);
                float _735 = (((_731 * _241) - _731) * _731) + 1.0;
                _772 = _547 + (((mix(PER_MATERIAL.MatSpecColor.xyz, _275, float3(powr(1.0 - fast::clamp(dot(_593, _729), 0.0, 1.0), 5.0))) * ((_241 / (_735 * _735)) * (0.5 / ((_727 * _260) + (_254 * sqrt(((((-_727) * _241) + _727) * _727) + _241)))))) * _727) * _725);
                _773 = _549 + (_725 * ((_207 * fast::clamp(((-_726) + _285) * _288, 0.0, 1.0)) + float3(fast::clamp((_726 + _285) * _288, 0.0, 1.0))).x);
            }
            else
            {
                _772 = _547;
                _773 = _549;
            }
            _548 = _772;
            _550 = _773;
        }
        else
        {
            _548 = _547;
            _550 = _549;
        }
        _545 = _544;
        _552 = _551;
        int _776;
        uint _778;
        uint _779;
        int _775 = _553;
        for (;;)
        {
            if (_552 < 8u)
            {
                _776 = int(spvFindLSB(_545 & uint((_775 < 31) ? (~((1 << ((_775 + 1) & 31)) - 1)) : 0)));
                if (_776 >= 0)
                {
                    _554 = _776;
                    break;
                }
                _779 = _552 + 1u;
                _778 = Fwd_TileLightMask._m0[_779 + _318];
                _775 = _776;
                _545 = _778;
                _552 = _779;
                continue;
            }
            else
            {
                _554 = _775;
                break;
            }
        }
        _544 = _545;
        _547 = _548;
        _549 = _550;
        _551 = _552;
        _553 = _554;
        continue;
    }
    float3 _564 = (_549 * ((PER_MATERIAL.MatDifColor.xyz * _181.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _547;
    float4 _565 = float4(_564.x, _564.y, _564.z, float4(0.0).w);
    _565.w = 1.0;
    out.out_var_SV_Target0 = _565;
    return out;
}

