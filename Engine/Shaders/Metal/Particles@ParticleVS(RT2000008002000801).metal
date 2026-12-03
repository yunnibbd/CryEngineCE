#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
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

struct anon_particleInstance
{
    float4 avgFogVolumeContrib;
    float4 glowParams;
    uint vertexOffset;
    uint lightVolumeId;
    uint envCubemapIndex;
};

struct type_ParticleInstance
{
    anon_particleInstance particleInstance;
};

struct anon_particleParams
{
    float2 expansion;
    float curvature;
    float textureFrequency;
    float2 tileSize;
    float frameCount;
    float firstTile;
    float4 alphaTestMin;
    float4 alphaTestMax;
    float softnessMultiplier;
    float sphericalApproximation;
    float thickness;
    float axisScale;
    float diffuseLighting;
    float emissiveLighting;
    float backLighting;
};

struct type_ParticleParamsCB
{
    anon_particleParams particleParams;
};

struct SLightVolumeInfo
{
    packed_float3 wPosition;
    float radius;
    packed_float3 cColor;
    float bulbRadius;
    packed_float3 wProjectorDirection;
    float projectorCosAngle;
};

struct type_StructuredBuffer_SLightVolumeInfo
{
    SLightVolumeInfo _m0[1];
};

struct SLightVolumeRange
{
    uint begin;
    uint end;
};

struct type_StructuredBuffer_SLightVolumeRange
{
    SLightVolumeRange _m0[1];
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
    float4 vfShadowDarkening;
    float4 vfShadowDarkeningSunAmb;
};

struct anon_cbVoxelFog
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

struct anon_cbClouds
{
    float4 CloudShadingColorSun;
    float4 CloudShadingColorSky;
};

struct anon_cbSVOGI
{
    float4 IntegrationMode;
};

struct type_CBPerPassForward
{
    anon_cbFog cbFog;
    anon_cbVoxelFog cbVoxelFog;
    anon_cbShadowSampling cbShadowSampling;
    anon_cbClouds cbClouds;
    anon_cbSVOGI cbSVOGI;
};

constant float3 _137 = {};
constant float4 _138 = {};

constant spvUnsafeArray<float2, 8> _133 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

struct ParticleVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_TEXCOORD5 [[user(locn5)]];
    float4 out_var_TEXCOORD6 [[user(locn6)]];
    float4 out_var_TEXCOORD7 [[user(locn7)]];
    float4 out_var_TEXCOORD8 [[user(locn8)]];
    float4 out_var_TEXCOORD9 [[user(locn9)]];
    float4 gl_Position [[position]];
};

struct ParticleVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_COLOR [[attribute(1)]];
    float4 in_var_TEXCOORD [[attribute(2)]];
    float3 in_var_AXIS0 [[attribute(3)]];
    float3 in_var_AXIS1 [[attribute(4)]];
};

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleInstance& ParticleInstance [[buffer(1)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(2)]], const device type_StructuredBuffer_SLightVolumeInfo& lightVolumeInfos [[buffer(3)]], const device type_StructuredBuffer_SLightVolumeRange& lightVolumeRanges [[buffer(4)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(5)]], depth2d<float> texShadowMap2 [[texture(0)]], depth2d<float> texShadowMap3 [[texture(1)]], depth2d<float> texShadowMap1 [[texture(2)]], texture2d<float> texCloudShadowMap [[texture(3)]], depth2d<float> texShadowMap0 [[texture(4)]], sampler ssForwardBilinearWrap [[sampler(0)]], sampler ssForwardComparison [[sampler(1)]], uint gl_VertexIndex [[vertex_id]])
{
    ParticleVS_out out = {};
    float4 _147 = in.in_var_TEXCOORD.zyxw;
    float4 _148 = in.in_var_COLOR.zyxw;
    float4 _165;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _165 = float4(_133[gl_VertexIndex].x, _133[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _147.x = float(gl_VertexIndex & 1u);
        _147.y = float(int((gl_VertexIndex & 2u) != 0u));
        _165 = _147;
    }
    float2 _168 = (_165.xy * 2.0) - float2(1.0);
    float2 _172 = _168 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _174 = _168 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _179 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _185 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _172.x) + (in.in_var_AXIS1 * _172.y));
    float4 _186 = float4(_185.x, _185.y, _185.z, in.in_var_POSITION.w);
    float3 _187 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _185;
    float3 _188 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _193 = _188 * float(int(sign(dot(_187, _188))));
    float4 _273;
    float3 _274;
    float4 _275;
    float4 _276;
    float4 _277;
    if (dot(_174, _174) != 0.0)
    {
        float4 _236;
        float4 _237;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _203 = length(in.in_var_AXIS0);
            float _204 = length(in.in_var_AXIS1);
            float _205 = precise::min(_203, _204);
            float3 _214 = (in.in_var_AXIS0 * ((_174.x * _205) / _203)) + (in.in_var_AXIS1 * ((_174.y * _205) / _204));
            float _215 = dot(_214, _214);
            float _218 = _215 / precise::max(_215, dot(_179, _179));
            float3 _227 = _185.xyz + (((_179 * _218) + (_214 * (1.0 - sqrt(1.0 - _218)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _235 = _148;
            _235.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_218 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _236 = _235;
            _237 = float4(_227.x, _227.y, _227.z, in.in_var_POSITION.w);
        }
        else
        {
            _236 = _148;
            _237 = _186;
        }
        float3 _270;
        float4 _271;
        float4 _272;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _247 = (in.in_var_AXIS0 * _174.x) + (in.in_var_AXIS1 * _174.y);
            float3 _252 = (_247 * dot(_187, _187)) - (_187 * dot(_187, _247));
            float3 _258 = mix(_193 * length(_252), _252 * length(_193), float3(ParticleParamsCB.particleParams.curvature));
            float3 _260 = _258.xyz;
            float3 _261 = cross(_193, _260);
            float _262 = dot(_193, _260);
            float3 _265 = (in.in_var_AXIS0 * _262) + cross(_261, in.in_var_AXIS0);
            _270 = (in.in_var_AXIS1 * _262) + cross(_261, in.in_var_AXIS1);
            _271 = float4(_265.x, _265.y, _265.z, float4(0.0).w);
            _272 = float4(_258.x, _258.y, _258.z, float4(0.0).w);
        }
        else
        {
            _270 = _137;
            _271 = float4(0.0);
            _272 = float4(0.0);
        }
        _273 = _236;
        _274 = _270;
        _275 = _271;
        _276 = _272;
        _277 = _237;
    }
    else
    {
        _273 = _148;
        _274 = _137;
        _275 = float4(0.0);
        _276 = float4(0.0);
        _277 = _186;
    }
    bool _281 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _292;
    float4 _293;
    if (_281)
    {
        float3 _289;
        if (dot(_193, _179) < 0.0)
        {
            _289 = -_193;
        }
        else
        {
            _289 = _193;
        }
        _292 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _275.w);
        _293 = float4(_289.x, _289.y, _289.z, _276.w);
    }
    else
    {
        _292 = _275;
        _293 = _276;
    }
    float3 _297 = fast::normalize(_293.xyz);
    float4 _298 = float4(_297.x, _297.y, _297.z, _293.w);
    float3 _300 = fast::normalize(_292.xyz);
    float4 _301 = float4(_300.x, _300.y, _300.z, _292.w);
    float3 _302 = fast::normalize(select(_274, in.in_var_AXIS1, bool3(_281)));
    _298.w = _302.x;
    _301.w = _302.y;
    float4 _308;
    _308.w = _302.z;
    float2 _315 = _165.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _316 = float4(_315.x, _315.y, _165.x, _165.y);
    float _321 = (_165.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _316.x = _315.x + fract(_321);
    _316.y = (_315.y + (floor(_321) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _344 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _273.www);
    float4 _345 = float4(_344.x, _344.y, _344.z, float4(0.0).w);
    float _350 = precise::max(precise::min(_344.z, 1.0 - _344.y), 0.001000000047497451305389404296875);
    _345.z = _350;
    _345.x = _344.x / _350;
    uint _381 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _529;
    if (_381 != 0u)
    {
        float4 _388 = float4(_277.xyz, 1.0);
        float4 _390 = _388 * CBPerPassForward.cbShadowSampling.TexGen0;
        float _417;
        bool _418;
        do
        {
            float2 _399 = _390.xy / float2(_390.w);
            float _400 = (_390.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _401 = _399.x;
            float _405 = _399.y;
            if (((((_401 >= 0.0) && (_401 <= 1.0)) && (_405 >= 0.0)) && (_405 <= 1.0)) && (_400 <= 1.0))
            {
                _417 = texShadowMap0.sample_compare(ssForwardComparison, _399.xy, _400, level(0.0));
                _418 = true;
                break;
            }
            _417 = 1.0;
            _418 = false;
            break;
        } while(false);
        float _528;
        if ((!_418) && ((_381 & 2u) != 0u))
        {
            float4 _426 = _388 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _453;
            bool _454;
            do
            {
                float2 _435 = _426.xy / float2(_426.w);
                float _436 = (_426.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _437 = _435.x;
                float _441 = _435.y;
                if (((((_437 >= 0.0) && (_437 <= 1.0)) && (_441 >= 0.0)) && (_441 <= 1.0)) && (_436 <= 1.0))
                {
                    _453 = texShadowMap1.sample_compare(ssForwardComparison, _435.xy, _436, level(0.0));
                    _454 = true;
                    break;
                }
                _453 = 1.0;
                _454 = false;
                break;
            } while(false);
            float _527;
            if ((!_454) && ((_381 & 4u) != 0u))
            {
                float4 _462 = _388 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _489;
                bool _490;
                do
                {
                    float2 _471 = _462.xy / float2(_462.w);
                    float _472 = (_462.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _473 = _471.x;
                    float _477 = _471.y;
                    if (((((_473 >= 0.0) && (_473 <= 1.0)) && (_477 >= 0.0)) && (_477 <= 1.0)) && (_472 <= 1.0))
                    {
                        _489 = texShadowMap2.sample_compare(ssForwardComparison, _471.xy, _472, level(0.0));
                        _490 = true;
                        break;
                    }
                    _489 = 1.0;
                    _490 = false;
                    break;
                } while(false);
                float _526;
                if ((!_490) && ((_381 & 8u) != 0u))
                {
                    float4 _498 = _388 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _525;
                    do
                    {
                        float2 _507 = _498.xy / float2(_498.w);
                        float _508 = (_498.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _509 = _507.x;
                        float _513 = _507.y;
                        if (((((_509 >= 0.0) && (_509 <= 1.0)) && (_513 >= 0.0)) && (_513 <= 1.0)) && (_508 <= 1.0))
                        {
                            _525 = texShadowMap3.sample_compare(ssForwardComparison, _507.xy, _508, level(0.0));
                            break;
                        }
                        _525 = 1.0;
                        break;
                    } while(false);
                    _526 = _525;
                }
                else
                {
                    _526 = _489;
                }
                _527 = _526;
            }
            else
            {
                _527 = _453;
            }
            _528 = _527;
        }
        else
        {
            _528 = _417;
        }
        _529 = _528;
    }
    else
    {
        _529 = 1.0;
    }
    float _564;
    if (true && ((_381 & 32u) != 0u))
    {
        float _558 = fast::clamp(texCloudShadowMap.sample(ssForwardBilinearWrap, float4(((_277.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_277.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _564 = _529 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _558) : _558);
    }
    else
    {
        _564 = _529;
    }
    float4 _565 = float4(0.0);
    _565.w = _564;
    float4 _576;
    float4 _579;
    _576 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    _579 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    float4 _577;
    float4 _580;
    for (uint _581 = lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].begin; _581 < lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].end; _576 = _577, _579 = _580, _581++)
    {
        float3 _594 = float3(lightVolumeInfos._m0[_581].wPosition) - _277.xyz;
        float _595 = length(_594);
        float _599 = fast::clamp((lightVolumeInfos._m0[_581].radius - _595) * (5.0 / lightVolumeInfos._m0[_581].radius), 0.0, 1.0);
        float _603 = 1.0 + (precise::max(_595 - lightVolumeInfos._m0[_581].bulbRadius, 0.0) / lightVolumeInfos._m0[_581].bulbRadius);
        float _606 = (_599 * _599) / (_603 * _603);
        float3 _607 = fast::normalize(_594);
        float _620;
        if (lightVolumeInfos._m0[_581].projectorCosAngle > 0.0)
        {
            _620 = _606 * fast::clamp((fast::clamp(dot(-_607, float3(lightVolumeInfos._m0[_581].wProjectorDirection)), 0.0, 1.0) - lightVolumeInfos._m0[_581].projectorCosAngle) / fast::clamp(1.0 - lightVolumeInfos._m0[_581].projectorCosAngle, 0.0, 1.0), 0.0, 1.0);
        }
        else
        {
            _620 = _606;
        }
        float3 _621 = float3(lightVolumeInfos._m0[_581].cColor) * _620;
        float _622 = dot(_621, float3(1.0));
        _577 = _576 + float4(_621, _622);
        float3 _629 = _579.xyz + (_607 * _622);
        _580 = float4(_629.x, _629.y, _629.z, _579.w);
    }
    float3 _633 = CBPerViewGlobal.CV_SunColor.xyz * _564;
    float _640 = dot(_633, float3(1.0));
    float4 _645 = _576 + float4(_633, _640);
    float3 _648 = _579.xyz + (float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _640);
    float _650 = length(float4(_648.x, _648.y, _648.z, _579.w));
    float _653 = _650 * (1.0 / _645.w);
    float3 _678 = _277.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _712 = CBPerPassForward.cbFog.vfParams.x * _678.z;
    float _722;
    if (abs(_712) > 0.00999999977648258209228515625)
    {
        _722 = (exp(_712 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _712;
    }
    else
    {
        _722 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _723 = length(_678);
    float _733 = fast::clamp((_723 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _747 = fast::clamp((_277.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _277 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _316;
    out.out_var_TEXCOORD1 = _565;
    out.out_var_TEXCOORD2 = _345;
    out.out_var_TEXCOORD3 = float4(_277.x, _277.y, _277.z, _308.w);
    out.out_var_TEXCOORD4 = _301;
    out.out_var_TEXCOORD5 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_747 * (2.0 - _747)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_723 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_678), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_722 * (_723 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_733 * (2.0 - _733)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD6 = _298;
    out.out_var_TEXCOORD7 = _273;
    out.out_var_TEXCOORD8 = float4((_645 * _653).xyz, _564);
    out.out_var_TEXCOORD9 = float4((_648.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _650), (1.0 - _653) * 0.25);
    return out;
}

