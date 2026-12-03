#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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

struct anon_cbDecal
{
    float4x4 matVolumeProj;
    float4x4 matInvVolumeProj;
    float4x4 matDecalTS;
    float4 textureRect[2];
    float4 diffuseCol;
    float4 specularCol;
    float4 mipLevels;
    float4 generalParams;
    float4 opacityParams;
};

struct type_CBDeferredDecal
{
    anon_cbDecal cbDecal;
};

constant float4 _87 = {};
constant float _88 = {};

struct DefDecalPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

fragment DefDecalPassPS_out DefDecalPassPS(constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBDeferredDecal& CBDeferredDecal [[buffer(1)]], texture2d<float> Decal_SceneDepth [[texture(0)]], texture2d<float> Decal_SceneNormals [[texture(1)]], texture2d<float> normalsFittingTex [[texture(2)]], texture2d<float> Decal_Diffuse [[texture(3)]], sampler ssPointClamp [[sampler(0)]], sampler Decal_SamplerDiffuse [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    DefDecalPassPS_out out = {};
    int2 _96 = int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy;
    float4 _98 = Decal_SceneDepth.read(uint2(_96), 0);
    float _99 = _98.x;
    float3 _109 = float4(float2(int2(gl_FragCoord.xy)) * _99, _99, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
    float4 _124 = float4(_109 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w), 1.0) * CBDeferredDecal.cbDecal.matVolumeProj;
    float3 _128 = _124.xyz / float3(_124.w);
    float2 _130 = float2(1.0) - _128.xy;
    if (any(float4(_128.x, _128.y, _130.x, _130.y) < float4(0.0)))
    {
        discard_fragment();
    }
    float _136 = _128.z;
    if (_136 < 0.0)
    {
        discard_fragment();
    }
    float _161 = fast::clamp(CBDeferredDecal.cbDecal.generalParams.w * (1.0 - dot(fast::normalize((Decal_SceneNormals.read(uint2(_96), 0).xyz * 2.0) - float3(1.0)), CBDeferredDecal.cbDecal.matDecalTS[2u].xyz)), 0.0, 1.0);
    float _171 = dot(float3(_128.xy, 1.0), CBDeferredDecal.cbDecal.textureRect[0].xyz);
    float4 _172;
    _172.x = _171;
    _172.y = dot(float3(_171, _128.y, 1.0), CBDeferredDecal.cbDecal.textureRect[1].xyz);
    float _182 = fast::clamp(dot(CBDeferredDecal.cbDecal.matDecalTS[2u].xyz, -fast::normalize(_109)), 0.0, 1.0);
    float4 _199 = Decal_Diffuse.sample(Decal_SamplerDiffuse, _172.xy, level(precise::max(log2((CBDeferredDecal.cbDecal.mipLevels * length(_109)) / float4(_182)) - float4(mix(1.5, 0.5, _182)), float4(0.0)).x));
    float _223 = fast::clamp(powr(((_199.w * CBDeferredDecal.cbDecal.diffuseCol.w) * (fast::clamp(1.0 - powr((_136 - 0.20000000298023223876953125) * ((_136 < 0.20000000298023223876953125) ? 5.0 : 1.19999992847442626953125), 2.0), 0.0, 1.0) * (1.0 - (_161 * _161)))) * CBDeferredDecal.cbDecal.generalParams.x, CBDeferredDecal.cbDecal.generalParams.y), 0.0, 1.0);
    float3 _231 = fast::normalize(float3(0.0, 0.0, 1.0)).xyz;
    float3 _232 = abs(_231);
    float _233 = _232.z;
    float _235 = _232.y;
    float _237 = precise::max(_233, precise::max(_232.x, _235));
    float2 _246 = select(_232.xy, select(_232.xz, _232.yz, bool2(_235 < _237)), bool2(_233 < _237));
    float2 _252 = select(_246, _246.yx, bool2(_246.x < _246.y));
    _252.y = _252.y / _252.x;
    float3 _268 = (((_231 / float3(_237)).xyz * normalsFittingTex.sample(ssPointClamp, _252).w).xyz * 0.5) + float3(0.5);
    float4 _269 = float4(_268.x, _268.y, _268.z, float4(0.5, 0.5, 1.0, 0.0).w);
    float3 _270 = sqrt(_199.xyz * CBDeferredDecal.cbDecal.diffuseCol.xyz);
    float4 _271 = float4(_270.x, _270.y, _270.z, float4(0.0).w);
    float4 _272;
    _272.x = CBDeferredDecal.cbDecal.specularCol.w;
    float3 _273 = sqrt(float3(dot(CBDeferredDecal.cbDecal.specularCol.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))));
    float3 _278 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _273), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _273) * 0.4980392158031463623046875) + 0.4980392158031463623046875, _88);
    float4 _279 = float4(_272.x, _278.x, _278.y, _278.z);
    _269.w = 0.0;
    _271.w = _223 * CBDeferredDecal.cbDecal.opacityParams.x;
    _279.w = _223 * CBDeferredDecal.cbDecal.opacityParams.z;
    out.out_var_SV_Target0 = _269;
    out.out_var_SV_Target1 = _271;
    out.out_var_SV_Target2 = _279;
    return out;
}

