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

constant float3 _104 = {};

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
    float4 in_var_TEXCOORD9 [[user(locn9)]];
};

fragment ParticlePS_out ParticlePS(ParticlePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_ParticleInstance& ParticleInstance [[buffer(2)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& Fwd_TiledLightsShadeInfo [[buffer(4)]], texture2d<float> linearDepthMap [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texturecube_array<float> Fwd_SpecCubeArray [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texturecube_array<float> Fwd_DiffuseCubeArray [[texture(4)]], sampler ssMaterialTrilinearClamp [[sampler(0)]], sampler ssForwardBilinearWrap [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]])
{
    ParticlePS_out out = {};
    float4 _121 = gl_FragCoord * float4(CBPerViewGlobal.CV_ScreenSize.zw * 2.0, 1.0, 1.0);
    float4 _126 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _130 = _126.w - in.in_var_TEXCOORD2.y;
    if (_130 <= 0.0040000001899898052215576171875)
    {
        discard_fragment();
    }
    float _140 = fast::clamp(precise::min(_130, in.in_var_TEXCOORD2.z) * in.in_var_TEXCOORD2.x, 0.0, 1.0);
    float4 _152 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _153 = float3(_152.y, _152.x, _104.z);
    float2 _154 = _152.yx;
    _153.z = sqrt(fast::clamp(1.0 + dot(_154, -_154), 0.0, 1.0));
    float3 _172 = fast::normalize(float3x3(in.in_var_TEXCOORD4.xyz, float3(in.in_var_TEXCOORD6.w, in.in_var_TEXCOORD4.w, in.in_var_TEXCOORD3.w), in.in_var_TEXCOORD6.xyz) * _153);
    float3 _190 = ((in.in_var_TEXCOORD8.xyz * (in.in_var_TEXCOORD9.w + precise::max(0.0, dot(in.in_var_TEXCOORD9.xyz, _172) + ParticleParamsCB.particleParams.backLighting))) * ParticleParamsCB.particleParams.diffuseLighting) + float3(ParticleParamsCB.particleParams.emissiveLighting);
    bool _194 = ParticleInstance.particleInstance.envCubemapIndex < 255u;
    float4 _224;
    uint4 _225;
    float4 _226;
    if (_194)
    {
        uint _199 = Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].resIndex & 65535u;
        uint _201 = (Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].resIndex >> 16u) & 255u;
        float4 _213 = float4(_172, float(_199));
        float3 _222 = _190.xyz + (Fwd_DiffuseCubeArray.sample(ssMaterialTrilinearClamp, _213.xyz, uint(rint(_213.w)), level(float(_201))).xyz * (Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].color.xyz * ParticleParamsCB.particleParams.diffuseLighting));
        _224 = Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].color;
        _225 = uint4(_199, _201, (Fwd_TiledLightsShadeInfo._m0[ParticleInstance.particleInstance.envCubemapIndex].resIndex >> 24u) & 255u, 0u);
        _226 = float4(_222.x, _222.y, _222.z, float4(0.0).w);
    }
    else
    {
        _224 = float4(0.0);
        _225 = uint4(0u);
        _226 = float4(_190.x, _190.y, _190.z, float4(0.0).w);
    }
    float4 _230 = float4(_226.xyz, _140);
    float3 _231 = (_126.xyz * float3(PER_MATERIAL.MatDifColor.xyz)).xyz;
    float3 _265;
    if (_194)
    {
        float4 _254 = float4(_172, float(_225.x));
        _265 = Fwd_SpecCubeArray.sample(ssMaterialTrilinearClamp, _254.xyz, uint(rint(_254.w)), level(precise::max(float(_225.z), 6.0 - (PER_MATERIAL.MatSpecColor.w * 6.0)))).xyz * (_224.xyz * _224.w);
    }
    else
    {
        _265 = float3(0.0);
    }
    float _282 = exp2((10.0 * PER_MATERIAL.MatSpecColor.w) + 1.0);
    float3 _319 = (((((_230.xyz * _231).xyz * fast::clamp(1.0 - dot(float3(PER_MATERIAL.MatSpecColor.xyz), float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0)).xyz + ((_265 + ((CBPerViewGlobal.CV_SunColor.xyz * in.in_var_TEXCOORD1.w) * ((((_282 * 0.125) + 0.25) * powr(fast::clamp(dot(_172, fast::normalize(fast::normalize(CBPerViewGlobal.CV_WorldViewPosition.xyz - in.in_var_TEXCOORD3.xyz) + float3(CBPerViewGlobal.CV_SunLightDir.xyz))), 0.0, 1.0), _282)) * fast::clamp(dot(_172, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0)))) * PER_MATERIAL.MatSpecColor.xyz)).xyz + ((_231 * _140) * ParticleInstance.particleInstance.glowParams.xyz)).xyz * in.in_var_TEXCOORD7.xyz).xyz;
    float3 _320 = _319 * _140;
    float4 _321 = float4(_320.x, _320.y, _320.z, _230.w);
    float _333 = _121.w;
    float _336 = precise::max(precise::min((linearDepthMap.sample(ssForwardBilinearWrap, _121.xy).x * CBPerViewGlobal.CV_NearFarClipDist.y) - _333, _333), 0.0);
    float _341 = 1.0 - exp(((-_336) * _336) * in.in_var_TEXCOORD2.w);
    _321.w = _140 * _341;
    float3 _356 = (((_321.xyz * _341).xyz * in.in_var_TEXCOORD5.w).xyz * ParticleInstance.particleInstance.avgFogVolumeContrib.w).xyz * 1.0;
    out.out_var_SV_Target0 = float4(_356.x, _356.y, _356.z, _321.w);
    return out;
}

