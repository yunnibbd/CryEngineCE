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
    float _0EmittanceMapGamma_1_2_3;
    char _m4_pad[88];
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

constant float3 _83 = {};
constant float4 _85 = {};

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
    float4 out_var_SV_Target3 [[color(3)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float3 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> specularTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - in.in_var_TEXCOORD3.w) < 0.0)
    {
        discard_fragment();
    }
    float4 _114 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _115 = float3(_114.y, _114.x, _83.z);
    float2 _116 = _114.yx;
    _115.z = sqrt(fast::clamp(1.0 + dot(_116, -_116), 0.0, 1.0));
    float4 _145 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    int _155 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _157 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _115) * 0.5) + float3(0.5);
    float4 _158 = float4(_157.x, _157.y, _157.z, float4(0.0).w);
    _158.w = 0.0;
    float3 _160 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _161 = float4(_160.x, _160.y, _160.z, float4(0.0).w);
    _161.w = 0.0;
    float4 _163;
    _163.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _164 = sqrt(PER_MATERIAL.MatSpecColor.xyz * _145.xyz);
    float3 _172 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _164), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _164) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _164) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _173 = float4(_163.x, _172.x, _172.y, _172.z);
    float4 _190;
    float4 _191;
    float4 _192;
    if (_155 == 1)
    {
        float4 _187 = _161;
        _187.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _188 = _158;
        _188.w = 0.0;
        _190 = _187;
        _191 = float4(_173.x, _173.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _192 = _188;
    }
    else
    {
        float4 _182;
        if (_155 == 2)
        {
            float4 _181 = _173;
            _181.z = 0.4980392158031463623046875;
            _182 = _181;
        }
        else
        {
            _182 = _173;
        }
        _190 = _161;
        _191 = _182;
        _192 = _158;
    }
    float4 _198 = _192;
    _198.w = (float(_155) + (_192.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _211 = ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _198;
    out.out_var_SV_Target1 = _190;
    out.out_var_SV_Target2 = _191;
    out_var_SV_Target3 = ((sqrt(abs(_211)) * select(float2(-1.0), float2(1.0), _211 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

