#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[96];
    float4 CM_DetailTilingAndAlphaRef;
    char _m3_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m4_pad[48];
    float _0EmittanceMapGamma_1_2_3;
    char _m5_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m6_pad[32];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

constant float3 _86 = {};

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_COLOR0 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> detailTex [[texture(3)]], texture2d<float> Bump2Tex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> BlendTex [[texture(6)]], texture2d<float> smoothness2Tex [[texture(7)]], texture2d<float> diffuseTex [[texture(8)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float _120 = fast::clamp(powr((in.in_var_COLOR0.w * BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x)).x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float4 _124 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _125 = float3(_124.y, _124.x, _86.z);
    float2 _126 = _124.yx;
    _125.z = sqrt(fast::clamp(1.0 + dot(_126, -_126), 0.0, 1.0));
    float2 _134 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _137 = Bump2Tex.sample(ssMaterialAnisoHigh, _134);
    float3 _138 = float3(_137.y, _137.x, _86.z);
    float2 _139 = _137.yx;
    _138.z = sqrt(fast::clamp(1.0 + dot(_139, -_139), 0.0, 1.0));
    float3 _146 = float3(_120);
    float3 _147 = mix(_125, _138, _146);
    float4 _167 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _170 = _147.xy + _167.xy;
    float _189 = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _134).x, _120);
    float3 _219 = mix(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _134).xyz, _146) * PER_MATERIAL.MatDifColor.xyz;
    int2 _224 = int2(gl_FragCoord.xy);
    float3 _234 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * float3(_170.x, _170.y, _147.z)) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _241 = (_234.xy * rsqrt((8.0 * _234.z) + 8.0)) + float2(0.5);
    bool _246 = (_224.x & 1) == (_224.y & 1);
    float3 _247 = sqrt(_219 + (_219 * _167.z));
    float3 _255 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _247), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _247) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _247) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _259 = select(_255.xz, _255.xy, bool2(_246));
    float4 _260 = float4(_259.x, _259.y, float4(0.0).z, float4(0.0).w);
    _260.z = _246 ? (_189 + (_189 * _167.w)) : _241.x;
    _260.w = _246 ? dot(mix(PER_MATERIAL.MatSpecColor.xyz * specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _146), float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _241.y;
    out.out_var_SV_Target0 = _260;
    return out;
}

