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

struct LightingMobilePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct LightingMobilePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment LightingMobilePS_out LightingMobilePS(LightingMobilePS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], const device type_StructuredBuffer_uint& TileLightMask [[buffer(1)]], const device type_StructuredBuffer_STiledLightShadeInfo& TiledLightsShadeInfo [[buffer(2)]], texture2d_array<float> SpotTexArray [[texture(0)]], texture2d<float> GBufferB [[texture(1)]], texture2d<float> GBufferC [[texture(2)]], texture2d<float> GBufferA [[texture(3)]], texturecube<float> EnvProbeSpecular [[texture(4)]], texture2d<float> DepthTex [[texture(5)]], texturecube<float> EnvProbeDiffuse [[texture(6)]], sampler ssTrilinearClamp [[sampler(0)]])
{
    LightingMobilePS_out out = {};
    float4 _442;
    do
    {
        uint2 _118 = uint2(int2(in.in_var_TEXCOORD0.xy * CBPerViewGlobal.CV_ScreenSize.xy));
        float4 _120 = DepthTex.read(uint2(_118), 0u);
        float _121 = _120.x;
        if (_121 == 0.0)
        {
            _442 = float4(0.0);
            break;
        }
        float3 _132 = in.in_var_TEXCOORD1.xyz * (CBPerViewGlobal.CV_ProjRatio.y / (_121 - CBPerViewGlobal.CV_ProjRatio.x));
        float4 _134 = GBufferA.read(uint2(_118), 0u);
        float4 _138 = GBufferC.read(uint2(_118), 0u);
        float3 _146 = fast::normalize((_134.xyz * 2.0) - float3(1.0));
        float3 _147 = GBufferB.read(uint2(_118), 0u).xyz;
        float3 _157 = float3(_138.y, (_138.z * 2.007874011993408203125) - 1.0, (_138.w * 2.007874011993408203125) - 1.0);
        float3 _162;
        if (!(int(floor(_134.w * 3.99609375)) == 0))
        {
            _162 = float3(_157.x, float2(0.0).x, float2(0.0).y);
        }
        else
        {
            _162 = _157;
        }
        float3 _171 = float3(_162.x + (1.401999950408935546875 * _162.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _162), _162.x + (1.77199995517730712890625 * _162.y));
        float3 _172 = _171 * _171;
        float _173 = _138.x;
        float3 _175 = fast::normalize(-_132);
        float _216 = fast::clamp(dot(_146, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
        float _222 = 1.0 - _173;
        float _224 = precise::max(_222 * _222, 0.001000000047497451305389404296875);
        float _225 = _224 * _224;
        float3 _227 = fast::normalize(_175 + CBPerViewGlobal.CV_SunLightDir.xyz);
        float _229 = fast::clamp(dot(_146, _227), 0.0, 1.0);
        float _233 = (((_229 * _225) - _229) * _229) + 1.0;
        float _237 = abs(dot(_146, _175));
        float _238 = _237 + 9.9999997473787516355514526367188e-06;
        float _244 = sqrt((((((-9.9999997473787516355514526367188e-06) - _237) * _225) + _238) * _238) + _225);
        float3 _259 = float3(fast::clamp(dot(_172, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0));
        uint2 _275 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _278 = _275.x;
        uint _290 = ((uint(in.in_var_TEXCOORD0.y * float(_275.y)) * _278) + uint(in.in_var_TEXCOORD0.x * float(_278))) * 8u;
        float3 _294;
        float3 _297;
        _294 = (float3(EnvProbeSpecular.sample(ssTrilinearClamp, reflect(fast::normalize(_132), _146), level(6.0 - (_173 * 6.0))).xyz) * mix(_172, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_175, _146), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _173))))) + ((((mix(_172, _259, float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _227), 0.0, 1.0), 5.0))) * ((_225 / (_233 * _233)) * (0.5 / ((_216 * _244) + (_238 * sqrt(((((-_216) * _225) + _216) * _216) + _225)))))) * _216) * CBPerViewGlobal.CV_SunColor.xyz) * CBPerViewGlobal.CV_SunColor.w);
        _297 = float3(EnvProbeDiffuse.sample(ssTrilinearClamp, float4(_146, 0.0).xyz, level(0.0)).xyz) + (CBPerViewGlobal.CV_SunColor.xyz * _216);
        int _300;
        float3 _295;
        float3 _298;
        int _299 = -1;
        for (;;)
        {
            _300 = int(spvFindLSB(TileLightMask._m0[_290] & uint((_299 < 31) ? (~((1 << ((_299 + 1) & 31)) - 1)) : 0)));
            if (_300 < 0)
            {
                break;
            }
            uint _321 = uint(_300);
            if (TiledLightsShadeInfo._m0[_321].lightType >= 5u)
            {
                float3 _346 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
                float3 _348 = (TiledLightsShadeInfo._m0[_321].posRad.xyz - _346) - _132;
                float _350 = length(_348);
                float _356 = fast::clamp((TiledLightsShadeInfo._m0[_321].posRad.w - _350) * (5.0 / TiledLightsShadeInfo._m0[_321].posRad.w), 0.0, 1.0);
                float _360 = 1.0 + (precise::max(_350 - TiledLightsShadeInfo._m0[_321].attenuationParams.x, 0.0) / TiledLightsShadeInfo._m0[_321].attenuationParams.x);
                float3 _364 = TiledLightsShadeInfo._m0[_321].color.xyz * ((_356 * _356) / (_360 * _360));
                float3 _403;
                if (TiledLightsShadeInfo._m0[_321].lightType == 6u)
                {
                    float4 _373 = float4(_132 + _346, 1.0) * TiledLightsShadeInfo._m0[_321].projectorMatrix;
                    float _374 = _373.w;
                    float2 _377 = _373.xy / float2(_374);
                    float _379 = _377.x;
                    float _380 = _377.y;
                    float3 _402;
                    if (((_374 < 0.0) || (precise::min(_379, _380) < 0.0)) || (precise::max(_379, _380) > 1.0))
                    {
                        _402 = float3(0.0);
                    }
                    else
                    {
                        float3 _396 = float3(_379, _380, float(TiledLightsShadeInfo._m0[_321].resIndex & 65535u));
                        _402 = _364 * SpotTexArray.sample(ssTrilinearClamp, _396.xy, uint(rint(_396.z)), level(float((TiledLightsShadeInfo._m0[_321].resIndex >> 16u) & 255u))).xxx;
                    }
                    _403 = _402;
                }
                else
                {
                    _403 = _364;
                }
                float3 _404 = fast::normalize(_348);
                float _406 = fast::clamp(dot(_146, _404), 0.0, 1.0);
                float3 _410 = fast::normalize(_175 + _404);
                float _412 = fast::clamp(dot(_146, _410), 0.0, 1.0);
                float _416 = (((_412 * _225) - _412) * _412) + 1.0;
                _295 = _294 + ((((mix(_172, _259, float3(powr(1.0 - fast::clamp(dot(_404, _410), 0.0, 1.0), 5.0))) * ((_225 / (_416 * _416)) * (0.5 / ((_406 * _244) + (_238 * sqrt(((((-_406) * _225) + _406) * _406) + _225)))))) * _406) * _403) * TiledLightsShadeInfo._m0[_321].color.w);
                _298 = _297 + (_403 * _406);
            }
            else
            {
                _295 = _294;
                _298 = _297;
            }
            _294 = _295;
            _297 = _298;
            _299 = _300;
            continue;
        }
        _442 = float4(_294 + (_297 * (_147 * _147)), 1.0);
        break;
    } while(false);
    out.out_var_SV_Target0 = _442;
    return out;
}

