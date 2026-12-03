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
    float3 _0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[64];
    float2 _0_1SSSIndex_2_3;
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
    float3 in_var_TEXCOORD4 [[user(locn5)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], texture2d<float> heightTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _101 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _103 = float(_101.x);
    float _105 = float(_101.y);
    float3x3 _113 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _117 = -fast::normalize((in.in_var_TEXCOORD4 * _113) * float3((float2(1.0) / float2(_103, _105)) * precise::min(_103, _105), 1.0));
    float _118 = -PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z;
    float3 _123;
    _123 = float3(in.in_var_TEXCOORD0.xy, 0.0);
    for (int _126 = 0; _126 < 2; )
    {
        float2 _135 = normalsTex.sample(ssMaterialAnisoHigh, _123.xy).yx;
        _123 += (_117 * (((PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.y * (heightTex.sample(ssMaterialTrilinear, _123.xy).x + _118)) - _123.z) * sqrt(fast::clamp(1.0 + dot(_135, -_135), 0.0, 1.0))));
        _126++;
        continue;
    }
    float4 _156 = normalsTex.sample(ssMaterialAnisoHigh, _123.xy);
    float3 _157 = float3(_156.y, _156.x, _81.z);
    float2 _158 = _156.yx;
    _157.z = sqrt(fast::clamp(1.0 + dot(_158, -_158), 0.0, 1.0));
    int2 _190 = int2(gl_FragCoord.xy);
    float3 _200 = fast::normalize(_113 * _157) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _207 = (_200.xy * rsqrt((8.0 * _200.z) + 8.0)) + float2(0.5);
    bool _212 = (_190.x & 1) == (_190.y & 1);
    float3 _213 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _123.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float3 _221 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _213), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _213) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _213) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _225 = select(_221.xz, _221.xy, bool2(_212));
    float4 _226 = float4(_225.x, _225.y, float4(0.0).z, float4(0.0).w);
    _226.z = _212 ? (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _123.xy).x) : _207.x;
    _226.w = _212 ? dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _207.y;
    out.out_var_SV_Target0 = _226;
    return out;
}

