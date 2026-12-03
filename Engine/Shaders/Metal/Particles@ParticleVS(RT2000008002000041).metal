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

constant float3 _119 = {};
constant float4 _120 = {};

constant spvUnsafeArray<float2, 8> _116 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleInstance& ParticleInstance [[buffer(1)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(2)]], const device type_StructuredBuffer_SLightVolumeInfo& lightVolumeInfos [[buffer(3)]], const device type_StructuredBuffer_SLightVolumeRange& lightVolumeRanges [[buffer(4)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(5)]], uint gl_VertexIndex [[vertex_id]])
{
    ParticleVS_out out = {};
    float4 _129 = in.in_var_TEXCOORD.zyxw;
    float4 _130 = in.in_var_COLOR.zyxw;
    float4 _147;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _147 = float4(_116[gl_VertexIndex].x, _116[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _129.x = float(gl_VertexIndex & 1u);
        _129.y = float(int((gl_VertexIndex & 2u) != 0u));
        _147 = _129;
    }
    float2 _150 = (_147.xy * 2.0) - float2(1.0);
    float2 _154 = _150 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _156 = _150 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _161 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _167 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _154.x) + (in.in_var_AXIS1 * _154.y));
    float4 _168 = float4(_167.x, _167.y, _167.z, in.in_var_POSITION.w);
    float3 _169 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _167;
    float3 _170 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _175 = _170 * float(int(sign(dot(_169, _170))));
    float4 _255;
    float3 _256;
    float4 _257;
    float4 _258;
    float4 _259;
    if (dot(_156, _156) != 0.0)
    {
        float4 _218;
        float4 _219;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _185 = length(in.in_var_AXIS0);
            float _186 = length(in.in_var_AXIS1);
            float _187 = precise::min(_185, _186);
            float3 _196 = (in.in_var_AXIS0 * ((_156.x * _187) / _185)) + (in.in_var_AXIS1 * ((_156.y * _187) / _186));
            float _197 = dot(_196, _196);
            float _200 = _197 / precise::max(_197, dot(_161, _161));
            float3 _209 = _167.xyz + (((_161 * _200) + (_196 * (1.0 - sqrt(1.0 - _200)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _217 = _130;
            _217.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_200 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _218 = _217;
            _219 = float4(_209.x, _209.y, _209.z, in.in_var_POSITION.w);
        }
        else
        {
            _218 = _130;
            _219 = _168;
        }
        float3 _252;
        float4 _253;
        float4 _254;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _229 = (in.in_var_AXIS0 * _156.x) + (in.in_var_AXIS1 * _156.y);
            float3 _234 = (_229 * dot(_169, _169)) - (_169 * dot(_169, _229));
            float3 _240 = mix(_175 * length(_234), _234 * length(_175), float3(ParticleParamsCB.particleParams.curvature));
            float3 _242 = _240.xyz;
            float3 _243 = cross(_175, _242);
            float _244 = dot(_175, _242);
            float3 _247 = (in.in_var_AXIS0 * _244) + cross(_243, in.in_var_AXIS0);
            _252 = (in.in_var_AXIS1 * _244) + cross(_243, in.in_var_AXIS1);
            _253 = float4(_247.x, _247.y, _247.z, float4(0.0).w);
            _254 = float4(_240.x, _240.y, _240.z, float4(0.0).w);
        }
        else
        {
            _252 = _119;
            _253 = float4(0.0);
            _254 = float4(0.0);
        }
        _255 = _218;
        _256 = _252;
        _257 = _253;
        _258 = _254;
        _259 = _219;
    }
    else
    {
        _255 = _130;
        _256 = _119;
        _257 = float4(0.0);
        _258 = float4(0.0);
        _259 = _168;
    }
    bool _263 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _274;
    float4 _275;
    if (_263)
    {
        float3 _271;
        if (dot(_175, _161) < 0.0)
        {
            _271 = -_175;
        }
        else
        {
            _271 = _175;
        }
        _274 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _257.w);
        _275 = float4(_271.x, _271.y, _271.z, _258.w);
    }
    else
    {
        _274 = _257;
        _275 = _258;
    }
    float3 _279 = fast::normalize(_275.xyz);
    float4 _280 = float4(_279.x, _279.y, _279.z, _275.w);
    float3 _282 = fast::normalize(_274.xyz);
    float4 _283 = float4(_282.x, _282.y, _282.z, _274.w);
    float3 _284 = fast::normalize(select(_256, in.in_var_AXIS1, bool3(_263)));
    _280.w = _284.x;
    _283.w = _284.y;
    float4 _290;
    _290.w = _284.z;
    float3 _300 = _259.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _307 = _147.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _308 = float4(_307.x, _307.y, _147.x, _147.y);
    float _313 = (_147.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _308.x = _307.x + fract(_313);
    _308.y = (_307.y + (floor(_313) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _336 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _255.www);
    float4 _337 = float4(_336.x, _336.y, _336.z, float4(0.0).w);
    float _342 = precise::max(precise::min(_336.z, 1.0 - _336.y), 0.001000000047497451305389404296875);
    _337.z = _342;
    _337.x = _336.x / _342;
    float4 _357;
    float4 _360;
    _357 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    _360 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    float4 _358;
    float4 _361;
    for (uint _362 = lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].begin; _362 < lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].end; _357 = _358, _360 = _361, _362++)
    {
        float3 _375 = float3(lightVolumeInfos._m0[_362].wPosition) - _259.xyz;
        float _376 = length(_375);
        float _380 = fast::clamp((lightVolumeInfos._m0[_362].radius - _376) * (5.0 / lightVolumeInfos._m0[_362].radius), 0.0, 1.0);
        float _384 = 1.0 + (precise::max(_376 - lightVolumeInfos._m0[_362].bulbRadius, 0.0) / lightVolumeInfos._m0[_362].bulbRadius);
        float _387 = (_380 * _380) / (_384 * _384);
        float3 _388 = fast::normalize(_375);
        float _401;
        if (lightVolumeInfos._m0[_362].projectorCosAngle > 0.0)
        {
            _401 = _387 * fast::clamp((fast::clamp(dot(-_388, float3(lightVolumeInfos._m0[_362].wProjectorDirection)), 0.0, 1.0) - lightVolumeInfos._m0[_362].projectorCosAngle) / fast::clamp(1.0 - lightVolumeInfos._m0[_362].projectorCosAngle, 0.0, 1.0), 0.0, 1.0);
        }
        else
        {
            _401 = _387;
        }
        float3 _402 = float3(lightVolumeInfos._m0[_362].cColor) * _401;
        float _403 = dot(_402, float3(1.0));
        _358 = _357 + float4(_402, _403);
        float3 _410 = _360.xyz + (_388 * _403);
        _361 = float4(_410.x, _410.y, _410.z, _360.w);
    }
    float3 _414 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _421 = dot(_414, float3(1.0));
    float4 _426 = _357 + float4(_414, _421);
    float3 _429 = _360.xyz + (float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _421);
    float _431 = length(float4(_429.x, _429.y, _429.z, _360.w));
    float _434 = _431 * (1.0 / _426.w);
    float _484 = CBPerPassForward.cbFog.vfParams.x * _300.z;
    float _494;
    if (abs(_484) > 0.00999999977648258209228515625)
    {
        _494 = (exp(_484 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _484;
    }
    else
    {
        _494 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _495 = length(_300);
    float _505 = fast::clamp((_495 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _519 = fast::clamp((_259.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = float4(_300.x, _300.y, _300.z, _259.w) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.out_var_TEXCOORD0 = _308;
    out.out_var_TEXCOORD1 = _337;
    out.out_var_TEXCOORD2 = float4(_259.x, _259.y, _259.z, _290.w);
    out.out_var_TEXCOORD3 = _283;
    out.out_var_TEXCOORD4 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_519 * (2.0 - _519)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_495 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_300), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_494 * (_495 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_505 * (2.0 - _505)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD5 = _280;
    out.out_var_TEXCOORD6 = _255;
    out.out_var_TEXCOORD7 = float4((_426 * _434).xyz, 1.0);
    out.out_var_TEXCOORD8 = float4((_429.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _431), (1.0 - _434) * 0.25);
    return out;
}

