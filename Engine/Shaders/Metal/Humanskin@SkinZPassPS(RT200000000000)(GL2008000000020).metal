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

constant float3 _97 = {};

struct SkinZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SkinZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment SkinZPassPS_out SkinZPassPS(SkinZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> customSecondaryTex [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> customTex [[texture(4)]], texture2d<float> diffuseTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]])
{
    SkinZPassPS_out out = {};
    float4 _113 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _114 = float3(_113.y, _113.x, _97.z);
    float2 _115 = _113.yx;
    _114.z = sqrt(fast::clamp(1.0 + dot(_115, -_115), 0.0, 1.0));
    float4 _125 = customSecondaryTex.sample(ssPointClamp, in.in_var_TEXCOORD0.xy);
    float4 _126 = _125 * 3.400000095367431640625;
    float2 _160 = _114.xy + (customTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).yx * fast::clamp(((dot(fast::clamp(_126, float4(0.0), float4(1.0)) * float4(_125 < float4(0.3333333432674407958984375)), CBPerDraw.CD_WrinklesMask0) + dot(fast::clamp(_126 + float4(-1.26666676998138427734375), float4(0.0), float4(1.0)) * float4(_125 < float4(0.68627452850341796875)), CBPerDraw.CD_WrinklesMask1)) + dot(fast::clamp(_126 + float4(-2.400000095367431640625), float4(0.0), float4(1.0)), CBPerDraw.CD_WrinklesMask2)) * PER_MATERIAL._0_1WrinklesBlend_2_3.y, 0.0, 1.0));
    float3 _183 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz;
    int2 _200 = int2(gl_FragCoord.xy);
    float3 _210 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * fast::normalize(float3(_160.x, _160.y, _114.z))) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _217 = (_210.xy * rsqrt((8.0 * _210.z) + 8.0)) + float2(0.5);
    bool _222 = (_200.x & 1) == (_200.y & 1);
    float3 _223 = sqrt(_183 * mix(float3(1.0), _183 * dot(_183, float3(0.3300000131130218505859375, 0.589999973773956298828125, 0.10999999940395355224609375)), float3(PER_MATERIAL._0Melanin_1SSSIndex_2TranslucencyMultiplier_3.x)));
    float3 _231 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _223), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _223) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _223) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _235 = select(_231.xz, _231.xy, bool2(_222));
    float4 _236 = float4(_235.x, _235.y, float4(0.0).z, float4(0.0).w);
    _236.z = _222 ? (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x) : _217.x;
    _236.w = _222 ? dot(PER_MATERIAL.MatSpecColor.xyz * specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _217.y;
    out.out_var_SV_Target0 = _236;
    return out;
}

