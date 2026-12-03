#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    char _m1_pad[144];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float _0RefrBumpScale_1_2_3;
    char _m3_pad[24];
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

constant float _53 = {};

struct ParticlePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct ParticlePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment ParticlePS_out ParticlePS(ParticlePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_ParticleInstance& ParticleInstance [[buffer(2)]], texture2d<float> texSceneTarget [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], sampler ssForwardBilinearWrap [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    ParticlePS_out out = {};
    float4 _71 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _75 = _71.w - in.in_var_TEXCOORD1.y;
    if (_75 <= 0.0040000001899898052215576171875)
    {
        discard_fragment();
    }
    float _85 = fast::clamp(precise::min(_75, in.in_var_TEXCOORD1.z) * in.in_var_TEXCOORD1.x, 0.0, 1.0);
    float3 _126 = (float3(texSceneTarget.sample(ssForwardBilinearWrap, (float2((gl_FragCoord * float4(CBPerViewGlobal.CV_ScreenSize.zw * 2.0, 1.0, 1.0)).xy) + ((normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).yx * PER_MATERIAL._0RefrBumpScale_1_2_3) * in.in_var_TEXCOORD1.x))).xyz).xyz + (((_71.xyz * float3(PER_MATERIAL.MatDifColor.xyz)).xyz * _85) * ParticleInstance.particleInstance.glowParams.xyz)).xyz * in.in_var_TEXCOORD5.xyz;
    out.out_var_SV_Target0 = float4(_126.x, _126.y, _126.z, float4(_53, _53, _53, _85).w);
    return out;
}

