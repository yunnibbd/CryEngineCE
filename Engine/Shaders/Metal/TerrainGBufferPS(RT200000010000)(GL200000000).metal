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
    char _m3_pad[48];
    float _0DetailTextureStrength_1_2_3;
    char _m4_pad[16];
    float4 _0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade;
    float3 _0_1_2NormalMapBumpiness_3;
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

struct TerrainGBufferPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TerrainGBufferPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment TerrainGBufferPS_out TerrainGBufferPS(TerrainGBufferPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> smoothnessTex [[texture(0)]], texture2d<float> terrainBaseTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]])
{
    TerrainGBufferPS_out out = {};
    float3 _111 = sqrt((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _123 = fast::clamp(_111 + ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy).xyz - float3(diffuseTex.sample(ssMaterialAnisoHigh, float4(in.in_var_TEXCOORD3.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z)).xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1_2_3), float3(PER_MATERIAL._0DetailTextureStrength_1_2_3), _111)), float3(0.0), float3(1.0));
    int2 _140 = int2(gl_FragCoord.xy);
    float3 _150 = fast::normalize(in.in_var_TEXCOORD1.xyz + float3(9.9999999747524270787835121154785e-07)) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    bool _162 = (_140.x & 1) == (_140.y & 1);
    float3 _163 = sqrt((_123 * _123) * PER_MATERIAL.MatDifColor.xyz);
    float3 _171 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _163), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _163) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _163) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _175 = select(_171.xz, _171.xy, bool2(_162));
    float4 _176 = float4(_175.x, _175.y, float4(0.0).z, float4(0.0).w);
    _176.z = _162 ? (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x) : ((_150.xy * rsqrt((8.0 * _150.z) + 8.0)) + float2(0.5)).x;
    _176.w = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0)).x;
    out.out_var_SV_Target0 = _176;
    return out;
}

