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

fragment ParticlePS_out ParticlePS(ParticlePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_ParticleInstance& ParticleInstance [[buffer(1)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(2)]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]])
{
    ParticlePS_out out = {};
    float4 _70 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _74 = _70.w - in.in_var_TEXCOORD1.y;
    if (_74 <= 0.0040000001899898052215576171875)
    {
        discard_fragment();
    }
    float _84 = fast::clamp(precise::min(_74, in.in_var_TEXCOORD1.z) * in.in_var_TEXCOORD1.x, 0.0, 1.0);
    float4 _126 = float4(((in.in_var_TEXCOORD7.xyz * (in.in_var_TEXCOORD8.w + precise::max(0.0, dot(in.in_var_TEXCOORD8.xyz, fast::normalize(float3x3(in.in_var_TEXCOORD3.xyz, float3(in.in_var_TEXCOORD5.w, in.in_var_TEXCOORD3.w, in.in_var_TEXCOORD2.w), in.in_var_TEXCOORD5.xyz) * float3(0.0, 0.0, 1.0))) + ParticleParamsCB.particleParams.backLighting))) * ParticleParamsCB.particleParams.diffuseLighting) + float3(ParticleParamsCB.particleParams.emissiveLighting), _84);
    float3 _127 = (_70.xyz * float3(PER_MATERIAL.MatDifColor.xyz)).xyz;
    float3 _154 = mix(ParticleInstance.particleInstance.avgFogVolumeContrib.xyz, mix(in.in_var_TEXCOORD4.xyz, (((_126.xyz * _127).xyz + ((_127 * _84) * ParticleInstance.particleInstance.glowParams.xyz)).xyz * in.in_var_TEXCOORD6.xyz).xyz, float3(in.in_var_TEXCOORD4.w)).xyz, float3(ParticleInstance.particleInstance.avgFogVolumeContrib.w)).xyz * 1.0;
    out.out_var_SV_Target0 = float4(_154.x, _154.y, _154.z, _126.w);
    return out;
}

