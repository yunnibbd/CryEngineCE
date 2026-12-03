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
    float2 _0_1WrinklesBlend_2_3;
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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
    float4 CD_SkinningInfo;
    float4 CD_WrinklesMask0;
    float4 CD_WrinklesMask1;
    float4 CD_WrinklesMask2;
};

constant float3 _104 = {};
constant float4 _105 = {};
constant float _106 = {};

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

fragment SkinZPassPS_out SkinZPassPS(SkinZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> customSecondaryTex [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> opacityTex [[texture(3)]], texture2d<float> normalsFittingTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> customTex [[texture(6)]], texture2d<float> diffuseTex [[texture(7)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]])
{
    SkinZPassPS_out out = {};
    float4 _121 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _122 = float3(_121.y, _121.x, _104.z);
    float2 _123 = _121.yx;
    _122.z = sqrt(fast::clamp(1.0 + dot(_123, -_123), 0.0, 1.0));
    float4 _133 = customSecondaryTex.sample(ssPointClamp, in.in_var_TEXCOORD0.xy);
    float4 _134 = _133 * 3.400000095367431640625;
    float2 _168 = _122.xy + (customTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).yx * fast::clamp(((dot(fast::clamp(_134, float4(0.0), float4(1.0)) * float4(_133 < float4(0.3333333432674407958984375)), CBPerDraw.CD_WrinklesMask0) + dot(fast::clamp(_134 + float4(-1.26666676998138427734375), float4(0.0), float4(1.0)) * float4(_133 < float4(0.68627452850341796875)), CBPerDraw.CD_WrinklesMask1)) + dot(fast::clamp(_134 + float4(-2.400000095367431640625), float4(0.0), float4(1.0)), CBPerDraw.CD_WrinklesMask2)) * PER_MATERIAL._0_1WrinklesBlend_2_3.y, 0.0, 1.0));
    float3 _191 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz;
    float _227 = ((gl_FragCoord.w * CBPerViewGlobal.CV_ProjRatio.w) > 10.0) ? 0.0 : PER_MATERIAL._0Melanin_1SSSIndex_2TranslucencyMultiplier_3.y;
    float3 _235 = fast::normalize(((((fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * fast::normalize(float3(_168.x, _168.y, _122.z))) * 0.5) + float3(0.5)).xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _236 = abs(_235);
    float _237 = _236.z;
    float _239 = _236.y;
    float _241 = precise::max(_237, precise::max(_236.x, _239));
    float2 _250 = select(_236.xy, select(_236.xz, _236.yz, bool2(_239 < _241)), bool2(_237 < _241));
    float2 _256 = select(_250, _250.yx, bool2(_250.x < _250.y));
    float _257 = _256.x;
    float3 _273 = (((_235 / float3(_241)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_257, _256.y / _257, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _274 = float4(_273.x, _273.y, _273.z, float4(0.0).w);
    float3 _275 = sqrt(_191 * mix(float3(1.0), _191 * dot(_191, float3(0.3300000131130218505859375, 0.589999973773956298828125, 0.10999999940395355224609375)), float3(PER_MATERIAL._0Melanin_1SSSIndex_2TranslucencyMultiplier_3.x)));
    float4 _276 = float4(_275.x, _275.y, _275.z, float4(0.0).w);
    float4 _277;
    _277.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _280 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), sqrt(PER_MATERIAL.MatSpecColor.xyz * specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz)), _106, _106);
    float4 _281 = float4(_277.x, _280.x, _280.y, _280.z);
    _276.w = (fract(_227) > 0.00999999977648258209228515625) ? (_227 * 0.2502443790435791015625) : 0.0;
    float3 _287 = sqrt(exp(float3(-8.0, -40.0, -64.0) * (1.0 - fast::clamp(opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x * PER_MATERIAL._0Melanin_1SSSIndex_2TranslucencyMultiplier_3.z, 0.0, 1.0))));
    float _288 = dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _287);
    float3 _295 = float3(_288, (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _287) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _287) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    _274.w = (1.0 + (_288 * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _274;
    out.out_var_SV_Target1 = _276;
    out.out_var_SV_Target2 = float4(_281.x, _281.y, _295.y, _295.z);
    return out;
}

