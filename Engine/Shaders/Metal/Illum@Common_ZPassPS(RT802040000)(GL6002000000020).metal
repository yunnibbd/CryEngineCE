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

constant float3 _87 = {};
constant float4 _89 = {};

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
    float4 in_var_COLOR0 [[user(locn4)]];
    float3 in_var_TEXCOORD4 [[user(locn5)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> specularTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> normalsFittingTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    float4 _108 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _109 = float3(_108.y, _108.x, _87.z);
    float2 _110 = _108.yx;
    _109.z = sqrt(fast::clamp(1.0 + dot(_110, -_110), 0.0, 1.0));
    float4 _139 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    int _151 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _153 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _109) * 0.5) + float3(0.5);
    float4 _154 = float4(_153.x, _153.y, _153.z, float4(0.0).w);
    _154.w = 0.0;
    float3 _161 = fast::normalize(((_154.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _162 = abs(_161);
    float _163 = _162.z;
    float _165 = _162.y;
    float _167 = precise::max(_163, precise::max(_162.x, _165));
    float2 _176 = select(_162.xy, select(_162.xz, _162.yz, bool2(_165 < _167)), bool2(_163 < _167));
    float2 _182 = select(_176, _176.yx, bool2(_176.x < _176.y));
    float _183 = _182.x;
    float3 _199 = (((_161 / float3(_167)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_183, _182.y / _183, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _200 = float4(_199.x, _199.y, _199.z, _154.w);
    float3 _201 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _202 = float4(_201.x, _201.y, _201.z, float4(0.0).w);
    _202.w = 0.0;
    float4 _204;
    _204.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _205 = sqrt(PER_MATERIAL.MatSpecColor.xyz * _139.xyz);
    float3 _213 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _205), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _205) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _205) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _214 = float4(_204.x, _213.x, _213.y, _213.z);
    float4 _231;
    float4 _232;
    float4 _233;
    if (_151 == 1)
    {
        float4 _228 = _202;
        _228.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _229 = _200;
        _229.w = 0.0;
        _231 = _228;
        _232 = float4(_214.x, _214.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _233 = _229;
    }
    else
    {
        float4 _223;
        if (_151 == 2)
        {
            float4 _222 = _214;
            _222.z = 0.4980392158031463623046875;
            _223 = _222;
        }
        else
        {
            _223 = _214;
        }
        _231 = _202;
        _232 = _223;
        _233 = _200;
    }
    float4 _239 = _233;
    _239.w = (float(_151) + (_233.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _252 = ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _239;
    out.out_var_SV_Target1 = _231;
    out.out_var_SV_Target2 = _232;
    out_var_SV_Target3 = ((sqrt(abs(_252)) * select(float2(-1.0), float2(1.0), _252 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

