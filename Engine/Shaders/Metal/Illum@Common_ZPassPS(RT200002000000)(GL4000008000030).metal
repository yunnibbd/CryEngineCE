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
    float3 _0EmittanceMapGamma_1_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[48];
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

constant float3 _81 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> Bump2Tex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> BlendTex [[texture(4)]], texture2d<float> smoothness2Tex [[texture(5)]], texture2d<float> diffuseTex [[texture(6)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float _115 = fast::clamp(powr((in.in_var_COLOR0.w * BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x)).x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float4 _119 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _120 = float3(_119.y, _119.x, _81.z);
    float2 _121 = _119.yx;
    _120.z = sqrt(fast::clamp(1.0 + dot(_121, -_121), 0.0, 1.0));
    float2 _129 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _132 = Bump2Tex.sample(ssMaterialAnisoHigh, _129);
    float3 _133 = float3(_132.y, _132.x, _81.z);
    float2 _134 = _132.yx;
    _133.z = sqrt(fast::clamp(1.0 + dot(_134, -_134), 0.0, 1.0));
    float3 _141 = float3(_115);
    int2 _183 = int2(gl_FragCoord.xy);
    float3 _193 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * mix(_120, _133, _141)) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _200 = (_193.xy * rsqrt((8.0 * _193.z) + 8.0)) + float2(0.5);
    bool _205 = (_183.x & 1) == (_183.y & 1);
    float3 _206 = sqrt(mix(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _129).xyz, _141) * PER_MATERIAL.MatDifColor.xyz);
    float3 _214 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _206), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _206) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _206) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _218 = select(_214.xz, _214.xy, bool2(_205));
    float4 _219 = float4(_218.x, _218.y, float4(0.0).z, float4(0.0).w);
    _219.z = _205 ? mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _129).x, _115) : _200.x;
    _219.w = _205 ? dot(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _141), float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _200.y;
    out.out_var_SV_Target0 = _219;
    return out;
}

