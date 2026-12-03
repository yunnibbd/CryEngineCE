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
    float4 in_var_TEXCOORD8 [[user(locn8)]];
};

fragment ParticlePS_out ParticlePS(ParticlePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_ParticleInstance& ParticleInstance [[buffer(2)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(3)]], texture2d<float> linearDepthMap [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], sampler ssForwardBilinearWrap [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    ParticlePS_out out = {};
    float4 _84 = gl_FragCoord * float4(CBPerViewGlobal.CV_ScreenSize.zw * 2.0, 1.0, 1.0);
    float4 _89 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _93 = _89.w - in.in_var_TEXCOORD1.y;
    if (_93 <= 0.0040000001899898052215576171875)
    {
        discard_fragment();
    }
    float _103 = fast::clamp(precise::min(_93, in.in_var_TEXCOORD1.z) * in.in_var_TEXCOORD1.x, 0.0, 1.0);
    float4 _145 = float4(((in.in_var_TEXCOORD7.xyz * (in.in_var_TEXCOORD8.w + precise::max(0.0, dot(in.in_var_TEXCOORD8.xyz, fast::normalize(float3x3(in.in_var_TEXCOORD3.xyz, float3(in.in_var_TEXCOORD5.w, in.in_var_TEXCOORD3.w, in.in_var_TEXCOORD2.w), in.in_var_TEXCOORD5.xyz) * float3(0.0, 0.0, 1.0))) + ParticleParamsCB.particleParams.backLighting))) * ParticleParamsCB.particleParams.diffuseLighting) + float3(ParticleParamsCB.particleParams.emissiveLighting), _103);
    float3 _146 = (_89.xyz * float3(PER_MATERIAL.MatDifColor.xyz)).xyz;
    float3 _158 = ((_145.xyz * _146).xyz + ((_146 * _103) * ParticleInstance.particleInstance.glowParams.xyz)).xyz * in.in_var_TEXCOORD6.xyz;
    float4 _159 = float4(_158.x, _158.y, _158.z, _145.w);
    float _171 = _84.w;
    float _174 = precise::max(precise::min((linearDepthMap.sample(ssForwardBilinearWrap, _84.xy).x * CBPerViewGlobal.CV_NearFarClipDist.y) - _171, _171), 0.0);
    _159.w = _103 * (1.0 - exp(((-_174) * _174) * in.in_var_TEXCOORD1.w));
    float3 _196 = mix(ParticleInstance.particleInstance.avgFogVolumeContrib.xyz, mix(in.in_var_TEXCOORD4.xyz, _159.xyz, float3(in.in_var_TEXCOORD4.w)).xyz, float3(ParticleInstance.particleInstance.avgFogVolumeContrib.w)).xyz * 1.0;
    out.out_var_SV_Target0 = float4(_196.x, _196.y, _196.z, _159.w);
    return out;
}

