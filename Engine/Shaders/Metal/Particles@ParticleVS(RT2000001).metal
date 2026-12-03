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

constant float3 _84 = {};
constant float4 _85 = {};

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

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]])
{
    ParticleVS_out out = {};
    float4 _93 = in.in_var_COLOR.zyxw;
    float2 _96 = (in.in_var_TEXCOORD.zy * 2.0) - float2(1.0);
    float2 _100 = _96 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _102 = _96 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _107 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _113 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _100.x) + (in.in_var_AXIS1 * _100.y));
    float4 _114 = float4(_113.x, _113.y, _113.z, in.in_var_POSITION.w);
    float3 _115 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _113;
    float3 _116 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _121 = _116 * float(int(sign(dot(_115, _116))));
    float4 _201;
    float3 _202;
    float4 _203;
    float4 _204;
    float4 _205;
    if (dot(_102, _102) != 0.0)
    {
        float4 _164;
        float4 _165;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _131 = length(in.in_var_AXIS0);
            float _132 = length(in.in_var_AXIS1);
            float _133 = precise::min(_131, _132);
            float3 _142 = (in.in_var_AXIS0 * ((_102.x * _133) / _131)) + (in.in_var_AXIS1 * ((_102.y * _133) / _132));
            float _143 = dot(_142, _142);
            float _146 = _143 / precise::max(_143, dot(_107, _107));
            float3 _155 = _113.xyz + (((_107 * _146) + (_142 * (1.0 - sqrt(1.0 - _146)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _163 = _93;
            _163.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_146 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _164 = _163;
            _165 = float4(_155.x, _155.y, _155.z, in.in_var_POSITION.w);
        }
        else
        {
            _164 = _93;
            _165 = _114;
        }
        float3 _198;
        float4 _199;
        float4 _200;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _175 = (in.in_var_AXIS0 * _102.x) + (in.in_var_AXIS1 * _102.y);
            float3 _180 = (_175 * dot(_115, _115)) - (_115 * dot(_115, _175));
            float3 _186 = mix(_121 * length(_180), _180 * length(_121), float3(ParticleParamsCB.particleParams.curvature));
            float3 _188 = _186.xyz;
            float3 _189 = cross(_121, _188);
            float _190 = dot(_121, _188);
            float3 _193 = (in.in_var_AXIS0 * _190) + cross(_189, in.in_var_AXIS0);
            _198 = (in.in_var_AXIS1 * _190) + cross(_189, in.in_var_AXIS1);
            _199 = float4(_193.x, _193.y, _193.z, float4(0.0).w);
            _200 = float4(_186.x, _186.y, _186.z, float4(0.0).w);
        }
        else
        {
            _198 = _84;
            _199 = float4(0.0);
            _200 = float4(0.0);
        }
        _201 = _164;
        _202 = _198;
        _203 = _199;
        _204 = _200;
        _205 = _165;
    }
    else
    {
        _201 = _93;
        _202 = _84;
        _203 = float4(0.0);
        _204 = float4(0.0);
        _205 = _114;
    }
    bool _209 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _220;
    float4 _221;
    if (_209)
    {
        float3 _217;
        if (dot(_121, _107) < 0.0)
        {
            _217 = -_121;
        }
        else
        {
            _217 = _121;
        }
        _220 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _203.w);
        _221 = float4(_217.x, _217.y, _217.z, _204.w);
    }
    else
    {
        _220 = _203;
        _221 = _204;
    }
    float3 _225 = fast::normalize(_221.xyz);
    float4 _226 = float4(_225.x, _225.y, _225.z, _221.w);
    float3 _228 = fast::normalize(_220.xyz);
    float4 _229 = float4(_228.x, _228.y, _228.z, _220.w);
    float3 _230 = fast::normalize(select(_202, in.in_var_AXIS1, bool3(_209)));
    _226.w = _230.x;
    _229.w = _230.y;
    float4 _236;
    _236.w = _230.z;
    float2 _243 = in.in_var_TEXCOORD.zy * ParticleParamsCB.particleParams.tileSize;
    float4 _244 = float4(_243.x, _243.y, in.in_var_TEXCOORD.z, in.in_var_TEXCOORD.y);
    float _249 = (in.in_var_TEXCOORD.x * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _244.x = _243.x + fract(_249);
    _244.y = (_243.y + (floor(_249) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _272 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _201.www);
    float4 _273 = float4(_272.x, _272.y, _272.z, float4(0.0).w);
    float _278 = precise::max(precise::min(_272.z, 1.0 - _272.y), 0.001000000047497451305389404296875);
    _273.z = _278;
    _273.x = _272.x / _278;
    float3 _288 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _295 = dot(_288, float3(1.0));
    float4 _300 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_288, _295);
    float3 _301 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _295;
    float _303 = length(float4(_301.x, _301.y, _301.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _306 = _303 * (1.0 / _300.w);
    float3 _331 = _205.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _365 = CBPerPassForward.cbFog.vfParams.x * _331.z;
    float _375;
    if (abs(_365) > 0.00999999977648258209228515625)
    {
        _375 = (exp(_365 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _365;
    }
    else
    {
        _375 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _376 = length(_331);
    float _386 = fast::clamp((_376 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _400 = fast::clamp((_205.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _205 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _244;
    out.out_var_TEXCOORD1 = _273;
    out.out_var_TEXCOORD2 = float4(_205.x, _205.y, _205.z, _236.w);
    out.out_var_TEXCOORD3 = _229;
    out.out_var_TEXCOORD4 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_400 * (2.0 - _400)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_376 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_331), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_375 * (_376 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_386 * (2.0 - _386)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD5 = _226;
    out.out_var_TEXCOORD6 = _201;
    out.out_var_TEXCOORD7 = float4((_300 * _306).xyz, 1.0);
    out.out_var_TEXCOORD8 = float4((_301.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _303), (1.0 - _306) * 0.25);
    return out;
}

