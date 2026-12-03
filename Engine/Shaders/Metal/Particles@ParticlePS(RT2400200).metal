#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    char _m1_pad[144];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[80];
    float2 _0_1GlobalIlluminationAmount_2_3;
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

struct STiledLightShadeInfo
{
    uint lightType;
    uint resIndex;
    uint shadowMaskIndex;
    uint stencilID;
    float4 posRad;
    float2 attenuationParams;
    float2 shadowParams;
    float4 color;
    float4x4 projectorMatrix;
    float4x4 shadowMatrix;
};

struct type_StructuredBuffer_STiledLightShadeInfo
{
    STiledLightShadeInfo _m0[1];
};

struct ParticlePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct ParticlePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
    float4 in_var_TEXCOORD6 [[user(locn6)]];
    float4 in_var_TEXCOORD7 [[user(locn7)]];
};

fragment ParticlePS_out ParticlePS(ParticlePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_ParticleInstance& ParticleInstance [[buffer(2)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> linearDepthMap [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(2)]], sampler ssMaterialTrilinearClamp [[sampler(0)]], sampler ssForwardBilinearWrap [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]])
{
    ParticlePS_out out = {};
    float4 _99 = gl_FragCoord * float4(CBPerViewGlobal.CV_ScreenSize.zw * 2.0, 1.0, 1.0);
    float4 _104 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _108 = _104.w - in.in_var_TEXCOORD1.y;
    if (_108 <= 0.0040000001899898052215576171875)
    {
        discard_fragment();
    }
    float _118 = fast::clamp(precise::min(_108, in.in_var_TEXCOORD1.z) * in.in_var_TEXCOORD1.x, 0.0, 1.0);
    float3 _138 = fast::normalize(float3x3(in.in_var_TEXCOORD3.xyz, float3(in.in_var_TEXCOORD4.w, in.in_var_TEXCOORD3.w, in.in_var_TEXCOORD2.w), in.in_var_TEXCOORD4.xyz) * float3(0.0, 0.0, 1.0));
    float3 _156 = ((in.in_var_TEXCOORD6.xyz * (in.in_var_TEXCOORD7.w + precise::max(0.0, dot(in.in_var_TEXCOORD7.xyz, _138) + ParticleParamsCB.particleParams.backLighting))) * ParticleParamsCB.particleParams.diffuseLighting) + float3(ParticleParamsCB.particleParams.emissiveLighting);
    float4 _187;
    if (ParticleInstance.particleInstance.envCubemapIndex < 255u)
    {
        float4 _176 = float4(_138, float(Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].resIndex & 65535u));
        float3 _185 = _156.xyz + (Fwd_DiffuseCubeArray.sample(ssMaterialTrilinearClamp, _176.xyz, uint(rint(_176.w)), level(float((Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].resIndex >> 16u) & 255u))).xyz * (Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].color.xyz * ParticleParamsCB.particleParams.diffuseLighting));
        _187 = float4(_185.x, _185.y, _185.z, float4(0.0).w);
    }
    else
    {
        _187 = float4(_156.x, _156.y, _156.z, float4(0.0).w);
    }
    float4 _191 = float4(_187.xyz, _118);
    float3 _192 = (_104.xyz * float3(PER_MATERIAL.MatDifColor.xyz)).xyz;
    float3 _206 = (((_191.xyz * _192).xyz + ((_192 * _118) * ParticleInstance.particleInstance.glowParams.xyz)).xyz * in.in_var_TEXCOORD5.xyz).xyz * _118;
    float4 _207 = float4(_206.x, _206.y, _206.z, _191.w);
    float _219 = _99.w;
    float _222 = precise::max(precise::min((linearDepthMap.sample(ssForwardBilinearWrap, _99.xy).x * CBPerViewGlobal.CV_NearFarClipDist.y) - _219, _219), 0.0);
    float _227 = 1.0 - exp(((-_222) * _222) * in.in_var_TEXCOORD1.w);
    _207.w = _118 * _227;
    float3 _233 = (_207.xyz * _227).xyz * 1.0;
    out.out_var_SV_Target0 = float4(_233.x, _233.y, _233.z, _207.w);
    return out;
}

