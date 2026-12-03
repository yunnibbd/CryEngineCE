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
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
    float4 in_var_TEXCOORD6 [[user(locn6)]];
    float4 in_var_TEXCOORD7 [[user(locn7)]];
    float4 in_var_TEXCOORD8 [[user(locn8)]];
    float4 in_var_TEXCOORD9 [[user(locn9)]];
};

fragment ParticlePS_out ParticlePS(ParticlePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_ParticleInstance& ParticleInstance [[buffer(1)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(3)]], texture2d<float> diffuseTex [[texture(0)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(1)]], sampler ssMaterialTrilinearClamp [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]])
{
    ParticlePS_out out = {};
    float4 _88 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _92 = _88.w - in.in_var_TEXCOORD2.y;
    if (_92 <= 0.0040000001899898052215576171875)
    {
        discard_fragment();
    }
    float _102 = fast::clamp(precise::min(_92, in.in_var_TEXCOORD2.z) * in.in_var_TEXCOORD2.x, 0.0, 1.0);
    float3 _122 = fast::normalize(float3x3(in.in_var_TEXCOORD4.xyz, float3(in.in_var_TEXCOORD6.w, in.in_var_TEXCOORD4.w, in.in_var_TEXCOORD3.w), in.in_var_TEXCOORD6.xyz) * float3(0.0, 0.0, 1.0));
    float3 _140 = ((in.in_var_TEXCOORD8.xyz * (in.in_var_TEXCOORD9.w + precise::max(0.0, dot(in.in_var_TEXCOORD9.xyz, _122) + ParticleParamsCB.particleParams.backLighting))) * ParticleParamsCB.particleParams.diffuseLighting) + float3(ParticleParamsCB.particleParams.emissiveLighting);
    float4 _171;
    if (ParticleInstance.particleInstance.envCubemapIndex < 255u)
    {
        float4 _160 = float4(_122, float(Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].resIndex & 65535u));
        float3 _169 = _140.xyz + (Fwd_DiffuseCubeArray.sample(ssMaterialTrilinearClamp, _160.xyz, uint(rint(_160.w)), level(float((Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].resIndex >> 16u) & 255u))).xyz * (Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].color.xyz * ParticleParamsCB.particleParams.diffuseLighting));
        _171 = float4(_169.x, _169.y, _169.z, float4(0.0).w);
    }
    else
    {
        _171 = float4(_140.x, _140.y, _140.z, float4(0.0).w);
    }
    float4 _175 = float4(_171.xyz, _102);
    float3 _176 = (_88.xyz * float3(PER_MATERIAL.MatDifColor.xyz)).xyz;
    float3 _203 = mix(ParticleInstance.particleInstance.avgFogVolumeContrib.xyz, mix(in.in_var_TEXCOORD5.xyz, (((_175.xyz * _176).xyz + ((_176 * _102) * ParticleInstance.particleInstance.glowParams.xyz)).xyz * in.in_var_TEXCOORD7.xyz).xyz, float3(in.in_var_TEXCOORD5.w)).xyz, float3(ParticleInstance.particleInstance.avgFogVolumeContrib.w)).xyz * 1.0;
    out.out_var_SV_Target0 = float4(_203.x, _203.y, _203.z, _175.w);
    return out;
}

