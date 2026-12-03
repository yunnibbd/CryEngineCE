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
    float3 _0Melanin_1SSSIndex_2TranslucencyMultiplier_3;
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

constant float4 _79 = {};
constant float _80 = {};

struct SkinZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct SkinZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment SkinZPassPS_out SkinZPassPS(SkinZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> opacityTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]])
{
    SkinZPassPS_out out = {};
    float3 _110 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz;
    float _140 = ((gl_FragCoord.w * CBPerViewGlobal.CV_ProjRatio.w) > 10.0) ? 0.0 : PER_MATERIAL._0Melanin_1SSSIndex_2TranslucencyMultiplier_3.y;
    float3 _148 = fast::normalize(((((fast::normalize(cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * 0.5) + float3(0.5)).xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _149 = abs(_148);
    float _150 = _149.z;
    float _152 = _149.y;
    float _154 = precise::max(_150, precise::max(_149.x, _152));
    float2 _163 = select(_149.xy, select(_149.xz, _149.yz, bool2(_152 < _154)), bool2(_150 < _154));
    float2 _169 = select(_163, _163.yx, bool2(_163.x < _163.y));
    float _170 = _169.x;
    float3 _186 = (((_148 / float3(_154)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_170, _169.y / _170, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _187 = float4(_186.x, _186.y, _186.z, float4(0.0).w);
    float3 _188 = sqrt(_110 * mix(float3(1.0), _110 * dot(_110, float3(0.3300000131130218505859375, 0.589999973773956298828125, 0.10999999940395355224609375)), float3(PER_MATERIAL._0Melanin_1SSSIndex_2TranslucencyMultiplier_3.x)));
    float4 _189 = float4(_188.x, _188.y, _188.z, float4(0.0).w);
    float4 _190;
    _190.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _193 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), sqrt(PER_MATERIAL.MatSpecColor.xyz)), _80, _80);
    float4 _194 = float4(_190.x, _193.x, _193.y, _193.z);
    _189.w = (fract(_140) > 0.00999999977648258209228515625) ? (_140 * 0.2502443790435791015625) : 0.0;
    float3 _200 = sqrt(exp(float3(-8.0, -40.0, -64.0) * (1.0 - fast::clamp(opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x * PER_MATERIAL._0Melanin_1SSSIndex_2TranslucencyMultiplier_3.z, 0.0, 1.0))));
    float _201 = dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _200);
    float3 _208 = float3(_201, (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _200) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _200) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    _187.w = (1.0 + (_201 * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _187;
    out.out_var_SV_Target1 = _189;
    out.out_var_SV_Target2 = float4(_194.x, _194.y, _208.y, _208.z);
    return out;
}

