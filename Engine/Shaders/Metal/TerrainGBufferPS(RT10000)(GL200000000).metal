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

constant float4 _68 = {};
constant float _69 = {};

struct TerrainGBufferPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct TerrainGBufferPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment TerrainGBufferPS_out TerrainGBufferPS(TerrainGBufferPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> smoothnessTex [[texture(0)]], texture2d<float> terrainBaseTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    TerrainGBufferPS_out out = {};
    float4 _83 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy);
    float4 _88 = terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float4 _103 = diffuseTex.sample(ssMaterialAnisoHigh, float4(in.in_var_TEXCOORD3.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z));
    float3 _108 = sqrt((_88 * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _120 = fast::clamp(_108 + ((_83.xyz - float3(_103.xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1_2_3), float3(PER_MATERIAL._0DetailTextureStrength_1_2_3), _108)), float3(0.0), float3(1.0));
    int _140 = (!(in.in_var_TEXCOORD1.w != 0.0)) ? 0 : 2;
    float3 _142 = (fast::normalize(in.in_var_TEXCOORD1.xyz + float3(9.9999999747524270787835121154785e-07)) * 0.5) + float3(0.5);
    float4 _143 = float4(_142.x, _142.y, _142.z, float4(0.0).w);
    float3 _144 = sqrt((_120 * _120) * PER_MATERIAL.MatDifColor.xyz);
    float4 _145 = float4(_144.x, _144.y, _144.z, float4(0.0).w);
    float4 _146;
    _146.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x;
    float3 _147 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _152 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _147), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _147) * 0.4980392158031463623046875) + 0.4980392158031463623046875, _69);
    float4 _153 = float4(_146.x, _152.x, _152.y, _152.z);
    float4 _164;
    if (_140 == 1)
    {
        _164 = float4(_153.x, _153.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
    }
    else
    {
        float4 _162;
        if (_140 == 2)
        {
            float4 _161 = _153;
            _161.z = 0.4980392158031463623046875;
            _162 = _161;
        }
        else
        {
            _162 = _153;
        }
        _164 = _162;
    }
    float4 _168 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _169 = _168.x;
    _143.w = _169;
    _145.w = _169;
    float4 _172 = _164;
    _172.w = _169;
    out.out_var_SV_Target0 = _143;
    out.out_var_SV_Target1 = _145;
    out.out_var_SV_Target2 = _172;
    return out;
}

