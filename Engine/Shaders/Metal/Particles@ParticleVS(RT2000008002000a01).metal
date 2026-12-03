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

constant float3 _139 = {};
constant float4 _140 = {};

constant spvUnsafeArray<float2, 8> _135 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleInstance& ParticleInstance [[buffer(1)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(2)]], const device type_StructuredBuffer_SLightVolumeInfo& lightVolumeInfos [[buffer(3)]], const device type_StructuredBuffer_SLightVolumeRange& lightVolumeRanges [[buffer(4)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(5)]], depth2d<float> texShadowMap2 [[texture(0)]], depth2d<float> texShadowMap3 [[texture(1)]], depth2d<float> texShadowMap1 [[texture(2)]], texture2d<float> texCloudShadowMap [[texture(3)]], depth2d<float> texShadowMap0 [[texture(4)]], sampler ssForwardBilinearWrap [[sampler(0)]], sampler ssForwardComparison [[sampler(1)]], uint gl_VertexIndex [[vertex_id]])
{
    ParticleVS_out out = {};
    float4 _143 = in.in_var_POSITION;
    float4 _149 = in.in_var_TEXCOORD.zyxw;
    float4 _150 = in.in_var_COLOR.zyxw;
    float3 _155 = (in.in_var_AXIS0 + in.in_var_AXIS1) * (0.5 * ParticleParamsCB.particleParams.softnessMultiplier);
    float _156 = dot(_155, _155);
    _143.w = 3.4028234663852885981170418348452e+38;
    float4 _163;
    if (_156 > 0.0)
    {
        float4 _162 = _143;
        _162.w = 1.0 / _156;
        _163 = _162;
    }
    else
    {
        _163 = _143;
    }
    float4 _180;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _180 = float4(_135[gl_VertexIndex].x, _135[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _149.x = float(gl_VertexIndex & 1u);
        _149.y = float(int((gl_VertexIndex & 2u) != 0u));
        _180 = _149;
    }
    float4 _182 = _163;
    _182.w = 1.0;
    float2 _185 = (_180.xy * 2.0) - float2(1.0);
    float2 _189 = _185 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _191 = _185 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _196 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _182.xyz;
    float3 _202 = _182.xyz + ((in.in_var_AXIS0 * _189.x) + (in.in_var_AXIS1 * _189.y));
    float4 _203 = float4(_202.x, _202.y, _202.z, _182.w);
    float3 _204 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _202;
    float3 _205 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _210 = _205 * float(int(sign(dot(_204, _205))));
    float4 _290;
    float4 _291;
    float3 _292;
    float4 _293;
    float4 _294;
    if (dot(_191, _191) != 0.0)
    {
        float4 _253;
        float4 _254;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _220 = length(in.in_var_AXIS0);
            float _221 = length(in.in_var_AXIS1);
            float _222 = precise::min(_220, _221);
            float3 _231 = (in.in_var_AXIS0 * ((_191.x * _222) / _220)) + (in.in_var_AXIS1 * ((_191.y * _222) / _221));
            float _232 = dot(_231, _231);
            float _235 = _232 / precise::max(_232, dot(_196, _196));
            float3 _244 = _202.xyz + (((_196 * _235) + (_231 * (1.0 - sqrt(1.0 - _235)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _252 = _150;
            _252.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_235 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _253 = _252;
            _254 = float4(_244.x, _244.y, _244.z, _182.w);
        }
        else
        {
            _253 = _150;
            _254 = _203;
        }
        float3 _287;
        float4 _288;
        float4 _289;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _264 = (in.in_var_AXIS0 * _191.x) + (in.in_var_AXIS1 * _191.y);
            float3 _269 = (_264 * dot(_204, _204)) - (_204 * dot(_204, _264));
            float3 _275 = mix(_210 * length(_269), _269 * length(_210), float3(ParticleParamsCB.particleParams.curvature));
            float3 _277 = _275.xyz;
            float3 _278 = cross(_210, _277);
            float _279 = dot(_210, _277);
            float3 _282 = (in.in_var_AXIS0 * _279) + cross(_278, in.in_var_AXIS0);
            _287 = (in.in_var_AXIS1 * _279) + cross(_278, in.in_var_AXIS1);
            _288 = float4(_282.x, _282.y, _282.z, float4(0.0).w);
            _289 = float4(_275.x, _275.y, _275.z, float4(0.0).w);
        }
        else
        {
            _287 = _139;
            _288 = float4(0.0);
            _289 = float4(0.0);
        }
        _290 = _253;
        _291 = _254;
        _292 = _287;
        _293 = _288;
        _294 = _289;
    }
    else
    {
        _290 = _150;
        _291 = _203;
        _292 = _139;
        _293 = float4(0.0);
        _294 = float4(0.0);
    }
    bool _298 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _309;
    float4 _310;
    if (_298)
    {
        float3 _306;
        if (dot(_210, _196) < 0.0)
        {
            _306 = -_210;
        }
        else
        {
            _306 = _210;
        }
        _309 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _293.w);
        _310 = float4(_306.x, _306.y, _306.z, _294.w);
    }
    else
    {
        _309 = _293;
        _310 = _294;
    }
    float3 _314 = fast::normalize(_310.xyz);
    float4 _315 = float4(_314.x, _314.y, _314.z, _310.w);
    float3 _317 = fast::normalize(_309.xyz);
    float4 _318 = float4(_317.x, _317.y, _317.z, _309.w);
    float3 _319 = fast::normalize(select(_292, in.in_var_AXIS1, bool3(_298)));
    _315.w = _319.x;
    _318.w = _319.y;
    float4 _325;
    _325.w = _319.z;
    float2 _332 = _180.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _333 = float4(_332.x, _332.y, _180.x, _180.y);
    float _338 = (_180.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _333.x = _332.x + fract(_338);
    _333.y = (_332.y + (floor(_338) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _361 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _290.www);
    float4 _362 = float4(_361.x, _361.y, _361.z, float4(0.0).w);
    float _367 = precise::max(precise::min(_361.z, 1.0 - _361.y), 0.001000000047497451305389404296875);
    _362.z = _367;
    _362.x = _361.x / _367;
    uint _398 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _546;
    if (_398 != 0u)
    {
        float4 _405 = float4(_291.xyz, 1.0);
        float4 _407 = _405 * CBPerPassForward.cbShadowSampling.TexGen0;
        float _434;
        bool _435;
        do
        {
            float2 _416 = _407.xy / float2(_407.w);
            float _417 = (_407.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _418 = _416.x;
            float _422 = _416.y;
            if (((((_418 >= 0.0) && (_418 <= 1.0)) && (_422 >= 0.0)) && (_422 <= 1.0)) && (_417 <= 1.0))
            {
                _434 = texShadowMap0.sample_compare(ssForwardComparison, _416.xy, _417, level(0.0));
                _435 = true;
                break;
            }
            _434 = 1.0;
            _435 = false;
            break;
        } while(false);
        float _545;
        if ((!_435) && ((_398 & 2u) != 0u))
        {
            float4 _443 = _405 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _470;
            bool _471;
            do
            {
                float2 _452 = _443.xy / float2(_443.w);
                float _453 = (_443.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _454 = _452.x;
                float _458 = _452.y;
                if (((((_454 >= 0.0) && (_454 <= 1.0)) && (_458 >= 0.0)) && (_458 <= 1.0)) && (_453 <= 1.0))
                {
                    _470 = texShadowMap1.sample_compare(ssForwardComparison, _452.xy, _453, level(0.0));
                    _471 = true;
                    break;
                }
                _470 = 1.0;
                _471 = false;
                break;
            } while(false);
            float _544;
            if ((!_471) && ((_398 & 4u) != 0u))
            {
                float4 _479 = _405 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _506;
                bool _507;
                do
                {
                    float2 _488 = _479.xy / float2(_479.w);
                    float _489 = (_479.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _490 = _488.x;
                    float _494 = _488.y;
                    if (((((_490 >= 0.0) && (_490 <= 1.0)) && (_494 >= 0.0)) && (_494 <= 1.0)) && (_489 <= 1.0))
                    {
                        _506 = texShadowMap2.sample_compare(ssForwardComparison, _488.xy, _489, level(0.0));
                        _507 = true;
                        break;
                    }
                    _506 = 1.0;
                    _507 = false;
                    break;
                } while(false);
                float _543;
                if ((!_507) && ((_398 & 8u) != 0u))
                {
                    float4 _515 = _405 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _542;
                    do
                    {
                        float2 _524 = _515.xy / float2(_515.w);
                        float _525 = (_515.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _526 = _524.x;
                        float _530 = _524.y;
                        if (((((_526 >= 0.0) && (_526 <= 1.0)) && (_530 >= 0.0)) && (_530 <= 1.0)) && (_525 <= 1.0))
                        {
                            _542 = texShadowMap3.sample_compare(ssForwardComparison, _524.xy, _525, level(0.0));
                            break;
                        }
                        _542 = 1.0;
                        break;
                    } while(false);
                    _543 = _542;
                }
                else
                {
                    _543 = _506;
                }
                _544 = _543;
            }
            else
            {
                _544 = _470;
            }
            _545 = _544;
        }
        else
        {
            _545 = _434;
        }
        _546 = _545;
    }
    else
    {
        _546 = 1.0;
    }
    float _581;
    if (true && ((_398 & 32u) != 0u))
    {
        float _575 = fast::clamp(texCloudShadowMap.sample(ssForwardBilinearWrap, float4(((_291.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_291.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _581 = _546 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _575) : _575);
    }
    else
    {
        _581 = _546;
    }
    float4 _582 = float4(0.0);
    _582.w = _581;
    float4 _593;
    float4 _596;
    _593 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    _596 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06);
    float4 _594;
    float4 _597;
    for (uint _598 = lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].begin; _598 < lightVolumeRanges._m0[ParticleInstance.particleInstance.lightVolumeId].end; _593 = _594, _596 = _597, _598++)
    {
        float3 _611 = float3(lightVolumeInfos._m0[_598].wPosition) - _291.xyz;
        float _612 = length(_611);
        float _616 = fast::clamp((lightVolumeInfos._m0[_598].radius - _612) * (5.0 / lightVolumeInfos._m0[_598].radius), 0.0, 1.0);
        float _620 = 1.0 + (precise::max(_612 - lightVolumeInfos._m0[_598].bulbRadius, 0.0) / lightVolumeInfos._m0[_598].bulbRadius);
        float _623 = (_616 * _616) / (_620 * _620);
        float3 _624 = fast::normalize(_611);
        float _637;
        if (lightVolumeInfos._m0[_598].projectorCosAngle > 0.0)
        {
            _637 = _623 * fast::clamp((fast::clamp(dot(-_624, float3(lightVolumeInfos._m0[_598].wProjectorDirection)), 0.0, 1.0) - lightVolumeInfos._m0[_598].projectorCosAngle) / fast::clamp(1.0 - lightVolumeInfos._m0[_598].projectorCosAngle, 0.0, 1.0), 0.0, 1.0);
        }
        else
        {
            _637 = _623;
        }
        float3 _638 = float3(lightVolumeInfos._m0[_598].cColor) * _637;
        float _639 = dot(_638, float3(1.0));
        _594 = _593 + float4(_638, _639);
        float3 _646 = _596.xyz + (_624 * _639);
        _597 = float4(_646.x, _646.y, _646.z, _596.w);
    }
    float3 _650 = CBPerViewGlobal.CV_SunColor.xyz * _581;
    float _657 = dot(_650, float3(1.0));
    float4 _662 = _593 + float4(_650, _657);
    float3 _665 = _596.xyz + (float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _657);
    float _667 = length(float4(_665.x, _665.y, _665.z, _596.w));
    float _670 = _667 * (1.0 / _662.w);
    _362.w = _163.w;
    float3 _696 = _291.xyz - float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _730 = CBPerPassForward.cbFog.vfParams.x * _696.z;
    float _740;
    if (abs(_730) > 0.00999999977648258209228515625)
    {
        _740 = (exp(_730 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _730;
    }
    else
    {
        _740 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _741 = length(_696);
    float _751 = fast::clamp((_741 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _765 = fast::clamp((_291.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    out.gl_Position = _291 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _333;
    out.out_var_TEXCOORD1 = _582;
    out.out_var_TEXCOORD2 = _362;
    out.out_var_TEXCOORD3 = float4(_291.x, _291.y, _291.z, _325.w);
    out.out_var_TEXCOORD4 = _318;
    out.out_var_TEXCOORD5 = float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_765 * (2.0 - _765)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_741 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(fast::normalize(_696), CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_740 * (_741 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_751 * (2.0 - _751)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w));
    out.out_var_TEXCOORD6 = _315;
    out.out_var_TEXCOORD7 = _290;
    out.out_var_TEXCOORD8 = float4((_662 * _670).xyz, _581);
    out.out_var_TEXCOORD9 = float4((_665.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _667), (1.0 - _670) * 0.25);
    return out;
}

