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

constant float3 _118 = {};
constant float _119 = {};
constant float4 _120 = {};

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

vertex ParticlePulledVS_out ParticlePulledVS(constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleInstance& ParticleInstance [[buffer(1)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(2)]], const device type_StructuredBuffer_SParticlePosition& positionsSRV [[buffer(3)]], const device type_StructuredBuffer_SParticleAxes& axesSRV [[buffer(4)]], const device type_StructuredBuffer_SParticleColorST& colorSTsSRV [[buffer(5)]], const device type_StructuredBuffer_SLightVolumeInfo& lightVolumeInfos [[buffer(6)]], const device type_StructuredBuffer_SLightVolumeRange& lightVolumeRanges [[buffer(7)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(8)]], uint gl_VertexIndex [[vertex_id]])
{
    ParticlePulledVS_out out = {};
    uint _127 = (gl_VertexIndex >> 1u) + ParticleInstance.particleInstance.vertexOffset;
    bool _131 = (colorSTsSRV._m0[_127].baseTC & 65536u) != 0u;
    bool _133 = (gl_VertexIndex & 1u) != 0u;
    uint _137 = _127 + uint(int(_131 && _133));
    float4 _143 = float4(positionsSRV._m0[_137].position.x, positionsSRV._m0[_137].position.y, positionsSRV._m0[_137].position.z, 1.0);
    float3 _149 = float3(axesSRV._m0[_137].XAxis.x, axesSRV._m0[_137].XAxis.y, axesSRV._m0[_137].XAxis.z);
    float3 _155 = float3(axesSRV._m0[_137].YAxis.x, axesSRV._m0[_137].YAxis.y, axesSRV._m0[_137].YAxis.z);
    float _172 = float((colorSTsSRV._m0[_137].Color >> 24u) & 255u) * 0.0039215688593685626983642578125;
    float4 _183 = float4(_119, float((colorSTsSRV._m0[_137].baseTC >> 8u) & 255u) * 0.0039215688593685626983642578125, _119, _119).zyxw;
    float4 _184 = float4(float(colorSTsSRV._m0[_137].Color & 255u) * 0.0039215688593685626983642578125, float((colorSTsSRV._m0[_137].Color >> 8u) & 255u) * 0.0039215688593685626983642578125, float((colorSTsSRV._m0[_137].Color >> 16u) & 255u) * 0.0039215688593685626983642578125, _172).zyxw;
    _183.x = float(int(_131 != _133));
    float2 _191 = (_183.xy * 2.0) - float2(1.0);
    float2 _195 = _191 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _197 = _191 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _201 = _143.xyz;
    float3 _202 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _201;
    float3 _208 = _201 + ((_149 * _195.x) + (_155 * _195.y));
    float4 _209 = float4(_208.x, _208.y, _208.z, _143.w);
    float3 _210 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _208;
    float3 _211 = cross(_155, _149);
    float3 _216 = _211 * float(int(sign(dot(_210, _211))));
    float4 _295;
    float3 _296;
    float4 _297;
    float4 _298;
    float4 _299;
    if (dot(_197, _197) != 0.0)
    {
        float4 _258;
        float4 _259;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _226 = length(_149);
            float _227 = length(_155);
            float _228 = precise::min(_226, _227);
            float3 _237 = (_149 * ((_197.x * _228) / _226)) + (_155 * ((_197.y * _228) / _227));
            float _238 = dot(_237, _237);
            float _241 = _238 / precise::max(_238, dot(_202, _202));
            float3 _250 = _208.xyz + (((_202 * _241) + (_237 * (1.0 - sqrt(1.0 - _241)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _257 = _184;
            _257.w = _172 * mix(1.0, fast::clamp(2.0 - (_241 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _258 = _257;
            _259 = float4(_250.x, _250.y, _250.z, _143.w);
        }
        else
        {
            _258 = _184;
            _259 = _209;
        }
        float3 _292;
        float4 _293;
        float4 _294;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _269 = (_149 * _197.x) + (_155 * _197.y);
            float3 _274 = (_269 * dot(_210, _210)) - (_210 * dot(_210, _269));
            float3 _280 = mix(_216 * length(_274), _274 * length(_216), float3(ParticleParamsCB.particleParams.curvature));
            float3 _282 = _280.xyz;
            float3 _283 = cross(_216, _282);
            float _284 = dot(_216, _282);
            float3 _287 = (_149 * _284) + cross(_283, _149);
            _292 = (_155 * _284) + cross(_283, _155);
            _293 = float4(_287.x, _287.y, _287.z, float4(0.0).w);
            _294 = float4(_280.x, _280.y, _280.z, float4(0.0).w);
        }
        else
        {
            _292 = _118;
            _293 = float4(0.0);
            _294 = float4(0.0);
        }
        _295 = _258;
        _296 = _292;
        _297 = _293;
        _298 = _294;
        _299 = _259;
    }
    else
    {
        _295 = _184;
        _296 = _118;
        _297 = float4(0.0);
        _298 = float4(0.0);
        _299 = _209;
    }
    bool _303 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _314;
    float4 _315;
    if (_303)
    {
        float3 _311;
        if (dot(_216, _202) < 0.0)
        {
            _311 = -_216;
        }
        else
        {
            _311 = _216;
        }
        _314 = float4(_149.x, _149.y, _149.z, _297.w);
        _315 = float4(_311.x, _311.y, _311.z, _298.w);
    }
    else
    {
        _314 = _297;
        _315 = _298;
    }
    float3 _319 = fast::normalize(_315.xyz);
    float4 _320 = float4(_319.x, _319.y, _319.z, _315.w);
    float3 _322 = fast::normalize(_314.xyz);
    float4 _323 = float4(_322.x, _322.y, _322.z, _314.w);
    float3 _324 = fast::normalize(select(_296, _155, bool3(_303)));
    _320.w = _324.x;
    _323.w = _324.y;
    float4 _330;
    _330.w = _324.z;
    float2 _337 = _183.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _338 = float4(_337.x, _337.y, _183.x, _183.y);
    float _341 = float(colorSTsSRV._m0[_137].baseTC & 255u) * ParticleParamsCB.particleParams.tileSize.x;
    _338.x = _337.x + fract(_341);
    _338.y = (_337.y + (floor(_341) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _364 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _295.www);
    float4 _365 = float4(_364.x, _364.y, _364.z, float4(0.0).w);
    float _370 = precise::max(precise::min(_364.z, 1.0 - _364.y), 0.001000000047497451305389404296875);
    _365.z = _370;
    _365.x = _364.x / _370;
    float4 _385;
    float4 _388;
    _385 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    _388 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    float4 _386;
    float4 _389;
    for (uint _390 = lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].begin; _390 < lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].end; _385 = _386, _388 = _389, _390++)
    {
        float3 _403 = float3(lightVolumeInfos._m0[_390].wPosition) - _299.xyz;
        float _404 = length(_403);
        float _408 = fast::clamp((lightVolumeInfos._m0[_390].radius - _404) * (5.0 / lightVolumeInfos._m0[_390].radius), 0.0, 1.0);
        float _412 = 1.0 + (precise::max(_404 - lightVolumeInfos._m0[_390].bulbRadius, 0.0) / lightVolumeInfos._m0[_390].bulbRadius);
        float _415 = (_408 * _408) / (_412 * _412);
        float3 _416 = fast::normalize(_403);
        float _429;
        if (lightVolumeInfos._m0[_390].projectorCosAngle > 0.0)
        {
            _429 = _415 * fast::clamp((fast::clamp(dot(-_416, float3(lightVolumeInfos._m0[_390].wProjectorDirection)), 0.0, 1.0) - lightVolumeInfos._m0[_390].projectorCosAngle) / fast::clamp(1.0 - lightVolumeInfos._m0[_390].projectorCosAngle, 0.0, 1.0), 0.0, 1.0);
        }
        else
        {
            _429 = _415;
        }
        float3 _430 = float3(lightVolumeInfos._m0[_390].cColor) * _429;
        float _431 = dot(_430, float3(1.0));
        _386 = _385 + float4(_430, _431);
        float3 _438 = _388.xyz + (_416 * _431);
        _389 = float4(_438.x, _438.y, _438.z, _388.w);
    }
    float3 _442 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _449 = dot(_442, float3(1.0));
    float4 _454 = _385 + float4(_442, _449);
    float3 _457 = _388.xyz + (float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _449);
    float _459 = length(float4(_457.x, _457.y, _457.z, _388.w));
    float _462 = _459 * (1.0 / _454.w);
    float3 _487 = _299.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _521 = CBPerPassForward.cbFog.vfParams.x * _487.z;
    float _531;
    if (abs(_521) > 0.00999999977648258209228515625)
    {
        _531 = (exp(_521 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _521;
    }
    else
    {
        _531 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _532 = length(_487);
    float _542 = fast::clamp((_532 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _556 = fast::clamp((_299.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _299 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _338;
    out.out_var_TEXCOORD1 = _365;
    out.out_var_TEXCOORD2 = float4(_299.x, _299.y, _299.z, _330.w);
    out.out_var_TEXCOORD3 = _323;
    out.out_var_TEXCOORD4 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_556 * (2.0 - _556)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_532 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_487), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_531 * (_532 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_542 * (2.0 - _542)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD5 = _320;
    out.out_var_TEXCOORD6 = _295;
    out.out_var_TEXCOORD7 = float4((_454 * _462).xyz, 1.0);
    out.out_var_TEXCOORD8 = float4((_457.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _459), (1.0 - _462) * 0.25);
    return out;
}

