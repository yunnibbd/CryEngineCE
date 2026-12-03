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
    char _m0_pad[608];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m1_pad[48];
    float4 _0SoftIntersectionFactor_1Tilling_2DetailTilling_3RainTilling;
    float3 _0DetailNormalsScale_1NormalsScale_2WaterFlowSpeed_3;
    float4 _0_1_2GlossMapTilling_3GlossMapScale;
    float4 _0GlossMapBias_1EnvCubeScale_2GlossMapExponent_3NormalsFlatten;
    char _m5_pad[16];
    float3 _0_1_2VertexWaveScale_3;
    float4 _0_1ssrBorderSizeY_2ssrBorderSizeZ_3ssrBorderFadeExponent;
    float3 _0ssrDistanceAtt_1ssrSamplingAtt_2ssrBGMultiplier_3;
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

struct anon_cbPerPassWater
{
    float4x4 viewProjPrev;
    float4x4 reprojectToPrev;
    float4x4 causticViewProjMatr;
    float4 waterRippleLookup;
    float4 ssrParams;
};

struct anon_cbFog
{
    float4 vfParams;
    float4 vfRampParams;
    float4 vfSunDir;
    packed_float3 vfColGradBase;
    float padding0;
    packed_float3 vfColGradDelta;
    float padding1;
    float4 vfColGradParams;
    float4 vfColGradRadial;
};

struct anon_cbVolFogShadow
{
    float4 volFogShadowDarkening;
    float4 volFogShadowDarkeningSunAmb;
};

struct anon_cbVoxVolFog
{
    float4 vfSamplingParams;
    float4 vfDistributionParams;
    float4 vfScatteringParams;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 vfScatteringSecondaryColor;
    float4 vfHeightDensityParams;
    float4 vfHeightDensityRampParams;
    float4 vfDistanceParams;
    float4 vfGlobalEnvProbeParams0;
    float4 vfGlobalEnvProbeParams1;
};

struct anon_cbShadowSampling
{
    float4x4 TexGen0;
    float4x4 TexGen1;
    float4x4 TexGen2;
    float4x4 TexGen3;
    float4 vInvShadowMapSize;
    float4 fDepthTestBias;
    float4 fOneDivFarDist;
    float4 fKernelRadius;
    float4 CloudShadowParams;
    float4 CloudShadowAnimParams;
    float4 irreg_kernel_2d[8];
};

struct type_CBPerPassWater
{
    anon_cbPerPassWater cbPerPassWater;
    anon_cbFog cbFog;
    anon_cbVolFogShadow cbVolFogShadow;
    anon_cbVoxVolFog cbVoxVolFog;
    anon_cbShadowSampling cbShadowSampling;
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

constant float4 _121 = {};
constant float4 _127 = {};

struct WaterReflPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct WaterReflPS_in
{
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment WaterReflPS_out WaterReflPS(WaterReflPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassWater& CBPerPassWater [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Water_TiledLightsShadeInfo [[buffer(3)]], texturecube_array<float> Water_SpecCubeArray [[texture(0)]], texture2d<float> linearDepthScaledTex [[texture(1)]], texture2d<float> reflectionPrevTex [[texture(2)]], texture_buffer<uint> Water_TileLightMask [[texture(3)]], sampler ssLinearMirrorX [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    WaterReflPS_out out = {};
    float _137 = in.in_var_TEXCOORD1.w * CBPerViewGlobal.CV_NearFarClipDist.w;
    float2 _140 = in.in_var_TEXCOORD1.xy / float2(in.in_var_TEXCOORD1.w);
    if ((linearDepthScaledTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0).x - _137) < 0.0)
    {
        discard_fragment();
    }
    float3 _201;
    float _202;
    float _205;
    float3 _178 = fast::normalize(in.in_var_TEXCOORD3.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
    float3 _179 = float4(mix(float3(0.0, 0.0, 1.0), float3(0.0, 0.0, 1.0), float3(PER_MATERIAL._0GlossMapBias_1EnvCubeScale_2GlossMapExponent_3NormalsFlatten.w)), 1.0).xyz;
    float _183 = CBPerPassWater.cbPerPassWater.ssrParams.z * PER_MATERIAL._0ssrDistanceAtt_1ssrSamplingAtt_2ssrBGMultiplier_3.x;
    float3 _193 = float3(0.0, PER_MATERIAL._0_1ssrBorderSizeY_2ssrBorderSizeZ_3ssrBorderFadeExponent.y, 1.0);
    float _527;
    float4 _528;
    do
    {
        _201 = fast::normalize(reflect(_178, _179));
        _202 = CBPerViewGlobal.CV_NearFarClipDist.y;
        float _203 = (_183 * PER_MATERIAL._0_1ssrBorderSizeY_2ssrBorderSizeZ_3ssrBorderFadeExponent.z) * _202;
        _205 = (1.0 - _137) * _202;
        float3 _210 = -CBPerViewGlobal.CV_FrustumPlaneEquation[2].xyz;
        float _213 = dot(_201, _210);
        float _223;
        if (!(_213 >= 0.0))
        {
            float _220 = dot((_210 * CBPerViewGlobal.CV_FrustumPlaneEquation[2].w) - in.in_var_TEXCOORD3.xyz, _210) / _213;
            _223 = (_205 > _220) ? _220 : _205;
        }
        else
        {
            _223 = _205;
        }
        float3 _226 = -CBPerViewGlobal.CV_FrustumPlaneEquation[3].xyz;
        float _229 = dot(_201, _226);
        float _239;
        if (!(_229 >= 0.0))
        {
            float _236 = dot((_226 * CBPerViewGlobal.CV_FrustumPlaneEquation[3].w) - in.in_var_TEXCOORD3.xyz, _226) / _229;
            _239 = (_223 > _236) ? _236 : _223;
        }
        else
        {
            _239 = _223;
        }
        float _240 = precise::min(_239, _203);
        float3 _241 = _201 * _240;
        float _244 = fast::clamp(dot(_178, _241) + 0.5, 0.0, 1.0);
        if (_244 < 0.00999999977648258209228515625)
        {
            _527 = 0.0;
            _528 = float4(0.0);
            break;
        }
        float4 _254 = float4(in.in_var_TEXCOORD3.xyz, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
        float4 _260 = float4(in.in_var_TEXCOORD3.xyz + _241, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
        float _262 = _260.w;
        float _266 = _254.w;
        float2 _269 = (_260.xy / float2(_262)) - (_254.xy / float2(_266));
        float4 _270 = _254;
        _270.z = _137;
        float4 _277 = _260;
        _277.z = CBPerViewGlobal.CV_ProjRatio.y / ((_260.z / _262) - CBPerViewGlobal.CV_ProjRatio.x);
        float2 _287 = float2(CBPerViewGlobal.CV_HPosScale.xy);
        float2 _288 = ((_270.xy * float2(0.5, -0.5)) + float2(0.5 * _266)) * _287;
        float4 _289 = float4(_288.x, _288.y, _270.z, _270.w);
        float2 _295 = ((_277.xy * float2(0.5, -0.5)) + float2(0.5 * _262)) * _287;
        float4 _297 = float4(_295.x, _295.y, _277.z, _277.w) - _289;
        int _306 = int(4.0 + precise::max(0.0, ceil(float(int(CBPerPassWater.cbPerPassWater.ssrParams.w * PER_MATERIAL._0ssrDistanceAtt_1ssrSamplingAtt_2ssrBGMultiplier_3.y)) * sqrt(_240 / _203))));
        float _308 = 1.0 / float(_306);
        float _309 = 1.0 / _202;
        bool _310 = _137 < _309;
        float _313;
        float _316;
        float _356;
        float _312 = 1.0;
        float _315 = 1.0;
        float _317 = _308;
        int _319 = 0;
        for (;;)
        {
            if (_319 < _306)
            {
                float _324 = powr(_317, 2.0);
                float4 _326 = _289 + (_297 * _324);
                float4 _333 = linearDepthScaledTex.sample(ssLinearMirrorX, (_326.xy / float2(_326.w)).xy);
                float _334 = _333.y;
                float _337 = (_334 - _326.z) * _202;
                if ((!_310) && (_334 < _309))
                {
                    _313 = _312;
                    _316 = _315;
                    int _320 = _319 + 1;
                    float _318 = _317 + _308;
                    _312 = _313;
                    _315 = _316;
                    _317 = _318;
                    _319 = _320;
                    continue;
                }
                if (_337 < 0.0)
                {
                    _356 = _324;
                    break;
                }
                float _347 = _337 / (_324 * _240);
                float _354;
                float _355;
                if (_347 < 0.00999999977648258209228515625)
                {
                    bool _351 = _315 > _347;
                    _354 = _351 ? _324 : _312;
                    _355 = _351 ? _347 : _315;
                }
                else
                {
                    _354 = _312;
                    _355 = _315;
                }
                _313 = _354;
                _316 = _355;
                int _320 = _319 + 1;
                float _318 = _317 + _308;
                _312 = _313;
                _315 = _316;
                _317 = _318;
                _319 = _320;
                continue;
            }
            else
            {
                _356 = _312;
                break;
            }
        }
        float4 _525;
        float _526;
        if (_356 < 1.0)
        {
            float4 _361 = _289 + (_297 * _356);
            float2 _368 = (_361.xy / float2(_361.w)).xy * CBPerViewGlobal.CV_HPosScale.zw;
            float2 _369 = _368.xy;
            float4 _382 = CBPerPassWater.cbPerPassWater.reprojectToPrev * float4(_368, (CBPerViewGlobal.CV_ProjRatio.y / linearDepthScaledTex.sample(ssLinearMirrorX, _369).y) + CBPerViewGlobal.CV_ProjRatio.x, 1.0);
            float2 _388 = (_382.xy / float2(_382.w)).xy * CBPerViewGlobal.CV_HPosScale.zw;
            float2 _391 = _193.xy * CBPerViewGlobal.CV_HPosScale.xy;
            float2 _392 = _388.xy;
            float _393 = _269.y;
            float2 _403;
            if (true && (_393 > 0.0))
            {
                float2 _402 = float2(1.0);
                _402.y = precise::min(1.0, abs(-_388.y));
                _403 = _402;
            }
            else
            {
                _403 = float2(1.0);
            }
            float2 _414;
            if (true && (_393 < 0.0))
            {
                float2 _413 = _403;
                _413.y = precise::min(_403.y, abs(1.0 - _388.y));
                _414 = _413;
            }
            else
            {
                _414 = _403;
            }
            float2 _417 = select(float2(1.0), _414 / _391, _414 < _391);
            float4 _425 = reflectionPrevTex.gather(ssLinearMirrorX, _392, int2(0), component::x);
            float4 _427 = reflectionPrevTex.gather(ssLinearMirrorX, _392, int2(0), component::y);
            float4 _429 = reflectionPrevTex.gather(ssLinearMirrorX, _392, int2(0), component::z);
            float4 _432 = precise::max(float4(0.0), float4(linearDepthScaledTex.gather(ssLinearMirrorX, _369, int2(0), component::x).xyzw != float4(1.0)));
            float2 _438 = fract((_392 * CBPerViewGlobal.CV_ScreenSize.xy) * float2(0.5));
            float4 _440 = linearDepthScaledTex.gather(ssLinearMirrorX, _369, int2(0), component::y);
            float4 _450;
            if (!_310)
            {
                _450 = _432 * float4(not(float4(_440.x, _440.y, _440.z, _440.w) < float4(_309)));
            }
            else
            {
                _450 = _432;
            }
            float _454 = _438.x;
            float _455 = 1.0 - _454;
            float _462 = _438.y;
            float _463 = 1.0 - _462;
            float4 _510 = float4(((((_450.x * _425.x) * _455) + ((_450.y * _425.y) * _454)) * _463) + ((((_450.z * _425.z) * _455) + ((_450.w * _425.w) * _454)) * _462), ((((_450.x * _427.x) * _455) + ((_450.y * _427.y) * _454)) * _463) + ((((_450.z * _427.z) * _455) + ((_450.w * _427.w) * _454)) * _462), ((((_450.x * _429.x) * _455) + ((_450.y * _429.y) * _454)) * _463) + ((((_450.z * _429.z) * _455) + ((_450.w * _429.w) * _454)) * _462), 1.0);
            float _511 = dot(_450, float4(0.25));
            float3 _514 = _510.xyz * (1.0 / _511);
            float4 _515 = float4(_514.x, _514.y, _514.z, _510.w);
            _515.w = _511;
            float3 _522 = precise::min(select(float3(0.0), _515.xyz, (as_type<uint3>(_515.xyz) & uint3(2139095040u)) != uint3(2139095040u)), float3(10000.0));
            _525 = float4(_522.x, _522.y, _522.z, _515.w);
            _526 = precise::min(_417.x, _417.y) * _244;
        }
        else
        {
            _525 = float4(0.0);
            _526 = 0.0;
        }
        _527 = _526;
        _528 = _525;
        break;
    } while(false);
    float _533 = powr(_527, PER_MATERIAL._0_1ssrBorderSizeY_2ssrBorderSizeZ_3ssrBorderFadeExponent.w);
    float4 _535 = ((_528 * _528.w) * _533) * 1.0;
    float _536 = _528.w * _533;
    float4 _798;
    float _799;
    if (_536 != 1.0)
    {
        float3 _548 = _201 * precise::min(_205, _183 * _202);
        float4 _558 = float4(in.in_var_TEXCOORD3.xyz, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
        float4 _564 = float4(in.in_var_TEXCOORD3.xyz + _548, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
        float2 _565 = _564.xy;
        float _566 = _564.w;
        float2 _569 = _558.xy;
        float _570 = _558.w;
        float2 _573 = (_565 / float2(_566)) - (_569 / float2(_570));
        float2 _582 = float2(CBPerViewGlobal.CV_HPosScale.xy);
        float2 _583 = ((_569 * float2(0.5, -0.5)) + float2(0.5 * _570)) * _582;
        float4 _584 = float4(_583.x, _583.y, _558.z, _558.w);
        float2 _589 = ((_565 * float2(0.5, -0.5)) + float2(0.5 * _566)) * _582;
        float4 _591 = float4(_589.x, _589.y, _564.z, _564.w) - _584;
        float4 _593 = _584 + (_591 * 1.0);
        float _594 = _593.w;
        float2 _597 = _593.xy / float2(_594);
        float _598 = _597.y;
        float _607;
        if ((_598 > 0.0) && (_598 < 1.0))
        {
            _607 = float(int(sign(_594)));
        }
        else
        {
            _607 = 0.0;
        }
        float4 _786;
        float _787;
        if (_607 == 1.0)
        {
            float4 _612 = _584 + (_591 * _607);
            float2 _619 = (_612.xy / float2(_612.w)).xy * CBPerViewGlobal.CV_HPosScale.zw;
            float2 _620 = _619.xy;
            float4 _633 = CBPerPassWater.cbPerPassWater.reprojectToPrev * float4(_619, (CBPerViewGlobal.CV_ProjRatio.y / linearDepthScaledTex.sample(ssLinearMirrorX, _620).y) + CBPerViewGlobal.CV_ProjRatio.x, 1.0);
            float2 _639 = (_633.xy / float2(_633.w)).xy * CBPerViewGlobal.CV_HPosScale.zw;
            float2 _650 = (_193.xy * CBPerViewGlobal.CV_HPosScale.xy) * float2(abs(dot(fast::normalize(CBPerViewGlobal.CV_CameraFrontVector.xyz), _179)), 1.0);
            float2 _651 = _639.xy;
            float _652 = _573.y;
            float2 _662;
            if (true && (_652 > 0.0))
            {
                float2 _661 = float2(1.0);
                _661.y = precise::min(1.0, abs(-_639.y));
                _662 = _661;
            }
            else
            {
                _662 = float2(1.0);
            }
            float2 _673;
            if (true && (_652 < 0.0))
            {
                float2 _672 = _662;
                _672.y = precise::min(_662.y, abs(1.0 - _639.y));
                _673 = _672;
            }
            else
            {
                _673 = _662;
            }
            float2 _676 = select(float2(1.0), _673 / _650, _673 < _650);
            float4 _777;
            if (PER_MATERIAL._0ssrDistanceAtt_1ssrSamplingAtt_2ssrBGMultiplier_3.z != 1.0)
            {
                float4 _696 = reflectionPrevTex.gather(ssLinearMirrorX, _651, int2(0), component::x);
                float4 _698 = reflectionPrevTex.gather(ssLinearMirrorX, _651, int2(0), component::y);
                float4 _700 = reflectionPrevTex.gather(ssLinearMirrorX, _651, int2(0), component::z);
                float4 _704 = precise::max(float4(PER_MATERIAL._0ssrDistanceAtt_1ssrSamplingAtt_2ssrBGMultiplier_3.z), float4(linearDepthScaledTex.gather(ssLinearMirrorX, _620, int2(0), component::x).xyzw != float4(1.0)));
                float2 _710 = fract((_651 * CBPerViewGlobal.CV_ScreenSize.xy) * float2(0.5));
                float _714 = _710.x;
                float _715 = 1.0 - _714;
                float _722 = _710.y;
                float _723 = 1.0 - _722;
                float4 _770 = float4(((((_704.x * _696.x) * _715) + ((_704.y * _696.y) * _714)) * _723) + ((((_704.z * _696.z) * _715) + ((_704.w * _696.w) * _714)) * _722), ((((_704.x * _698.x) * _715) + ((_704.y * _698.y) * _714)) * _723) + ((((_704.z * _698.z) * _715) + ((_704.w * _698.w) * _714)) * _722), ((((_704.x * _700.x) * _715) + ((_704.y * _700.y) * _714)) * _723) + ((((_704.z * _700.z) * _715) + ((_704.w * _700.w) * _714)) * _722), 1.0);
                float _771 = dot(_704, float4(0.25));
                float3 _774 = _770.xyz * (1.0 / _771);
                float4 _775 = float4(_774.x, _774.y, _774.z, _770.w);
                _775.w = _771;
                _777 = _775;
            }
            else
            {
                float4 _689 = reflectionPrevTex.sample(ssLinearMirrorX, float4(_639, 0.0, 0.0).xy, level(0.0));
                float4 _690 = float4(_689.x, _689.y, _689.z, float4(0.0).w);
                _690.w = 1.0;
                _777 = _690;
            }
            float3 _783 = precise::min(select(float3(0.0), _777.xyz, (as_type<uint3>(_777.xyz) & uint3(2139095040u)) != uint3(2139095040u)), float3(10000.0));
            _786 = float4(_783.x, _783.y, _783.z, _777.w);
            _787 = precise::min(_676.x, _676.y) * fast::clamp(dot(_178, _548) + 0.5, 0.0, 1.0);
        }
        else
        {
            _786 = float4(0.0);
            _787 = _527;
        }
        float _790 = powr(_787, PER_MATERIAL._0_1ssrBorderSizeY_2ssrBorderSizeZ_3ssrBorderFadeExponent.w);
        float _792 = 1.0 - _536;
        _798 = _535 + (((_786 * _786.w) * _790) * _792);
        _799 = _536 + ((_786.w * _790) * _792);
    }
    else
    {
        _798 = _535;
        _799 = _536;
    }
    float3 _988;
    if (_799 != 1.0)
    {
        uint2 _809 = uint2(ceil(CBPerViewGlobal.CV_ScreenSize.xy * float2(0.125)));
        uint _811 = _809.x;
        uint _822 = ((uint(_140.y * float(_809.y)) * _811) + uint(_140.x * float(_811))) * 8u;
        uint4 _824 = Water_TileLightMask.read(uint(_822));
        uint _825 = _824.x;
        float3 _827;
        _827 = float3(0.0);
        float3 _828;
        float _831;
        int _833;
        uint _835;
        uint _837;
        int _840;
        float _830 = 0.0;
        int _832 = -1;
        uint _834 = _825;
        uint _836 = 0u;
        for (;;)
        {
            _840 = _832;
            _835 = _834;
            _837 = _836;
            int _841;
            uint _843;
            uint _844;
            for (;;)
            {
                if (_837 < 8u)
                {
                    _841 = int(spvFindLSB(_835 & uint((_840 < 31) ? (~((1 << ((_840 + 1) & 31)) - 1)) : 0)));
                    if (_841 >= 0)
                    {
                        _833 = _841;
                        break;
                    }
                    _844 = _837 + 1u;
                    _843 = Water_TileLightMask.read(uint((_844 + _822))).x;
                    _840 = _841;
                    _835 = _843;
                    _837 = _844;
                    continue;
                }
                else
                {
                    _833 = _840;
                    break;
                }
            }
            if (_833 < 0)
            {
                break;
            }
            uint _867 = uint(_833);
            if ((Water_TiledLightsShadeInfo._m0[_867].lightType == 1u) && (_830 < 1.0))
            {
                float3 _893 = Water_TiledLightsShadeInfo._m0[_867].posRad.xyz - in.in_var_TEXCOORD3.xyz;
                float _896 = dot(Water_TiledLightsShadeInfo._m0[_867].projectorMatrix[0].xyz, _893);
                float _899 = dot(Water_TiledLightsShadeInfo._m0[_867].projectorMatrix[1].xyz, _893);
                float _902 = dot(Water_TiledLightsShadeInfo._m0[_867].projectorMatrix[2].xyz, _893);
                float3 _903 = float3(_896, _899, _902);
                float3 _983;
                float _984;
                if (((abs(_896) < 1.0) && (abs(_899) < 1.0)) && (abs(_902) < 1.0))
                {
                    float3 _914 = _903 * _903;
                    float3 _915 = _914.yzx;
                    float3 _916 = _914.zxy;
                    float3 _926 = (_903 * sqrt((float3(1.0) - ((_915 + _916) * 0.5)) + ((_915 * _916) * 0.3333333432674407958984375))) * 1.0;
                    float _932 = fast::clamp(fast::clamp(1.0 + dot(_926, -_926), 0.0, 1.0) / Water_TiledLightsShadeInfo._m0[_867].attenuationParams.y, 0.0, 1.0);
                    float _940 = (1.0 - _830) * (((_932 * _932) * (3.0 - (2.0 * _932))) * Water_TiledLightsShadeInfo._m0[_867].attenuationParams.x);
                    float3 _949 = fast::normalize(reflect(_178, float3(0.0, 0.0, 1.0)));
                    float3 _955 = select((_893 + Water_TiledLightsShadeInfo._m0[_867].shadowMatrix[0].xyz) / _949, (_893 + Water_TiledLightsShadeInfo._m0[_867].shadowMatrix[1].xyz) / _949, _949 > float3(0.0));
                    float4 _970 = float4((-_893) + (_949 * precise::min(precise::min(_955.x, _955.y), _955.z)), float(Water_TiledLightsShadeInfo._m0[_867].resIndex & 65535u));
                    _983 = _827 + (((Water_SpecCubeArray.sample(ssMaterialTrilinearClamp, _970.xyz, uint(rint(_970.w)), level(precise::max(float((Water_TiledLightsShadeInfo._m0[_867].resIndex >> 24u) & 255u), 0.0))).xyz * Water_TiledLightsShadeInfo._m0[_867].color.xyz) * Water_TiledLightsShadeInfo._m0[_867].color.w) * _940);
                    _984 = _830 + _940;
                }
                else
                {
                    _983 = _827;
                    _984 = _830;
                }
                _828 = _983;
                _831 = _984;
            }
            else
            {
                if (Water_TiledLightsShadeInfo._m0[_867].lightType > 1u)
                {
                    break;
                }
                _828 = _827;
                _831 = _830;
            }
            _827 = _828;
            _830 = _831;
            _832 = _833;
            _834 = _835;
            _836 = _837;
            continue;
        }
        _988 = _798.xyz + (_827 * (1.0 - _799));
    }
    else
    {
        _988 = _798.xyz;
    }
    out.out_var_SV_Target0 = float4(_988.x, _988.y, _988.z, float4(1.0).w);
    return out;
}

