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
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float4 _167 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _169 = PER_MATERIAL.MatSpecColor.w * _167.x;
    float4 _176 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _182 = fast::normalize(in.in_var_TEXCOORD1.xyz);
    float3 _187 = fast::normalize(fast::normalize(cross(fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07)), fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07))) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) - (_182 * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x));
    float4 _193 = opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _200 = PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * _193.x, 0.0, 1.0);
    float2 _205 = in.in_var_TEXCOORD2.xy / float2(in.in_var_TEXCOORD2.w);
    float2 _209 = _205 * CBPerViewGlobal.CV_ScreenSize.xy;
    int _212 = int(_209.x);
    int _213 = int(_209.y);
    int3 _215 = int4(_212, _213, 0, 0).xyz;
    float3 _226 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_215.xy), uint(_215.z), 0).x);
    float3 _228 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _229 = dot(_187, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _230 = fast::clamp(_229, 0.0, 1.0);
    float _231 = 1.0 - _169;
    float _233 = precise::max(_231 * _231, 0.001000000047497451305389404296875);
    float _234 = _233 * _233;
    float3 _236 = fast::normalize(_228 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _238 = fast::clamp(dot(_187, _236), 0.0, 1.0);
    float _242 = (((_238 * _234) - _238) * _238) + 1.0;
    float _246 = abs(dot(_187, _228));
    float _247 = _246 + 9.9999997473787516355514526367188e-06;
    float _253 = sqrt((((((-9.9999997473787516355514526367188e-06) - _246) * _234) + _247) * _247) + _234);
    float3 _268 = float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
    float _278 = mix(0.0, 0.5, dot(_200, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float _279 = 1.0 + _278;
    float _281 = 1.0 / (_279 * _279);
    uint2 _298 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _300 = _298.x;
    uint _311 = ((uint(_205.y * float(_298.y)) * _300) + uint(_205.x * float(_300))) * 8u;
    float _314 = 6.0 - (_169 * 6.0);
    float _316 = fast::clamp(dot(-_182, _187), 0.0, 1.0);
    float4 _320 = Fwd_EnvironmentBRDF.sample(ssFwdBilinearWrap, float2(_316, _169), level(0.0));
    float3 _323 = mix(_320.xxx, _320.yyy, PER_MATERIAL.MatSpecColor.xyz);
    float4 _326 = Fwd_RandomRotations.read(uint2(uint2(_209)), 0u);
    float _327 = _326.w;
    float _329 = fast::clamp(1.0 - _327, 0.0, 1.0);
    float _332 = fast::clamp(1.0 - (_327 * 1.5), 0.0, 1.0);
    float _333 = _329 * _329;
    float _335 = precise::max(_332 * _332, 0.300000011920928955078125);
    float _340 = fast::clamp((powr(_316 + _335, _169) - 1.0) + _335, 0.0, 1.0);
    uint4 _342 = Fwd_TileLightMask.read(uint(_311));
    uint _343 = _342.x;
    float3 _345;
    float3 _348;
    _345 = ((mix(PER_MATERIAL.MatSpecColor.xyz, _268, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _236), 0.0, 1.0), 5.0))) * ((_234 / (_242 * _242)) * (0.5 / ((_230 * _253) + (_247 * sqrt(((((-_230) * _234) + _230) * _230) + _234)))))) * _230) * _226;
    _348 = _226 * ((_200 * fast::clamp(((-_229) + _278) * _281, 0.0, 1.0)) + float3(fast::clamp((_229 + _278) * _281, 0.0, 1.0))).x;
    float3 _346;
    float3 _349;
    float _351;
    int _353;
    uint _355;
    uint _357;
    int _360;
    float _350 = 0.0;
    int _352 = -1;
    uint _354 = _343;
    uint _356 = 0u;
    for (;;)
    {
        _360 = _352;
        _355 = _354;
        _357 = _356;
        int _361;
        uint _363;
        uint _364;
        for (;;)
        {
            if (_357 < 8u)
            {
                _361 = int(spvFindLSB(_355 & uint((_360 < 31) ? (~((1 << ((_360 + 1) & 31)) - 1)) : 0)));
                if (_361 >= 0)
                {
                    _353 = _361;
                    break;
                }
                _364 = _357 + 1u;
                _363 = Fwd_TileLightMask.read(uint((_364 + _311))).x;
                _360 = _361;
                _355 = _363;
                _357 = _364;
                continue;
            }
            else
            {
                _353 = _360;
                break;
            }
        }
        uint _386 = uint(_353) + (_357 * 32u);
        int _389 = int(Fwd_TiledLightsShadeInfo._m0[_386].lightType);
        if ((_353 < 0) || (_389 > 4))
        {
            break;
        }
        if (((_389 == 1) && (_350 < 1.0)) && true)
        {
            float3 _412 = Fwd_TiledLightsShadeInfo._m0[_386].posRad.xyz - (in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
            float _416 = dot(Fwd_TiledLightsShadeInfo._m0[_386].projectorMatrix[0u].xyz, _412);
            float _420 = dot(Fwd_TiledLightsShadeInfo._m0[_386].projectorMatrix[1u].xyz, _412);
            float _424 = dot(Fwd_TiledLightsShadeInfo._m0[_386].projectorMatrix[2u].xyz, _412);
            float3 _425 = float3(_416, _420, _424);
            float3 _536;
            float3 _537;
            float _538;
            if (((abs(_416) < 1.0) && (abs(_420) < 1.0)) && (abs(_424) < 1.0))
            {
                float3 _436 = _425 * _425;
                float3 _437 = _436.yzx;
                float3 _438 = _436.zxy;
                float3 _451 = (_425 * sqrt((float3(1.0) - ((_437 + _438) * 0.5)) + ((_437 * _438) * 0.3333333432674407958984375))) * 1.0;
                float _457 = fast::clamp(fast::clamp(1.0 + dot(_451, -_451), 0.0, 1.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_386].attenuationParams)[1], 0.0, 1.0);
                float _473 = (1.0 - _350) * (((_457 * _457) * (3.0 - (2.0 * _457))) * ((device float*)&Fwd_TiledLightsShadeInfo._m0[_386].attenuationParams)[0]);
                float _475 = float(Fwd_TiledLightsShadeInfo._m0[_386].resIndex & 65535u);
                float4 _479 = float4(_187, _475);
                float3 _489 = Fwd_TiledLightsShadeInfo._m0[_386].color.xyz * _473;
                float3 _500 = fast::normalize(reflect(_182, _187));
                float3 _506 = select((_412 + Fwd_TiledLightsShadeInfo._m0[_386].shadowMatrix[0u].xyz) / _500, (_412 + Fwd_TiledLightsShadeInfo._m0[_386].shadowMatrix[1u].xyz) / _500, _500 > float3(0.0));
                float4 _519 = float4((-_412) + (_500 * precise::min(precise::min(_506.x, _506.y), _506.z)), _475);
                _536 = _345 + ((((float3(Fwd_SpecCubeArray.sample(ssFwdBilinearWrap, _519.xyz, uint(rint(_519.w)), level(precise::max(float((Fwd_TiledLightsShadeInfo._m0[_386].resIndex >> 24u) & 255u), _314))).xyz) * _323).xyz * _489) * _340) * Fwd_TiledLightsShadeInfo._m0[_386].color.w);
                _537 = _348 + ((float3(Fwd_DiffuseCubeArray.sample(ssFwdBilinearWrap, _479.xyz, uint(rint(_479.w)), level(float((Fwd_TiledLightsShadeInfo._m0[_386].resIndex >> 16u) & 255u))).xyz).xyz * _489) * _333);
                _538 = _350 + _473;
            }
            else
            {
                _536 = _345;
                _537 = _348;
                _538 = _350;
            }
            _346 = _536;
            _349 = _537;
            _351 = _538;
        }
        else
        {
            _346 = _345;
            _349 = _348;
            _351 = _350;
        }
        _345 = _346;
        _348 = _349;
        _350 = _351;
        _352 = _353;
        _354 = _355;
        _356 = _357;
        continue;
    }
    float3 _542;
    float3 _544;
    _542 = _345;
    _544 = _348;
    uint _540;
    float3 _543;
    float3 _545;
    uint _547;
    int _549;
    uint _539 = _355;
    uint _546 = _357;
    int _548 = _353;
    for (;;)
    {
        if (_548 < 0)
        {
            break;
        }
        uint _564 = uint(_548) + (_546 * 32u);
        int _567 = int(Fwd_TiledLightsShadeInfo._m0[_564].lightType);
        float3 _578 = in.in_var_TEXCOORD1.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
        float3 _579 = Fwd_TiledLightsShadeInfo._m0[_564].posRad.xyz - _578;
        float _582 = length(_579);
        if ((true && (_567 > 4)) && (_582 < Fwd_TiledLightsShadeInfo._m0[_564].posRad.w))
        {
            float3 _588 = fast::normalize(_579);
            float _597 = fast::clamp((Fwd_TiledLightsShadeInfo._m0[_564].posRad.w - _582) * (5.0 / Fwd_TiledLightsShadeInfo._m0[_564].posRad.w), 0.0, 1.0);
            float _601 = 1.0 + (precise::max(_582 - ((device float*)&Fwd_TiledLightsShadeInfo._m0[_564].attenuationParams)[0], 0.0) / ((device float*)&Fwd_TiledLightsShadeInfo._m0[_564].attenuationParams)[0]);
            float _604 = (_597 * _597) / (_601 * _601);
            float3 _605 = Fwd_TiledLightsShadeInfo._m0[_564].color.xyz * _604;
            float3 _702;
            bool _703;
            bool _704;
            if (_567 == 6)
            {
                float3 _699;
                bool _700;
                bool _701;
                if (_604 > 0.0)
                {
                    float4 _663 = float4(_578, 1.0) * Fwd_TiledLightsShadeInfo._m0[_564].projectorMatrix;
                    float _664 = _663.w;
                    float2 _667 = _663.xy / float2(_664);
                    float _669 = _667.x;
                    float _670 = _667.y;
                    bool _676 = ((_664 < 0.0) || (precise::min(_669, _670) < 0.0)) || (precise::max(_669, _670) > 1.0);
                    float3 _693;
                    if (_676)
                    {
                        _693 = _605;
                    }
                    else
                    {
                        float3 _687 = float3(_669, _670, float(Fwd_TiledLightsShadeInfo._m0[_564].resIndex & 65535u));
                        _693 = _605 * Fwd_SpotTexArray.sample(ssFwdBilinearWrap, _687.xy, uint(rint(_687.z)), level(float((Fwd_TiledLightsShadeInfo._m0[_564].resIndex >> 16u) & 255u))).xxx;
                    }
                    _699 = _693;
                    _700 = (((device float*)&Fwd_TiledLightsShadeInfo._m0[_564].shadowParams)[0] > 0.0) ? true : false;
                    _701 = _676 ? true : false;
                }
                else
                {
                    _699 = _605;
                    _700 = false;
                    _701 = false;
                }
                _702 = _699;
                _703 = _700;
                _704 = _701;
            }
            else
            {
                bool _610 = _567 == 7;
                bool _652;
                if (_610)
                {
                    float3 _613 = abs(_579);
                    float _614 = _613.x;
                    float _615 = _613.y;
                    float _617 = _613.z;
                    _652 = Fwd_TiledLightsShadeInfo._m0[_564].resIndex != uint((((int(_614 > _615) * int(_614 > _617)) * int(_579.x == _614)) + ((int(_614 <= _615) * int(_615 > _617)) * (2 + int(_579.y == _615)))) + ((int(_614 <= _617) * int(_615 <= _617)) * (4 + int(_579.z == _617))));
                }
                else
                {
                    _652 = false;
                }
                _702 = _605;
                _703 = _610 ? true : false;
                _704 = _652;
            }
            float3 _767;
            float3 _768;
            if (!_704)
            {
                float _719;
                if (_703)
                {
                    uint3 _714 = uint3(int3(_212, _213, int(Fwd_TiledLightsShadeInfo._m0[_564].shadowMaskIndex)));
                    _719 = (float4(1.0) - Fwd_SunShadowMask.read(uint2(_714.xy), uint(_714.z), 0u)).x;
                }
                else
                {
                    _719 = 1.0;
                }
                float3 _720 = _702 * _719;
                float _721 = dot(_187, _588);
                float _722 = fast::clamp(_721, 0.0, 1.0);
                float3 _724 = fast::normalize(_228 + _588);
                float _726 = fast::clamp(dot(_187, _724), 0.0, 1.0);
                float _730 = (((_726 * _234) - _726) * _726) + 1.0;
                _767 = _542 + (((mix(PER_MATERIAL.MatSpecColor.xyz, _268, float3(powr(1.0 - fast::clamp(dot(_588, _724), 0.0, 1.0), 5.0))) * ((_234 / (_730 * _730)) * (0.5 / ((_722 * _253) + (_247 * sqrt(((((-_722) * _234) + _722) * _722) + _234)))))) * _722) * _720);
                _768 = _544 + (_720 * ((_200 * fast::clamp(((-_721) + _278) * _281, 0.0, 1.0)) + float3(fast::clamp((_721 + _278) * _281, 0.0, 1.0))).x);
            }
            else
            {
                _767 = _542;
                _768 = _544;
            }
            _543 = _767;
            _545 = _768;
        }
        else
        {
            _543 = _542;
            _545 = _544;
        }
        _540 = _539;
        _547 = _546;
        int _771;
        uint _773;
        uint _774;
        int _770 = _548;
        for (;;)
        {
            if (_547 < 8u)
            {
                _771 = int(spvFindLSB(_540 & uint((_770 < 31) ? (~((1 << ((_770 + 1) & 31)) - 1)) : 0)));
                if (_771 >= 0)
                {
                    _549 = _771;
                    break;
                }
                _774 = _547 + 1u;
                _773 = Fwd_TileLightMask.read(uint((_774 + _311))).x;
                _770 = _771;
                _540 = _773;
                _547 = _774;
                continue;
            }
            else
            {
                _549 = _770;
                break;
            }
        }
        _539 = _540;
        _542 = _543;
        _544 = _545;
        _546 = _547;
        _548 = _549;
        continue;
    }
    float3 _559 = (_544 * ((PER_MATERIAL.MatDifColor.xyz * _176.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + _542;
    float4 _560 = float4(_559.x, _559.y, _559.z, float4(0.0).w);
    _560.w = 1.0;
    out.out_var_SV_Target0 = _560;
    return out;
}

