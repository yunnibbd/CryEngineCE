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

constant float3 _109 = {};
constant float _110 = {};
constant float4 _111 = {};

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
    uint _118 = (gl_VertexIndex >> 1u) + ParticleInstance.particleInstance.vertexOffset;
    bool _122 = (colorSTsSRV._m0[_118].baseTC & 65536u) != 0u;
    bool _124 = (gl_VertexIndex & 1u) != 0u;
    uint _128 = _118 + uint(int(_122 && _124));
    float4 _134 = float4(positionsSRV._m0[_128].position.x, positionsSRV._m0[_128].position.y, positionsSRV._m0[_128].position.z, 1.0);
    float3 _140 = float3(axesSRV._m0[_128].XAxis.x, axesSRV._m0[_128].XAxis.y, axesSRV._m0[_128].XAxis.z);
    float3 _146 = float3(axesSRV._m0[_128].YAxis.x, axesSRV._m0[_128].YAxis.y, axesSRV._m0[_128].YAxis.z);
    float _152 = float((colorSTsSRV._m0[_128].Color >> 24u) & 255u) * 0.0039215688593685626983642578125;
    float4 _163 = float4(_110, float((colorSTsSRV._m0[_128].baseTC >> 8u) & 255u) * 0.0039215688593685626983642578125, _110, _110).zyxw;
    float4 _164 = float4(_110, _110, _110, _152).zyxw;
    _163.x = float(int(_122 != _124));
    float2 _173 = (_163.xy * 2.0) - float2(1.0);
    float2 _177 = _173 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _179 = _173 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _183 = _134.xyz;
    float3 _184 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _183;
    float3 _190 = _183 + ((_140 * _177.x) + (_146 * _177.y));
    float4 _191 = float4(_190.x, _190.y, _190.z, _134.w);
    float3 _192 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _190;
    float3 _193 = cross(_146, _140);
    float3 _198 = _193 * float(int(sign(dot(_192, _193))));
    float4 _277;
    float3 _278;
    float4 _279;
    float4 _280;
    float4 _281;
    if (dot(_179, _179) != 0.0)
    {
        float4 _240;
        float4 _241;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _208 = length(_140);
            float _209 = length(_146);
            float _210 = precise::min(_208, _209);
            float3 _219 = (_140 * ((_179.x * _210) / _208)) + (_146 * ((_179.y * _210) / _209));
            float _220 = dot(_219, _219);
            float _223 = _220 / precise::max(_220, dot(_184, _184));
            float3 _232 = _190.xyz + (((_184 * _223) + (_219 * (1.0 - sqrt(1.0 - _223)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _239;
            _239.w = _152 * mix(1.0, fast::clamp(2.0 - (_223 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _240 = _239;
            _241 = float4(_232.x, _232.y, _232.z, _134.w);
        }
        else
        {
            _240 = _164;
            _241 = _191;
        }
        float3 _274;
        float4 _275;
        float4 _276;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _251 = (_140 * _179.x) + (_146 * _179.y);
            float3 _256 = (_251 * dot(_192, _192)) - (_192 * dot(_192, _251));
            float3 _262 = mix(_198 * length(_256), _256 * length(_198), float3(ParticleParamsCB.particleParams.curvature));
            float3 _264 = _262.xyz;
            float3 _265 = cross(_198, _264);
            float _266 = dot(_198, _264);
            float3 _269 = (_140 * _266) + cross(_265, _140);
            _274 = (_146 * _266) + cross(_265, _146);
            _275 = float4(_269.x, _269.y, _269.z, float4(0.0).w);
            _276 = float4(_262.x, _262.y, _262.z, float4(0.0).w);
        }
        else
        {
            _274 = _109;
            _275 = float4(0.0);
            _276 = float4(0.0);
        }
        _277 = _240;
        _278 = _274;
        _279 = _275;
        _280 = _276;
        _281 = _241;
    }
    else
    {
        _277 = _164;
        _278 = _109;
        _279 = float4(0.0);
        _280 = float4(0.0);
        _281 = _191;
    }
    bool _285 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _296;
    float4 _297;
    if (_285)
    {
        float3 _293;
        if (dot(_198, _184) < 0.0)
        {
            _293 = -_198;
        }
        else
        {
            _293 = _198;
        }
        _296 = float4(_140.x, _140.y, _140.z, _279.w);
        _297 = float4(_293.x, _293.y, _293.z, _280.w);
    }
    else
    {
        _296 = _279;
        _297 = _280;
    }
    float3 _301 = fast::normalize(_297.xyz);
    float4 _302 = float4(_301.x, _301.y, _301.z, _297.w);
    float3 _304 = fast::normalize(_296.xyz);
    float4 _305 = float4(_304.x, _304.y, _304.z, _296.w);
    float3 _306 = fast::normalize(select(_278, _146, bool3(_285)));
    _302.w = _306.x;
    _305.w = _306.y;
    float4 _312;
    _312.w = _306.z;
    float4 _316 = _281 * CBPerViewGlobal.CV_ViewProjMatr;
    float2 _319 = _163.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _320 = float4(_319.x, _319.y, _163.x, _163.y);
    float _323 = float(colorSTsSRV._m0[_128].baseTC & 255u) * ParticleParamsCB.particleParams.tileSize.x;
    _320.x = _319.x + fract(_323);
    _320.y = (_319.y + (floor(_323) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _346 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _277.www);
    float4 _347 = float4(_346.x, _346.y, _346.z, float4(0.0).w);
    float _352 = precise::max(precise::min(_346.z, 1.0 - _346.y), 0.001000000047497451305389404296875);
    _347.z = _352;
    _347.x = _346.x / _352;
    float3 _362 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _369 = dot(_362, float3(1.0));
    float4 _374 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_362, _369);
    float3 _375 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _369;
    float _377 = length(float4(_375.x, _375.y, _375.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _380 = _377 * (1.0 / _374.w);
    float3 _405 = _281.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _439 = CBPerPassForward.cbFog.vfParams.x * _405.z;
    float _449;
    if (abs(_439) > 0.00999999977648258209228515625)
    {
        _449 = (exp(_439 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _439;
    }
    else
    {
        _449 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _450 = length(_405);
    float _460 = fast::clamp((_450 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _474 = fast::clamp((_281.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _316;
    out.out_var_TEXCOORD0 = _320;
    out.out_var_TEXCOORD1 = _347;
    out.out_var_TEXCOORD2 = float4(_281.x, _281.y, _281.z, _312.w);
    out.out_var_TEXCOORD3 = _305;
    out.out_var_TEXCOORD4 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_474 * (2.0 - _474)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_450 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_405), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_449 * (_450 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_460 * (2.0 - _460)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD5 = _302;
    out.out_var_TEXCOORD6 = mix(select(float4(0.0, 1.0, 0.0, 1.0), float4(1.0, 0.0, 0.0, 1.0), bool4(_122)), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(_316.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    out.out_var_TEXCOORD7 = float4((_374 * _380).xyz, 1.0);
    out.out_var_TEXCOORD8 = float4((_375.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _377), (1.0 - _380) * 0.25);
    return out;
}

