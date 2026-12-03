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

constant float3 _104 = {};
constant float4 _105 = {};

constant spvUnsafeArray<float2, 8> _102 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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
    float4 _114 = in.in_var_TEXCOORD.zyxw;
    float4 _132;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _132 = float4(_102[gl_VertexIndex].x, _102[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _114.x = float(gl_VertexIndex & 1u);
        _114.y = float(int((gl_VertexIndex & 2u) != 0u));
        _132 = _114;
    }
    float2 _135 = (_132.xy * 2.0) - float2(1.0);
    float2 _139 = _135 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _141 = _135 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _146 = CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_POSITION.xyz;
    float3 _152 = in.in_var_POSITION.xyz + ((in.in_var_AXIS0 * _139.x) + (in.in_var_AXIS1 * _139.y));
    float4 _153 = float4(_152.x, _152.y, _152.z, in.in_var_POSITION.w);
    float3 _154 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _152;
    float3 _155 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _160 = _155 * float(int(sign(dot(_154, _155))));
    float4 _240;
    float3 _241;
    float4 _242;
    float4 _243;
    float4 _244;
    if (dot(_141, _141) != 0.0)
    {
        float4 _203;
        float4 _204;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _170 = length(in.in_var_AXIS0);
            float _171 = length(in.in_var_AXIS1);
            float _172 = precise::min(_170, _171);
            float3 _181 = (in.in_var_AXIS0 * ((_141.x * _172) / _170)) + (in.in_var_AXIS1 * ((_141.y * _172) / _171));
            float _182 = dot(_181, _181);
            float _185 = _182 / precise::max(_182, dot(_146, _146));
            float3 _194 = _152.xyz + (((_146 * _185) + (_181 * (1.0 - sqrt(1.0 - _185)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _202;
            _202.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_185 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _203 = _202;
            _204 = float4(_194.x, _194.y, _194.z, in.in_var_POSITION.w);
        }
        else
        {
            _203 = in.in_var_COLOR.zyxw;
            _204 = _153;
        }
        float3 _237;
        float4 _238;
        float4 _239;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _214 = (in.in_var_AXIS0 * _141.x) + (in.in_var_AXIS1 * _141.y);
            float3 _219 = (_214 * dot(_154, _154)) - (_154 * dot(_154, _214));
            float3 _225 = mix(_160 * length(_219), _219 * length(_160), float3(ParticleParamsCB.particleParams.curvature));
            float3 _227 = _225.xyz;
            float3 _228 = cross(_160, _227);
            float _229 = dot(_160, _227);
            float3 _232 = (in.in_var_AXIS0 * _229) + cross(_228, in.in_var_AXIS0);
            _237 = (in.in_var_AXIS1 * _229) + cross(_228, in.in_var_AXIS1);
            _238 = float4(_232.x, _232.y, _232.z, float4(0.0).w);
            _239 = float4(_225.x, _225.y, _225.z, float4(0.0).w);
        }
        else
        {
            _237 = _104;
            _238 = float4(0.0);
            _239 = float4(0.0);
        }
        _240 = _203;
        _241 = _237;
        _242 = _238;
        _243 = _239;
        _244 = _204;
    }
    else
    {
        _240 = in.in_var_COLOR.zyxw;
        _241 = _104;
        _242 = float4(0.0);
        _243 = float4(0.0);
        _244 = _153;
    }
    bool _248 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _259;
    float4 _260;
    if (_248)
    {
        float3 _256;
        if (dot(_160, _146) < 0.0)
        {
            _256 = -_160;
        }
        else
        {
            _256 = _160;
        }
        _259 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _242.w);
        _260 = float4(_256.x, _256.y, _256.z, _243.w);
    }
    else
    {
        _259 = _242;
        _260 = _243;
    }
    float3 _264 = fast::normalize(_260.xyz);
    float4 _265 = float4(_264.x, _264.y, _264.z, _260.w);
    float3 _267 = fast::normalize(_259.xyz);
    float4 _268 = float4(_267.x, _267.y, _267.z, _259.w);
    float3 _269 = fast::normalize(select(_241, in.in_var_AXIS1, bool3(_248)));
    _265.w = _269.x;
    _268.w = _269.y;
    float4 _275;
    _275.w = _269.z;
    float3 _285 = _244.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float4 _289 = float4(_285.x, _285.y, _285.z, _244.w) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    float2 _292 = _132.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _293 = float4(_292.x, _292.y, _132.x, _132.y);
    float _298 = (_132.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _293.x = _292.x + fract(_298);
    _293.y = (_292.y + (floor(_298) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _321 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _240.www);
    float4 _322 = float4(_321.x, _321.y, _321.z, float4(0.0).w);
    float _327 = precise::max(precise::min(_321.z, 1.0 - _321.y), 0.001000000047497451305389404296875);
    _322.z = _327;
    _322.x = _321.x / _327;
    float3 _337 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _344 = dot(_337, float3(1.0));
    float4 _349 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_337, _344);
    float3 _350 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _344;
    float _352 = length(float4(_350.x, _350.y, _350.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _355 = _352 * (1.0 / _349.w);
    float _405 = CBPerPassForward.cbFog.vfParams.x * _285.z;
    float _415;
    if (abs(_405) > 0.00999999977648258209228515625)
    {
        _415 = (exp(_405 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _405;
    }
    else
    {
        _415 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _416 = length(_285);
    float _426 = fast::clamp((_416 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _440 = fast::clamp((_244.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _289;
    out.out_var_TEXCOORD0 = _293;
    out.out_var_TEXCOORD1 = _322;
    out.out_var_TEXCOORD2 = float4(_244.x, _244.y, _244.z, _275.w);
    out.out_var_TEXCOORD3 = _268;
    out.out_var_TEXCOORD4 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_440 * (2.0 - _440)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_416 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_285), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_415 * (_416 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_426 * (2.0 - _426)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD5 = _265;
    out.out_var_TEXCOORD6 = mix(float4(1.0, 1.0, 0.0, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(_289.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    out.out_var_TEXCOORD7 = float4((_349 * _355).xyz, 1.0);
    out.out_var_TEXCOORD8 = float4((_350.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _352), (1.0 - _355) * 0.25);
    return out;
}

