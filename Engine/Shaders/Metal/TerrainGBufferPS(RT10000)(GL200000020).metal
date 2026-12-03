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

constant float3 _71 = {};
constant float4 _73 = {};
constant float _74 = {};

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
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment TerrainGBufferPS_out TerrainGBufferPS(TerrainGBufferPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> terrainBaseTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    TerrainGBufferPS_out out = {};
    float4 _92 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy);
    float4 _97 = terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float4 _112 = diffuseTex.sample(ssMaterialAnisoHigh, float4(in.in_var_TEXCOORD3.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z));
    float3 _117 = sqrt((_97 * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _129 = fast::clamp(_117 + ((_92.xyz - float3(_112.xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1_2_3), float3(PER_MATERIAL._0DetailTextureStrength_1_2_3), _117)), float3(0.0), float3(1.0));
    float4 _138 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD3.xy);
    float3 _139 = float3(_138.y, _138.x, _71.z);
    float2 _140 = _138.yx;
    _139.z = sqrt(fast::clamp(1.0 + dot(_140, -_140), 0.0, 1.0));
    int _166 = (!(in.in_var_TEXCOORD1.w != 0.0)) ? 0 : 2;
    float3 _168 = (fast::normalize(float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz) * mix(float3(0.0, 0.0, 1.0), _139, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z))) * 0.5) + float3(0.5);
    float4 _169 = float4(_168.x, _168.y, _168.z, float4(0.0).w);
    float3 _170 = sqrt((_129 * _129) * PER_MATERIAL.MatDifColor.xyz);
    float4 _171 = float4(_170.x, _170.y, _170.z, float4(0.0).w);
    float4 _172;
    _172.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x;
    float3 _173 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _178 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _173), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _173) * 0.4980392158031463623046875) + 0.4980392158031463623046875, _74);
    float4 _179 = float4(_172.x, _178.x, _178.y, _178.z);
    float4 _190;
    if (_166 == 1)
    {
        _190 = float4(_179.x, _179.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
    }
    else
    {
        float4 _188;
        if (_166 == 2)
        {
            float4 _187 = _179;
            _187.z = 0.4980392158031463623046875;
            _188 = _187;
        }
        else
        {
            _188 = _179;
        }
        _190 = _188;
    }
    float4 _194 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _195 = _194.x;
    _169.w = _195;
    _171.w = _195;
    float4 _198 = _190;
    _198.w = _195;
    out.out_var_SV_Target0 = _169;
    out.out_var_SV_Target1 = _171;
    out.out_var_SV_Target2 = _198;
    return out;
}

