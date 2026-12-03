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
    float2 _297 = _147.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _298 = float4(_297.x, _297.y, _147.x, _147.y);
    float _303 = (_147.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _298.x = _297.x + fract(_303);
    _298.y = (_297.y + (floor(_303) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _326 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _255.www);
    float4 _327 = float4(_326.x, _326.y, _326.z, float4(0.0).w);
    float _332 = precise::max(precise::min(_326.z, 1.0 - _326.y), 0.001000000047497451305389404296875);
    _327.z = _332;
    _327.x = _326.x / _332;
    uint _363 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _511;
    if (_363 != 0u)
    {
        float4 _370 = float4(_259.xyz, 1.0);
        float4 _372 = _370 * CBPerPassForward.cbShadowSampling.TexGen0;
        float _399;
        bool _400;
        do
        {
            float2 _381 = _372.xy / float2(_372.w);
            float _382 = (_372.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _383 = _381.x;
            float _387 = _381.y;
            if (((((_383 >= 0.0) && (_383 <= 1.0)) && (_387 >= 0.0)) && (_387 <= 1.0)) && (_382 <= 1.0))
            {
                _399 = texShadowMap0.sample_compare(ssForwardComparison, _381.xy, _382, level(0.0));
                _400 = true;
                break;
            }
            _399 = 1.0;
            _400 = false;
            break;
        } while(false);
        float _510;
        if ((!_400) && ((_363 & 2u) != 0u))
        {
            float4 _408 = _370 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _435;
            bool _436;
            do
            {
                float2 _417 = _408.xy / float2(_408.w);
                float _418 = (_408.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _419 = _417.x;
                float _423 = _417.y;
                if (((((_419 >= 0.0) && (_419 <= 1.0)) && (_423 >= 0.0)) && (_423 <= 1.0)) && (_418 <= 1.0))
                {
                    _435 = texShadowMap1.sample_compare(ssForwardComparison, _417.xy, _418, level(0.0));
                    _436 = true;
                    break;
                }
                _435 = 1.0;
                _436 = false;
                break;
            } while(false);
            float _509;
            if ((!_436) && ((_363 & 4u) != 0u))
            {
                float4 _444 = _370 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _471;
                bool _472;
                do
                {
                    float2 _453 = _444.xy / float2(_444.w);
                    float _454 = (_444.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _455 = _453.x;
                    float _459 = _453.y;
                    if (((((_455 >= 0.0) && (_455 <= 1.0)) && (_459 >= 0.0)) && (_459 <= 1.0)) && (_454 <= 1.0))
                    {
                        _471 = texShadowMap2.sample_compare(ssForwardComparison, _453.xy, _454, level(0.0));
                        _472 = true;
                        break;
                    }
                    _471 = 1.0;
                    _472 = false;
                    break;
                } while(false);
                float _508;
                if ((!_472) && ((_363 & 8u) != 0u))
                {
                    float4 _480 = _370 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _507;
                    do
                    {
                        float2 _489 = _480.xy / float2(_480.w);
                        float _490 = (_480.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _491 = _489.x;
                        float _495 = _489.y;
                        if (((((_491 >= 0.0) && (_491 <= 1.0)) && (_495 >= 0.0)) && (_495 <= 1.0)) && (_490 <= 1.0))
                        {
                            _507 = texShadowMap3.sample_compare(ssForwardComparison, _489.xy, _490, level(0.0));
                            break;
                        }
                        _507 = 1.0;
                        break;
                    } while(false);
                    _508 = _507;
                }
                else
                {
                    _508 = _471;
                }
                _509 = _508;
            }
            else
            {
                _509 = _435;
            }
            _510 = _509;
        }
        else
        {
            _510 = _399;
        }
        _511 = _510;
    }
    else
    {
        _511 = 1.0;
    }
    float _546;
    if (true && ((_363 & 32u) != 0u))
    {
        float _540 = fast::clamp(texCloudShadowMap.sample(ssForwardBilinearWrap, float4(((_259.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_259.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _546 = _511 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _540) : _540);
    }
    else
    {
        _546 = _511;
    }
    float4 _547 = float4(0.0);
    _547.w = _546;
    float3 _553 = CBPerViewGlobal.CV_SunColor.xyz * _546;
    float _560 = dot(_553, float3(1.0));
    float4 _565 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_553, _560);
    float3 _566 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _560;
    float _568 = length(float4(_566.x, _566.y, _566.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _571 = _568 * (1.0 / _565.w);
    float3 _596 = _259.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _630 = CBPerPassForward.cbFog.vfParams.x * _596.z;
    float _640;
    if (abs(_630) > 0.00999999977648258209228515625)
    {
        _640 = (exp(_630 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _630;
    }
    else
    {
        _640 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _641 = length(_596);
    float _651 = fast::clamp((_641 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _665 = fast::clamp((_259.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _259 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _298;
    out.out_var_TEXCOORD1 = _547;
    out.out_var_TEXCOORD2 = _327;
    out.out_var_TEXCOORD3 = float4(_259.x, _259.y, _259.z, _290.w);
    out.out_var_TEXCOORD4 = _283;
    out.out_var_TEXCOORD5 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_665 * (2.0 - _665)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_641 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_596), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_640 * (_641 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_651 * (2.0 - _651)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD6 = _280;
    out.out_var_TEXCOORD7 = _255;
    out.out_var_TEXCOORD8 = float4((_565 * _571).xyz, _546);
    out.out_var_TEXCOORD9 = float4((_566.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _568), (1.0 - _571) * 0.25);
    return out;
}

