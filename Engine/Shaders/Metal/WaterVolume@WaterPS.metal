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
    char _m0_pad[464];
    float4 MatSpecColor;
    char _m1_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float4 _0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling;
    float2 _0DetailNormalsScale_1NormalsScale_2_3;
    char _m4_pad[16];
    float4 _0_1EnvCubeScale_2_3NormalsFlatten;
    char _m5_pad[16];
    float3 _0_1_2VertexWaveScale_3;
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

struct anon_cbWaterVolume
{
    float4x4 WorldMatrix;
    float4 OceanParams0;
    float4 OceanParams1;
    float4 vBBoxMin;
    float4 vBBoxMax;
    float4 cFogColorDensity;
    float4 cViewerColorToWaterPlane;
    float4 cFogPlane;
    float4 cPerpDist;
    float4 cFogColorShallowWaterLevel;
    float4 cUnderWaterInScatterConst;
    float4 volFogShadowRange;
    float4 vCausticParams;
};

struct type_CBWaterVolume
{
    anon_cbWaterVolume cbWaterVolume;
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

constant float _111 = {};

struct WaterPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct WaterPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment WaterPS_out WaterPS(WaterPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBWaterVolume& CBWaterVolume [[buffer(2)]], const device type_StructuredBuffer_uint& Water_TileLightMask [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Water_TiledLightsShadeInfo [[buffer(4)]], texturecube_array<float> Water_SpecCubeArray [[texture(0)]], texture2d<float> linearDepthTex [[texture(1)]], texture2d<float> WaterNormalTex [[texture(2)]], texture2d<float> refractionTex [[texture(3)]], sampler aniso16xWrapSState [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]])
{
    WaterPS_out out = {};
    float2 _119 = float2(in.in_var_TEXCOORD1.w);
    float3 _125 = fast::normalize(in.in_var_TEXCOORD2.xyz);
    float4 _127 = in.in_var_TEXCOORD0.xyxy * float4(0.25, 0.25, 1.0, 1.0);
    float4 _132 = WaterNormalTex.sample(aniso16xWrapSState, _127.xy);
    float2 _139 = _125.xy;
    float2 _142 = (_139 * (0.100000001490116119384765625 * _132.w)) + float3((_132 * 0.1500000059604644775390625).xy, _111).xy;
    float4 _148 = WaterNormalTex.sample(aniso16xWrapSState, (_127.zw + _142));
    float2 _158 = _142 + ((_139 * (0.100000001490116119384765625 * _148.w)) + float3((_148 * 0.1500000059604644775390625).xy, _111).xy);
    float4 _176 = (in.in_var_TEXCOORD0.xyxy / float4(PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.y)) * (float4(0.25, 0.25, 1.0, 1.0) * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.y);
    float2 _185 = WaterNormalTex.sample(aniso16xWrapSState, ((((in.in_var_TEXCOORD0.zwzw * 0.5) / float4(PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.y * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.z)) * ((2.0 * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.y) * PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.z)) + _158.xyxy).xy).xy * PER_MATERIAL._0DetailNormalsScale_1NormalsScale_2_3.x;
    float3 _202 = (float3(_185.x, _185.y, float3(0.0, 0.0, 1.0).z) + WaterNormalTex.sample(aniso16xWrapSState, (_176.xy + _158)).xyz) + WaterNormalTex.sample(aniso16xWrapSState, (_176.zw + _158)).xyz;
    float2 _206 = _202.xy * PER_MATERIAL._0DetailNormalsScale_1NormalsScale_2_3.y;
    float3 _210 = fast::normalize(float3(_206.x, _206.y, _202.z));
    float2 _216 = ((in.in_var_TEXCOORD1.xy / _119) * in.in_var_TEXCOORD1.w).xy / _119;
    float2 _220 = _216 * CBPerViewGlobal.CV_ScreenSize.xy;
    float _232 = linearDepthTex.read(uint2(int3(int(_220.x), int(_220.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y;
    float _237 = fast::clamp(PER_MATERIAL._0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling.x * (_232 - in.in_var_TEXCOORD1.w), 0.0, 1.0);
    float2 _250 = (((_210.xy * PER_MATERIAL._0_1EnvCubeScale_2_3NormalsFlatten.w) * _237) * in.in_var_TEXCOORD1.z) * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float2 _252 = (_216 + _250) * CBPerViewGlobal.CV_ScreenSize.xy;
    float3 _263 = float3(linearDepthTex.read(uint2(int3(int(_252.x), int(_252.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y);
    float3 _266 = float3(in.in_var_TEXCOORD1.www < _263);
    float4 _276 = refractionTex.sample(ssMaterialTrilinearClamp, (_216 + (_250 * _266.x)));
    uint2 _289 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
    uint _291 = _289.x;
    uint _302 = ((uint(_216.y * float(_289.y)) * _291) + uint(_216.x * float(_291))) * 8u;
    float3 _305 = fast::normalize(in.in_var_TEXCOORD3.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
    float _307 = 6.0 - (PER_MATERIAL.MatSpecColor.w * 6.0);
    float3 _309;
    _309 = float3(0.0);
    float3 _310;
    float _313;
    int _315;
    uint _317;
    uint _319;
    int _322;
    float _312 = 0.0;
    int _314 = -1;
    uint _316 = Water_TileLightMask._m0[_302];
    uint _318 = 0u;
    for (;;)
    {
        _322 = _314;
        _317 = _316;
        _319 = _318;
        int _323;
        uint _325;
        uint _326;
        for (;;)
        {
            if (_319 < 8u)
            {
                _323 = int(spvFindLSB(_317 & uint((_322 < 31) ? (~((1 << ((_322 + 1) & 31)) - 1)) : 0)));
                if (_323 >= 0)
                {
                    _315 = _323;
                    break;
                }
                _326 = _319 + 1u;
                _325 = Water_TileLightMask._m0[_326 + _302];
                _322 = _323;
                _317 = _325;
                _319 = _326;
                continue;
            }
            else
            {
                _315 = _322;
                break;
            }
        }
        if (_315 < 0)
        {
            break;
        }
        uint _348 = uint(_315);
        if ((Water_TiledLightsShadeInfo._m0[_348].lightType == 1u) && (_312 < 1.0))
        {
            float3 _374 = Water_TiledLightsShadeInfo._m0[_348].posRad.xyz - in.in_var_TEXCOORD3.xyz;
            float _377 = dot(Water_TiledLightsShadeInfo._m0[_348].projectorMatrix[0].xyz, _374);
            float _380 = dot(Water_TiledLightsShadeInfo._m0[_348].projectorMatrix[1].xyz, _374);
            float _383 = dot(Water_TiledLightsShadeInfo._m0[_348].projectorMatrix[2].xyz, _374);
            float3 _384 = float3(_377, _380, _383);
            float3 _464;
            float _465;
            if (((abs(_377) < 1.0) && (abs(_380) < 1.0)) && (abs(_383) < 1.0))
            {
                float3 _395 = _384 * _384;
                float3 _396 = _395.yzx;
                float3 _397 = _395.zxy;
                float3 _407 = (_384 * sqrt((float3(1.0) - ((_396 + _397) * 0.5)) + ((_396 * _397) * 0.3333333432674407958984375))) * 1.0;
                float _413 = fast::clamp(fast::clamp(1.0 + dot(_407, -_407), 0.0, 1.0) / Water_TiledLightsShadeInfo._m0[_348].attenuationParams.y, 0.0, 1.0);
                float _421 = (1.0 - _312) * (((_413 * _413) * (3.0 - (2.0 * _413))) * Water_TiledLightsShadeInfo._m0[_348].attenuationParams.x);
                float3 _430 = fast::normalize(reflect(_305, _210));
                float3 _436 = select((_374 + Water_TiledLightsShadeInfo._m0[_348].shadowMatrix[0].xyz) / _430, (_374 + Water_TiledLightsShadeInfo._m0[_348].shadowMatrix[1].xyz) / _430, _430 > float3(0.0));
                float4 _451 = float4((-_374) + (_430 * precise::min(precise::min(_436.x, _436.y), _436.z)), float(Water_TiledLightsShadeInfo._m0[_348].resIndex & 65535u));
                _464 = _309 + (((Water_SpecCubeArray.sample(ssMaterialTrilinearClamp, _451.xyz, uint(rint(_451.w)), level(precise::max(float((Water_TiledLightsShadeInfo._m0[_348].resIndex >> 24u) & 255u), _307))).xyz * Water_TiledLightsShadeInfo._m0[_348].color.xyz) * Water_TiledLightsShadeInfo._m0[_348].color.w) * _421);
                _465 = _312 + _421;
            }
            else
            {
                _464 = _309;
                _465 = _312;
            }
            _310 = _464;
            _313 = _465;
        }
        else
        {
            if (Water_TiledLightsShadeInfo._m0[_348].lightType > 1u)
            {
                break;
            }
            _310 = _309;
            _313 = _312;
        }
        _309 = _310;
        _312 = _313;
        _314 = _315;
        _316 = _317;
        _318 = _319;
        continue;
    }
    float3 _493 = mix(mix(CBWaterVolume.cbWaterVolume.cFogColorDensity.xyz, _276.xyz, float3(fast::clamp(exp2(((-CBWaterVolume.cbWaterVolume.cFogColorDensity.w) * precise::max(mix(float3(_232), _263, _266).x - dot(in.in_var_TEXCOORD2.xyz, CBPerViewGlobal.CV_CameraFrontVector.xyz), 0.0)) / dot(_125, CBPerViewGlobal.CV_CameraFrontVector.xyz)), 0.0, 1.0))), _309, float3(fast::clamp(0.0500000007450580596923828125 + (0.949999988079071044921875 * powr(1.0 - (dot(_125, _210) * in.in_var_TEXCOORD2.w), 5.0)), 0.0, 1.0) * (_237 * fast::clamp(in.in_var_TEXCOORD1.w - 0.3300000131130218505859375, 0.0, 1.0)))) * 1.0;
    out.out_var_SV_Target0 = float4(_493.x, _493.y, _493.z, float4(1.0).w);
    return out;
}

