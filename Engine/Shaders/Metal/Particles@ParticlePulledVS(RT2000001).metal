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

struct SParticleVector
{
    float x;
    float y;
    float z;
};

struct SParticlePosition
{
    SParticleVector position;
};

struct type_StructuredBuffer_SParticlePosition
{
    SParticlePosition _m0[1];
};

struct SParticleAxes
{
    SParticleVector XAxis;
    SParticleVector YAxis;
};

struct type_StructuredBuffer_SParticleAxes
{
    SParticleAxes _m0[1];
};

struct SParticleColorST
{
    uint Color;
    uint baseTC;
};

struct type_StructuredBuffer_SParticleColorST
{
    SParticleColorST _m0[1];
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

constant float3 _105 = {};
constant float _106 = {};
constant float4 _107 = {};

struct ParticlePulledVS_out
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

vertex ParticlePulledVS_out ParticlePulledVS(constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleInstance& ParticleInstance [[buffer(1)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(2)]], const device type_StructuredBuffer_SParticlePosition& positionsSRV [[buffer(3)]], const device type_StructuredBuffer_SParticleAxes& axesSRV [[buffer(4)]], const device type_StructuredBuffer_SParticleColorST& colorSTsSRV [[buffer(5)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(6)]], uint gl_VertexIndex [[vertex_id]])
{
    ParticlePulledVS_out out = {};
    uint _114 = (gl_VertexIndex >> 1u) + ParticleInstance.particleInstance.vertexOffset;
    bool _118 = (colorSTsSRV._m0[_114].baseTC & 65536u) != 0u;
    bool _120 = (gl_VertexIndex & 1u) != 0u;
    uint _124 = _114 + uint(int(_118 && _120));
    float4 _130 = float4(positionsSRV._m0[_124].position.x, positionsSRV._m0[_124].position.y, positionsSRV._m0[_124].position.z, 1.0);
    float3 _136 = float3(axesSRV._m0[_124].XAxis.x, axesSRV._m0[_124].XAxis.y, axesSRV._m0[_124].XAxis.z);
    float3 _142 = float3(axesSRV._m0[_124].YAxis.x, axesSRV._m0[_124].YAxis.y, axesSRV._m0[_124].YAxis.z);
    float _159 = float((colorSTsSRV._m0[_124].Color >> 24u) & 255u) * 0.0039215688593685626983642578125;
    float4 _170 = float4(_106, float((colorSTsSRV._m0[_124].baseTC >> 8u) & 255u) * 0.0039215688593685626983642578125, _106, _106).zyxw;
    float4 _171 = float4(float(colorSTsSRV._m0[_124].Color & 255u) * 0.0039215688593685626983642578125, float((colorSTsSRV._m0[_124].Color >> 8u) & 255u) * 0.0039215688593685626983642578125, float((colorSTsSRV._m0[_124].Color >> 16u) & 255u) * 0.0039215688593685626983642578125, _159).zyxw;
    _170.x = float(int(_118 != _120));
    float2 _178 = (_170.xy * 2.0) - float2(1.0);
    float2 _182 = _178 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _184 = _178 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _188 = _130.xyz;
    float3 _189 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _188;
    float3 _195 = _188 + ((_136 * _182.x) + (_142 * _182.y));
    float4 _196 = float4(_195.x, _195.y, _195.z, _130.w);
    float3 _197 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _195;
    float3 _198 = cross(_142, _136);
    float3 _203 = _198 * float(int(sign(dot(_197, _198))));
    float4 _282;
    float3 _283;
    float4 _284;
    float4 _285;
    float4 _286;
    if (dot(_184, _184) != 0.0)
    {
        float4 _245;
        float4 _246;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _213 = length(_136);
            float _214 = length(_142);
            float _215 = precise::min(_213, _214);
            float3 _224 = (_136 * ((_184.x * _215) / _213)) + (_142 * ((_184.y * _215) / _214));
            float _225 = dot(_224, _224);
            float _228 = _225 / precise::max(_225, dot(_189, _189));
            float3 _237 = _195.xyz + (((_189 * _228) + (_224 * (1.0 - sqrt(1.0 - _228)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _244 = _171;
            _244.w = _159 * mix(1.0, fast::clamp(2.0 - (_228 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _245 = _244;
            _246 = float4(_237.x, _237.y, _237.z, _130.w);
        }
        else
        {
            _245 = _171;
            _246 = _196;
        }
        float3 _279;
        float4 _280;
        float4 _281;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _256 = (_136 * _184.x) + (_142 * _184.y);
            float3 _261 = (_256 * dot(_197, _197)) - (_197 * dot(_197, _256));
            float3 _267 = mix(_203 * length(_261), _261 * length(_203), float3(ParticleParamsCB.particleParams.curvature));
            float3 _269 = _267.xyz;
            float3 _270 = cross(_203, _269);
            float _271 = dot(_203, _269);
            float3 _274 = (_136 * _271) + cross(_270, _136);
            _279 = (_142 * _271) + cross(_270, _142);
            _280 = float4(_274.x, _274.y, _274.z, float4(0.0).w);
            _281 = float4(_267.x, _267.y, _267.z, float4(0.0).w);
        }
        else
        {
            _279 = _105;
            _280 = float4(0.0);
            _281 = float4(0.0);
        }
        _282 = _245;
        _283 = _279;
        _284 = _280;
        _285 = _281;
        _286 = _246;
    }
    else
    {
        _282 = _171;
        _283 = _105;
        _284 = float4(0.0);
        _285 = float4(0.0);
        _286 = _196;
    }
    bool _290 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _301;
    float4 _302;
    if (_290)
    {
        float3 _298;
        if (dot(_203, _189) < 0.0)
        {
            _298 = -_203;
        }
        else
        {
            _298 = _203;
        }
        _301 = float4(_136.x, _136.y, _136.z, _284.w);
        _302 = float4(_298.x, _298.y, _298.z, _285.w);
    }
    else
    {
        _301 = _284;
        _302 = _285;
    }
    float3 _306 = fast::normalize(_302.xyz);
    float4 _307 = float4(_306.x, _306.y, _306.z, _302.w);
    float3 _309 = fast::normalize(_301.xyz);
    float4 _310 = float4(_309.x, _309.y, _309.z, _301.w);
    float3 _311 = fast::normalize(select(_283, _142, bool3(_290)));
    _307.w = _311.x;
    _310.w = _311.y;
    float4 _317;
    _317.w = _311.z;
    float2 _324 = _170.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _325 = float4(_324.x, _324.y, _170.x, _170.y);
    float _328 = float(colorSTsSRV._m0[_124].baseTC & 255u) * ParticleParamsCB.particleParams.tileSize.x;
    _325.x = _324.x + fract(_328);
    _325.y = (_324.y + (floor(_328) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _351 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _282.www);
    float4 _352 = float4(_351.x, _351.y, _351.z, float4(0.0).w);
    float _357 = precise::max(precise::min(_351.z, 1.0 - _351.y), 0.001000000047497451305389404296875);
    _352.z = _357;
    _352.x = _351.x / _357;
    float3 _367 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _374 = dot(_367, float3(1.0));
    float4 _379 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_367, _374);
    float3 _380 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _374;
    float _382 = length(float4(_380.x, _380.y, _380.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _385 = _382 * (1.0 / _379.w);
    float3 _410 = _286.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _444 = CBPerPassForward.cbFog.vfParams.x * _410.z;
    float _454;
    if (abs(_444) > 0.00999999977648258209228515625)
    {
        _454 = (exp(_444 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _444;
    }
    else
    {
        _454 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _455 = length(_410);
    float _465 = fast::clamp((_455 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _479 = fast::clamp((_286.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _286 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _325;
    out.out_var_TEXCOORD1 = _352;
    out.out_var_TEXCOORD2 = float4(_286.x, _286.y, _286.z, _317.w);
    out.out_var_TEXCOORD3 = _310;
    out.out_var_TEXCOORD4 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_479 * (2.0 - _479)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_455 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_410), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_454 * (_455 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_465 * (2.0 - _465)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD5 = _307;
    out.out_var_TEXCOORD6 = _282;
    out.out_var_TEXCOORD7 = float4((_379 * _385).xyz, 1.0);
    out.out_var_TEXCOORD8 = float4((_380.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _382), (1.0 - _385) * 0.25);
    return out;
}

