#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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

constant float3 _102 = {};
constant float4 _103 = {};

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

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleInstance& ParticleInstance [[buffer(1)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(2)]], const device type_StructuredBuffer_SLightVolumeInfo& lightVolumeInfos [[buffer(3)]], const device type_StructuredBuffer_SLightVolumeRange& lightVolumeRanges [[buffer(4)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(5)]])
{
    ParticleVS_out out = {};
    float4 _111 = in.in_var_COLOR.zyxw;
    float2 _114 = (in.in_var_TEXCOORD.zy * 2.0) - float2(1.0);
    float2 _118 = _114 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _120 = _114 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _125 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _131 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _118.x) + (in.in_var_AXIS1 * _118.y));
    float4 _132 = float4(_131.x, _131.y, _131.z, in.in_var_POSITION.w);
    float3 _133 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _131;
    float3 _134 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _139 = _134 * float(int(sign(dot(_133, _134))));
    float4 _219;
    float3 _220;
    float4 _221;
    float4 _222;
    float4 _223;
    if (dot(_120, _120) != 0.0)
    {
        float4 _182;
        float4 _183;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _149 = length(in.in_var_AXIS0);
            float _150 = length(in.in_var_AXIS1);
            float _151 = precise::min(_149, _150);
            float3 _160 = (in.in_var_AXIS0 * ((_120.x * _151) / _149)) + (in.in_var_AXIS1 * ((_120.y * _151) / _150));
            float _161 = dot(_160, _160);
            float _164 = _161 / precise::max(_161, dot(_125, _125));
            float3 _173 = _131.xyz + (((_125 * _164) + (_160 * (1.0 - sqrt(1.0 - _164)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _181 = _111;
            _181.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_164 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _182 = _181;
            _183 = float4(_173.x, _173.y, _173.z, in.in_var_POSITION.w);
        }
        else
        {
            _182 = _111;
            _183 = _132;
        }
        float3 _216;
        float4 _217;
        float4 _218;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _193 = (in.in_var_AXIS0 * _120.x) + (in.in_var_AXIS1 * _120.y);
            float3 _198 = (_193 * dot(_133, _133)) - (_133 * dot(_133, _193));
            float3 _204 = mix(_139 * length(_198), _198 * length(_139), float3(ParticleParamsCB.particleParams.curvature));
            float3 _206 = _204.xyz;
            float3 _207 = cross(_139, _206);
            float _208 = dot(_139, _206);
            float3 _211 = (in.in_var_AXIS0 * _208) + cross(_207, in.in_var_AXIS0);
            _216 = (in.in_var_AXIS1 * _208) + cross(_207, in.in_var_AXIS1);
            _217 = float4(_211.x, _211.y, _211.z, float4(0.0).w);
            _218 = float4(_204.x, _204.y, _204.z, float4(0.0).w);
        }
        else
        {
            _216 = _102;
            _217 = float4(0.0);
            _218 = float4(0.0);
        }
        _219 = _182;
        _220 = _216;
        _221 = _217;
        _222 = _218;
        _223 = _183;
    }
    else
    {
        _219 = _111;
        _220 = _102;
        _221 = float4(0.0);
        _222 = float4(0.0);
        _223 = _132;
    }
    bool _227 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _238;
    float4 _239;
    if (_227)
    {
        float3 _235;
        if (dot(_139, _125) < 0.0)
        {
            _235 = -_139;
        }
        else
        {
            _235 = _139;
        }
        _238 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _221.w);
        _239 = float4(_235.x, _235.y, _235.z, _222.w);
    }
    else
    {
        _238 = _221;
        _239 = _222;
    }
    float3 _243 = fast::normalize(_239.xyz);
    float4 _244 = float4(_243.x, _243.y, _243.z, _239.w);
    float3 _246 = fast::normalize(_238.xyz);
    float4 _247 = float4(_246.x, _246.y, _246.z, _238.w);
    float3 _248 = fast::normalize(select(_220, in.in_var_AXIS1, bool3(_227)));
    _244.w = _248.x;
    _247.w = _248.y;
    float4 _254;
    _254.w = _248.z;
    float2 _261 = in.in_var_TEXCOORD.zy * ParticleParamsCB.particleParams.tileSize;
    float4 _262 = float4(_261.x, _261.y, in.in_var_TEXCOORD.z, in.in_var_TEXCOORD.y);
    float _267 = (in.in_var_TEXCOORD.x * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _262.x = _261.x + fract(_267);
    _262.y = (_261.y + (floor(_267) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _290 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _219.www);
    float4 _291 = float4(_290.x, _290.y, _290.z, float4(0.0).w);
    float _296 = precise::max(precise::min(_290.z, 1.0 - _290.y), 0.001000000047497451305389404296875);
    _291.z = _296;
    _291.x = _290.x / _296;
    float4 _311;
    float4 _314;
    _311 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    _314 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    float4 _312;
    float4 _315;
    for (uint _316 = lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].begin; _316 < lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].end; _311 = _312, _314 = _315, _316++)
    {
        float3 _329 = float3(lightVolumeInfos._m0[_316].wPosition) - _223.xyz;
        float _330 = length(_329);
        float _334 = fast::clamp((lightVolumeInfos._m0[_316].radius - _330) * (5.0 / lightVolumeInfos._m0[_316].radius), 0.0, 1.0);
        float _338 = 1.0 + (precise::max(_330 - lightVolumeInfos._m0[_316].bulbRadius, 0.0) / lightVolumeInfos._m0[_316].bulbRadius);
        float _341 = (_334 * _334) / (_338 * _338);
        float3 _342 = fast::normalize(_329);
        float _355;
        if (lightVolumeInfos._m0[_316].projectorCosAngle > 0.0)
        {
            _355 = _341 * fast::clamp((fast::clamp(dot(-_342, float3(lightVolumeInfos._m0[_316].wProjectorDirection)), 0.0, 1.0) - lightVolumeInfos._m0[_316].projectorCosAngle) / fast::clamp(1.0 - lightVolumeInfos._m0[_316].projectorCosAngle, 0.0, 1.0), 0.0, 1.0);
        }
        else
        {
            _355 = _341;
        }
        float3 _356 = float3(lightVolumeInfos._m0[_316].cColor) * _355;
        float _357 = dot(_356, float3(1.0));
        _312 = _311 + float4(_356, _357);
        float3 _364 = _314.xyz + (_342 * _357);
        _315 = float4(_364.x, _364.y, _364.z, _314.w);
    }
    float3 _368 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _375 = dot(_368, float3(1.0));
    float4 _380 = _311 + float4(_368, _375);
    float3 _383 = _314.xyz + (float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _375);
    float _385 = length(float4(_383.x, _383.y, _383.z, _314.w));
    float _388 = _385 * (1.0 / _380.w);
    float3 _413 = _223.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _447 = CBPerPassForward.cbFog.vfParams.x * _413.z;
    float _457;
    if (abs(_447) > 0.00999999977648258209228515625)
    {
        _457 = (exp(_447 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _447;
    }
    else
    {
        _457 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _458 = length(_413);
    float _468 = fast::clamp((_458 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _482 = fast::clamp((_223.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _223 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _262;
    out.out_var_TEXCOORD1 = _291;
    out.out_var_TEXCOORD2 = float4(_223.x, _223.y, _223.z, _254.w);
    out.out_var_TEXCOORD3 = _247;
    out.out_var_TEXCOORD4 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_482 * (2.0 - _482)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_458 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_413), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_457 * (_458 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_468 * (2.0 - _468)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD5 = _244;
    out.out_var_TEXCOORD6 = _219;
    out.out_var_TEXCOORD7 = float4((_380 * _388).xyz, 1.0);
    out.out_var_TEXCOORD8 = float4((_383.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _385), (1.0 - _388) * 0.25);
    return out;
}

