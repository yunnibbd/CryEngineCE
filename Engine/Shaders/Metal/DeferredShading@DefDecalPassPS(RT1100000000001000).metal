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

constant float4 _89 = {};
constant float _90 = {};

struct DefDecalPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

[[ early_fragment_tests ]] fragment DefDecalPassPS_out DefDecalPassPS(constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBDeferredDecal& CBDeferredDecal [[buffer(1)]], texture2d<float> Decal_SceneDepth [[texture(0)]], texture2d<float> Decal_SceneNormals [[texture(1)]], texture2d<float> Decal_Smoothness [[texture(2)]], texture2d<float> normalsFittingTex [[texture(3)]], texture2d<float> Decal_Normal [[texture(4)]], texture2d<float> Decal_Diffuse [[texture(5)]], sampler ssPointClamp [[sampler(0)]], sampler Decal_SamplerTrilinearWrap [[sampler(1)]], sampler Decal_SamplerDiffuse [[sampler(2)]], float4 gl_FragCoord [[position]])
{
    DefDecalPassPS_out out = {};
    int2 _98 = int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy;
    float4 _100 = Decal_SceneDepth.read(uint2(_98), 0);
    float _101 = _100.x;
    float3 _111 = float4(float2(int2(gl_FragCoord.xy)) * _101, _101, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
    float4 _126 = float4(_111 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w), 1.0) * CBDeferredDecal.cbDecal.matVolumeProj;
    float3 _130 = _126.xyz / float3(_126.w);
    float2 _132 = float2(1.0) - _130.xy;
    if (any(float4(_130.x, _130.y, _132.x, _132.y) < float4(0.0)))
    {
        discard_fragment();
    }
    float _138 = _130.z;
    if (_138 < 0.0)
    {
        discard_fragment();
    }
    float _163 = fast::clamp(CBDeferredDecal.cbDecal.generalParams.w * (1.0 - dot(fast::normalize((Decal_SceneNormals.read(uint2(_98), 0).xyz * 2.0) - float3(1.0)), CBDeferredDecal.cbDecal.matDecalTS[2u].xyz)), 0.0, 1.0);
    float _173 = dot(float3(_130.xy, 1.0), CBDeferredDecal.cbDecal.textureRect[0].xyz);
    float4 _174;
    _174.x = _173;
    float _179 = dot(float3(_173, _130.y, 1.0), CBDeferredDecal.cbDecal.textureRect[1].xyz);
    _174.y = _179;
    float _184 = fast::clamp(dot(CBDeferredDecal.cbDecal.matDecalTS[2u].xyz, -fast::normalize(_111)), 0.0, 1.0);
    float4 _195 = precise::max(log2((CBDeferredDecal.cbDecal.mipLevels * length(_111)) / float4(_184)) - float4(mix(1.5, 0.5, _184)), float4(0.0));
    float4 _201 = Decal_Diffuse.sample(Decal_SamplerDiffuse, _174.xy, level(_195.x));
    float _214 = _195.y;
    float4 _218 = Decal_Normal.sample(Decal_SamplerTrilinearWrap, float4(_173, _179, 0.0, _214).xy, level(_214));
    float2 _219 = _218.yx;
    float _252 = fast::clamp(powr(((_201.w * CBDeferredDecal.cbDecal.diffuseCol.w) * (fast::clamp(1.0 - powr((_138 - 0.20000000298023223876953125) * ((_138 < 0.20000000298023223876953125) ? 5.0 : 1.19999992847442626953125), 2.0), 0.0, 1.0) * (1.0 - (_163 * _163)))) * CBDeferredDecal.cbDecal.generalParams.x, CBDeferredDecal.cbDecal.generalParams.y), 0.0, 1.0);
    float3 _269 = fast::normalize((((((CBDeferredDecal.cbDecal.matDecalTS * float4(_218.yx, sqrt(fast::clamp(1.0 + dot(_219, -_219), 0.0, 1.0)), 0.0)).xyz * 0.5) + float3(0.5)).xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _270 = abs(_269);
    float _271 = _270.z;
    float _273 = _270.y;
    float _275 = precise::max(_271, precise::max(_270.x, _273));
    float2 _284 = select(_270.xy, select(_270.xz, _270.yz, bool2(_273 < _275)), bool2(_271 < _275));
    float2 _290 = select(_284, _284.yx, bool2(_284.x < _284.y));
    _290.y = _290.y / _290.x;
    float3 _306 = (((_269 / float3(_275)).xyz * normalsFittingTex.sample(ssPointClamp, _290).w).xyz * 0.5) + float3(0.5);
    float4 _307 = float4(_306.x, _306.y, _306.z, float4(0.0).w);
    float3 _308 = sqrt(_201.xyz * CBDeferredDecal.cbDecal.diffuseCol.xyz);
    float4 _309 = float4(_308.x, _308.y, _308.z, float4(0.0).w);
    float4 _310;
    _310.x = CBDeferredDecal.cbDecal.specularCol.w * Decal_Smoothness.sample(Decal_SamplerTrilinearWrap, _174.xy, level(_195.z)).x;
    float3 _311 = sqrt(float3(dot(CBDeferredDecal.cbDecal.specularCol.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))));
    float3 _316 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _311), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _311) * 0.4980392158031463623046875) + 0.4980392158031463623046875, _90);
    float4 _317 = float4(_310.x, _316.x, _316.y, _316.z);
    _307.w = _252 * CBDeferredDecal.cbDecal.opacityParams.y;
    _309.w = _252 * CBDeferredDecal.cbDecal.opacityParams.x;
    _317.w = _252 * CBDeferredDecal.cbDecal.opacityParams.z;
    out.out_var_SV_Target0 = _307;
    out.out_var_SV_Target1 = _309;
    out.out_var_SV_Target2 = _317;
    return out;
}

