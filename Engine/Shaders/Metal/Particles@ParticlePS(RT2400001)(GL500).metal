#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[80];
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

constant float3 _98 = {};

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

fragment ParticlePS_out ParticlePS(ParticlePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_ParticleInstance& ParticleInstance [[buffer(2)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> normalsTex [[texture(0)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(3)]], sampler ssMaterialTrilinearClamp [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]])
{
    ParticlePS_out out = {};
    float4 _111 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _115 = _111.w - in.in_var_TEXCOORD1.y;
    if (_115 <= 0.0040000001899898052215576171875)
    {
        discard_fragment();
    }
    float _125 = fast::clamp(precise::min(_115, in.in_var_TEXCOORD1.z) * in.in_var_TEXCOORD1.x, 0.0, 1.0);
    float4 _137 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _138 = float3(_137.y, _137.x, _98.z);
    float2 _139 = _137.yx;
    _138.z = sqrt(fast::clamp(1.0 + dot(_139, -_139), 0.0, 1.0));
    float3 _157 = fast::normalize(float3x3(in.in_var_TEXCOORD3.xyz, float3(in.in_var_TEXCOORD5.w, in.in_var_TEXCOORD3.w, in.in_var_TEXCOORD2.w), in.in_var_TEXCOORD5.xyz) * _138);
    float3 _175 = ((in.in_var_TEXCOORD7.xyz * (in.in_var_TEXCOORD8.w + precise::max(0.0, dot(in.in_var_TEXCOORD8.xyz, _157) + ParticleParamsCB.particleParams.backLighting))) * ParticleParamsCB.particleParams.diffuseLighting) + float3(ParticleParamsCB.particleParams.emissiveLighting);
    bool _179 = ParticleInstance.particleInstance.envCubemapIndex < 255u;
    float4 _209;
    uint4 _210;
    float4 _211;
    if (_179)
    {
        uint _184 = Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].resIndex & 65535u;
        uint _186 = (Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].resIndex >> 16u) & 255u;
        float4 _198 = float4(_157, float(_184));
        float3 _207 = _175.xyz + (Fwd_DiffuseCubeArray.sample(ssMaterialTrilinearClamp, _198.xyz, uint(rint(_198.w)), level(float(_186))).xyz * (Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].color.xyz * ParticleParamsCB.particleParams.diffuseLighting));
        _209 = Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].color;
        _210 = uint4(_184, _186, (Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].resIndex >> 24u) & 255u, 0u);
        _211 = float4(_207.x, _207.y, _207.z, float4(0.0).w);
    }
    else
    {
        _209 = float4(0.0);
        _210 = uint4(0u);
        _211 = float4(_175.x, _175.y, _175.z, float4(0.0).w);
    }
    float4 _215 = float4(_211.xyz, _125);
    float3 _216 = (_111.xyz * float3(PER_MATERIAL.MatDifColor.xyz)).xyz;
    float3 _250;
    if (_179)
    {
        float4 _239 = float4(_157, float(_210.x));
        _250 = Fwd_SpecCubeArray.sample(ssMaterialTrilinearClamp, _239.xyz, uint(rint(_239.w)), level(precise::max(float(_210.z), 6.0 - (PER_MATERIAL.MatSpecColor.w * 6.0)))).xyz * (_209.xyz * _209.w);
    }
    else
    {
        _250 = float3(0.0);
    }
    float _264 = exp2((10.0 * PER_MATERIAL.MatSpecColor.w) + 1.0);
    float3 _307 = ((((((_215.xyz * _216).xyz * fast::clamp(1.0 - dot(float3(PER_MATERIAL.MatSpecColor.xyz), float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0)).xyz + ((_250 + (CBPerViewGlobal.CV_SunColor.xyz * ((((_264 * 0.125) + 0.25) * powr(fast::clamp(dot(_157, fast::normalize(fast::normalize(CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_TEXCOORD2.xyz) + float3(CBPerViewGlobal.CV_SunLightDir.xyz))), 0.0, 1.0), _264)) * fast::clamp(dot(_157, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0)))) * PER_MATERIAL.MatSpecColor.xyz)).xyz + ((_216 * _125) * ParticleInstance.particleInstance.glowParams.xyz)).xyz * in.in_var_TEXCOORD6.xyz).xyz * _125).xyz;
    float3 _313 = ((_307 * in.in_var_TEXCOORD4.w).xyz * ParticleInstance.particleInstance.avgFogVolumeContrib.w).xyz * 1.0;
    out.out_var_SV_Target0 = float4(_313.x, _313.y, _313.z, _215.w);
    return out;
}

