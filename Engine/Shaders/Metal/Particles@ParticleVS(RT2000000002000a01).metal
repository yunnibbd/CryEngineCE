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

constant float3 _121 = {};
constant float4 _122 = {};

constant spvUnsafeArray<float2, 8> _118 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], depth2d<float> texShadowMap2 [[texture(0)]], depth2d<float> texShadowMap3 [[texture(1)]], depth2d<float> texShadowMap1 [[texture(2)]], texture2d<float> texCloudShadowMap [[texture(3)]], depth2d<float> texShadowMap0 [[texture(4)]], sampler ssForwardBilinearWrap [[sampler(0)]], sampler ssForwardComparison [[sampler(1)]], uint gl_VertexIndex [[vertex_id]])
{
    ParticleVS_out out = {};
    float4 _125 = in.in_var_POSITION;
    float4 _131 = in.in_var_TEXCOORD.zyxw;
    float4 _132 = in.in_var_COLOR.zyxw;
    float3 _137 = (in.in_var_AXIS0 + in.in_var_AXIS1) * (0.5 * ParticleParamsCB.particleParams.softnessMultiplier);
    float _138 = dot(_137, _137);
    _125.w = 3.4028234663852885981170418348452e+38;
    float4 _145;
    if (_138 > 0.0)
    {
        float4 _144 = _125;
        _144.w = 1.0 / _138;
        _145 = _144;
    }
    else
    {
        _145 = _125;
    }
    float4 _162;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _162 = float4(_118[gl_VertexIndex].x, _118[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _131.x = float(gl_VertexIndex & 1u);
        _131.y = float(int((gl_VertexIndex & 2u) != 0u));
        _162 = _131;
    }
    float4 _164 = _145;
    _164.w = 1.0;
    float2 _167 = (_162.xy * 2.0) - float2(1.0);
    float2 _171 = _167 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _173 = _167 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _178 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _164.xyz;
    float3 _184 = _164.xyz + ((in.in_var_AXIS0 * _171.x) + (in.in_var_AXIS1 * _171.y));
    float4 _185 = float4(_184.x, _184.y, _184.z, _164.w);
    float3 _186 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _184;
    float3 _187 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _192 = _187 * float(int(sign(dot(_186, _187))));
    float4 _272;
    float4 _273;
    float3 _274;
    float4 _275;
    float4 _276;
    if (dot(_173, _173) != 0.0)
    {
        float4 _235;
        float4 _236;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _202 = length(in.in_var_AXIS0);
            float _203 = length(in.in_var_AXIS1);
            float _204 = precise::min(_202, _203);
            float3 _213 = (in.in_var_AXIS0 * ((_173.x * _204) / _202)) + (in.in_var_AXIS1 * ((_173.y * _204) / _203));
            float _214 = dot(_213, _213);
            float _217 = _214 / precise::max(_214, dot(_178, _178));
            float3 _226 = _184.xyz + (((_178 * _217) + (_213 * (1.0 - sqrt(1.0 - _217)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _234 = _132;
            _234.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_217 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _235 = _234;
            _236 = float4(_226.x, _226.y, _226.z, _164.w);
        }
        else
        {
            _235 = _132;
            _236 = _185;
        }
        float3 _269;
        float4 _270;
        float4 _271;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _246 = (in.in_var_AXIS0 * _173.x) + (in.in_var_AXIS1 * _173.y);
            float3 _251 = (_246 * dot(_186, _186)) - (_186 * dot(_186, _246));
            float3 _257 = mix(_192 * length(_251), _251 * length(_192), float3(ParticleParamsCB.particleParams.curvature));
            float3 _259 = _257.xyz;
            float3 _260 = cross(_192, _259);
            float _261 = dot(_192, _259);
            float3 _264 = (in.in_var_AXIS0 * _261) + cross(_260, in.in_var_AXIS0);
            _269 = (in.in_var_AXIS1 * _261) + cross(_260, in.in_var_AXIS1);
            _270 = float4(_264.x, _264.y, _264.z, float4(0.0).w);
            _271 = float4(_257.x, _257.y, _257.z, float4(0.0).w);
        }
        else
        {
            _269 = _121;
            _270 = float4(0.0);
            _271 = float4(0.0);
        }
        _272 = _235;
        _273 = _236;
        _274 = _269;
        _275 = _270;
        _276 = _271;
    }
    else
    {
        _272 = _132;
        _273 = _185;
        _274 = _121;
        _275 = float4(0.0);
        _276 = float4(0.0);
    }
    bool _280 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _291;
    float4 _292;
    if (_280)
    {
        float3 _288;
        if (dot(_192, _178) < 0.0)
        {
            _288 = -_192;
        }
        else
        {
            _288 = _192;
        }
        _291 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _275.w);
        _292 = float4(_288.x, _288.y, _288.z, _276.w);
    }
    else
    {
        _291 = _275;
        _292 = _276;
    }
    float3 _296 = fast::normalize(_292.xyz);
    float4 _297 = float4(_296.x, _296.y, _296.z, _292.w);
    float3 _299 = fast::normalize(_291.xyz);
    float4 _300 = float4(_299.x, _299.y, _299.z, _291.w);
    float3 _301 = fast::normalize(select(_274, in.in_var_AXIS1, bool3(_280)));
    _297.w = _301.x;
    _300.w = _301.y;
    float4 _307;
    _307.w = _301.z;
    float2 _314 = _162.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _315 = float4(_314.x, _314.y, _162.x, _162.y);
    float _320 = (_162.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _315.x = _314.x + fract(_320);
    _315.y = (_314.y + (floor(_320) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _343 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _272.www);
    float4 _344 = float4(_343.x, _343.y, _343.z, float4(0.0).w);
    float _349 = precise::max(precise::min(_343.z, 1.0 - _343.y), 0.001000000047497451305389404296875);
    _344.z = _349;
    _344.x = _343.x / _349;
    uint _380 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _528;
    if (_380 != 0u)
    {
        float4 _387 = float4(_273.xyz, 1.0);
        float4 _389 = _387 * CBPerPassForward.cbShadowSampling.TexGen0;
        float _416;
        bool _417;
        do
        {
            float2 _398 = _389.xy / float2(_389.w);
            float _399 = (_389.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _400 = _398.x;
            float _404 = _398.y;
            if (((((_400 >= 0.0) && (_400 <= 1.0)) && (_404 >= 0.0)) && (_404 <= 1.0)) && (_399 <= 1.0))
            {
                _416 = texShadowMap0.sample_compare(ssForwardComparison, _398.xy, _399, level(0.0));
                _417 = true;
                break;
            }
            _416 = 1.0;
            _417 = false;
            break;
        } while(false);
        float _527;
        if ((!_417) && ((_380 & 2u) != 0u))
        {
            float4 _425 = _387 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _452;
            bool _453;
            do
            {
                float2 _434 = _425.xy / float2(_425.w);
                float _435 = (_425.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _436 = _434.x;
                float _440 = _434.y;
                if (((((_436 >= 0.0) && (_436 <= 1.0)) && (_440 >= 0.0)) && (_440 <= 1.0)) && (_435 <= 1.0))
                {
                    _452 = texShadowMap1.sample_compare(ssForwardComparison, _434.xy, _435, level(0.0));
                    _453 = true;
                    break;
                }
                _452 = 1.0;
                _453 = false;
                break;
            } while(false);
            float _526;
            if ((!_453) && ((_380 & 4u) != 0u))
            {
                float4 _461 = _387 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _488;
                bool _489;
                do
                {
                    float2 _470 = _461.xy / float2(_461.w);
                    float _471 = (_461.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _472 = _470.x;
                    float _476 = _470.y;
                    if (((((_472 >= 0.0) && (_472 <= 1.0)) && (_476 >= 0.0)) && (_476 <= 1.0)) && (_471 <= 1.0))
                    {
                        _488 = texShadowMap2.sample_compare(ssForwardComparison, _470.xy, _471, level(0.0));
                        _489 = true;
                        break;
                    }
                    _488 = 1.0;
                    _489 = false;
                    break;
                } while(false);
                float _525;
                if ((!_489) && ((_380 & 8u) != 0u))
                {
                    float4 _497 = _387 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _524;
                    do
                    {
                        float2 _506 = _497.xy / float2(_497.w);
                        float _507 = (_497.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _508 = _506.x;
                        float _512 = _506.y;
                        if (((((_508 >= 0.0) && (_508 <= 1.0)) && (_512 >= 0.0)) && (_512 <= 1.0)) && (_507 <= 1.0))
                        {
                            _524 = texShadowMap3.sample_compare(ssForwardComparison, _506.xy, _507, level(0.0));
                            break;
                        }
                        _524 = 1.0;
                        break;
                    } while(false);
                    _525 = _524;
                }
                else
                {
                    _525 = _488;
                }
                _526 = _525;
            }
            else
            {
                _526 = _452;
            }
            _527 = _526;
        }
        else
        {
            _527 = _416;
        }
        _528 = _527;
    }
    else
    {
        _528 = 1.0;
    }
    float _563;
    if (true && ((_380 & 32u) != 0u))
    {
        float _557 = fast::clamp(texCloudShadowMap.sample(ssForwardBilinearWrap, float4(((_273.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_273.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _563 = _528 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _557) : _557);
    }
    else
    {
        _563 = _528;
    }
    float4 _564 = float4(0.0);
    _564.w = _563;
    float3 _570 = CBPerViewGlobal.CV_SunColor.xyz * _563;
    float _577 = dot(_570, float3(1.0));
    float4 _582 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_570, _577);
    float3 _583 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _577;
    float _585 = length(float4(_583.x, _583.y, _583.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _588 = _585 * (1.0 / _582.w);
    _344.w = _145.w;
    float3 _614 = _273.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _648 = CBPerPassForward.cbFog.vfParams.x * _614.z;
    float _658;
    if (abs(_648) > 0.00999999977648258209228515625)
    {
        _658 = (exp(_648 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _648;
    }
    else
    {
        _658 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _659 = length(_614);
    float _669 = fast::clamp((_659 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _683 = fast::clamp((_273.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _273 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _315;
    out.out_var_TEXCOORD1 = _564;
    out.out_var_TEXCOORD2 = _344;
    out.out_var_TEXCOORD3 = float4(_273.x, _273.y, _273.z, _307.w);
    out.out_var_TEXCOORD4 = _300;
    out.out_var_TEXCOORD5 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_683 * (2.0 - _683)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_659 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_614), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_658 * (_659 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_669 * (2.0 - _669)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD6 = _297;
    out.out_var_TEXCOORD7 = _272;
    out.out_var_TEXCOORD8 = float4((_582 * _588).xyz, _563);
    out.out_var_TEXCOORD9 = float4((_583.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _585), (1.0 - _588) * 0.25);
    return out;
}

