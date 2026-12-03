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

constant float3 _106 = {};
constant float4 _107 = {};

constant spvUnsafeArray<float2, 8> _104 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], uint gl_VertexIndex [[vertex_id]])
{
    ParticleVS_out out = {};
    float4 _110 = in.in_var_POSITION;
    float4 _116 = in.in_var_TEXCOORD.zyxw;
    float3 _122 = (in.in_var_AXIS0 + in.in_var_AXIS1) * (0.5 * ParticleParamsCB.particleParams.softnessMultiplier);
    float _123 = dot(_122, _122);
    _110.w = 3.4028234663852885981170418348452e+38;
    float4 _130;
    if (_123 > 0.0)
    {
        float4 _129 = _110;
        _129.w = 1.0 / _123;
        _130 = _129;
    }
    else
    {
        _130 = _110;
    }
    float4 _147;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _147 = float4(_104[gl_VertexIndex].x, _104[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _116.x = float(gl_VertexIndex & 1u);
        _116.y = float(int((gl_VertexIndex & 2u) != 0u));
        _147 = _116;
    }
    float4 _149 = _130;
    _149.w = 1.0;
    float2 _152 = (_147.xy * 2.0) - float2(1.0);
    float2 _156 = _152 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _158 = _152 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _163 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _149.xyz;
    float3 _169 = _149.xyz + ((in.in_var_AXIS0 * _156.x) + (in.in_var_AXIS1 * _156.y));
    float4 _170 = float4(_169.x, _169.y, _169.z, _149.w);
    float3 _171 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _169;
    float3 _172 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _177 = _172 * float(int(sign(dot(_171, _172))));
    float4 _257;
    float4 _258;
    float3 _259;
    float4 _260;
    float4 _261;
    if (dot(_158, _158) != 0.0)
    {
        float4 _220;
        float4 _221;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _187 = length(in.in_var_AXIS0);
            float _188 = length(in.in_var_AXIS1);
            float _189 = precise::min(_187, _188);
            float3 _198 = (in.in_var_AXIS0 * ((_158.x * _189) / _187)) + (in.in_var_AXIS1 * ((_158.y * _189) / _188));
            float _199 = dot(_198, _198);
            float _202 = _199 / precise::max(_199, dot(_163, _163));
            float3 _211 = _169.xyz + (((_163 * _202) + (_198 * (1.0 - sqrt(1.0 - _202)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _219;
            _219.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_202 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _220 = _219;
            _221 = float4(_211.x, _211.y, _211.z, _149.w);
        }
        else
        {
            _220 = in.in_var_COLOR.zyxw;
            _221 = _170;
        }
        float3 _254;
        float4 _255;
        float4 _256;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _231 = (in.in_var_AXIS0 * _158.x) + (in.in_var_AXIS1 * _158.y);
            float3 _236 = (_231 * dot(_171, _171)) - (_171 * dot(_171, _231));
            float3 _242 = mix(_177 * length(_236), _236 * length(_177), float3(ParticleParamsCB.particleParams.curvature));
            float3 _244 = _242.xyz;
            float3 _245 = cross(_177, _244);
            float _246 = dot(_177, _244);
            float3 _249 = (in.in_var_AXIS0 * _246) + cross(_245, in.in_var_AXIS0);
            _254 = (in.in_var_AXIS1 * _246) + cross(_245, in.in_var_AXIS1);
            _255 = float4(_249.x, _249.y, _249.z, float4(0.0).w);
            _256 = float4(_242.x, _242.y, _242.z, float4(0.0).w);
        }
        else
        {
            _254 = _106;
            _255 = float4(0.0);
            _256 = float4(0.0);
        }
        _257 = _220;
        _258 = _221;
        _259 = _254;
        _260 = _255;
        _261 = _256;
    }
    else
    {
        _257 = in.in_var_COLOR.zyxw;
        _258 = _170;
        _259 = _106;
        _260 = float4(0.0);
        _261 = float4(0.0);
    }
    bool _265 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _276;
    float4 _277;
    if (_265)
    {
        float3 _273;
        if (dot(_177, _163) < 0.0)
        {
            _273 = -_177;
        }
        else
        {
            _273 = _177;
        }
        _276 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _260.w);
        _277 = float4(_273.x, _273.y, _273.z, _261.w);
    }
    else
    {
        _276 = _260;
        _277 = _261;
    }
    float3 _281 = fast::normalize(_277.xyz);
    float4 _282 = float4(_281.x, _281.y, _281.z, _277.w);
    float3 _284 = fast::normalize(_276.xyz);
    float4 _285 = float4(_284.x, _284.y, _284.z, _276.w);
    float3 _286 = fast::normalize(select(_259, in.in_var_AXIS1, bool3(_265)));
    _282.w = _286.x;
    _285.w = _286.y;
    float4 _292;
    _292.w = _286.z;
    float4 _296 = _258 * CBPerViewGlobal.CV_ViewProjMatr;
    float2 _299 = _147.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _300 = float4(_299.x, _299.y, _147.x, _147.y);
    float _305 = (_147.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _300.x = _299.x + fract(_305);
    _300.y = (_299.y + (floor(_305) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _328 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _257.www);
    float4 _329 = float4(_328.x, _328.y, _328.z, float4(0.0).w);
    float _334 = precise::max(precise::min(_328.z, 1.0 - _328.y), 0.001000000047497451305389404296875);
    _329.z = _334;
    _329.x = _328.x / _334;
    float3 _344 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _351 = dot(_344, float3(1.0));
    float4 _356 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_344, _351);
    float3 _357 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _351;
    float _359 = length(float4(_357.x, _357.y, _357.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _362 = _359 * (1.0 / _356.w);
    _329.w = _130.w;
    float3 _388 = _258.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _422 = CBPerPassForward.cbFog.vfParams.x * _388.z;
    float _432;
    if (abs(_422) > 0.00999999977648258209228515625)
    {
        _432 = (exp(_422 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _422;
    }
    else
    {
        _432 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _433 = length(_388);
    float _443 = fast::clamp((_433 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _457 = fast::clamp((_258.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _296;
    out.out_var_TEXCOORD0 = _300;
    out.out_var_TEXCOORD1 = _329;
    out.out_var_TEXCOORD2 = float4(_258.x, _258.y, _258.z, _292.w);
    out.out_var_TEXCOORD3 = _285;
    out.out_var_TEXCOORD4 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_457 * (2.0 - _457)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_433 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_388), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_432 * (_433 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_443 * (2.0 - _443)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD5 = _282;
    out.out_var_TEXCOORD6 = mix(float4(1.0, 1.0, 0.0, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(_296.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    out.out_var_TEXCOORD7 = float4((_356 * _362).xyz, 1.0);
    out.out_var_TEXCOORD8 = float4((_357.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _359), (1.0 - _362) * 0.25);
    return out;
}

