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

constant float3 _86 = {};
constant float4 _88 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> specularTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> normalsFittingTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    float4 _106 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _107 = float3(_106.y, _106.x, _86.z);
    float2 _108 = _106.yx;
    _107.z = sqrt(fast::clamp(1.0 + dot(_108, -_108), 0.0, 1.0));
    float4 _137 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    int _147 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _149 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _107) * 0.5) + float3(0.5);
    float4 _150 = float4(_149.x, _149.y, _149.z, float4(0.0).w);
    _150.w = 0.0;
    float3 _157 = fast::normalize(((_150.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _158 = abs(_157);
    float _159 = _158.z;
    float _161 = _158.y;
    float _163 = precise::max(_159, precise::max(_158.x, _161));
    float2 _172 = select(_158.xy, select(_158.xz, _158.yz, bool2(_161 < _163)), bool2(_159 < _163));
    float2 _178 = select(_172, _172.yx, bool2(_172.x < _172.y));
    float _179 = _178.x;
    float3 _195 = (((_157 / float3(_163)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_179, _178.y / _179, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _196 = float4(_195.x, _195.y, _195.z, _150.w);
    float3 _197 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _198 = float4(_197.x, _197.y, _197.z, float4(0.0).w);
    _198.w = 0.0;
    float4 _200;
    _200.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _201 = sqrt(PER_MATERIAL.MatSpecColor.xyz * _137.xyz);
    float3 _209 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _201), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _201) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _201) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _210 = float4(_200.x, _209.x, _209.y, _209.z);
    float4 _227;
    float4 _228;
    float4 _229;
    if (_147 == 1)
    {
        float4 _224 = _198;
        _224.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _225 = _196;
        _225.w = 0.0;
        _227 = _224;
        _228 = float4(_210.x, _210.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _229 = _225;
    }
    else
    {
        float4 _219;
        if (_147 == 2)
        {
            float4 _218 = _210;
            _218.z = 0.4980392158031463623046875;
            _219 = _218;
        }
        else
        {
            _219 = _210;
        }
        _227 = _198;
        _228 = _219;
        _229 = _196;
    }
    float4 _235 = _229;
    _235.w = (float(_147) + (_229.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _248 = ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _235;
    out.out_var_SV_Target1 = _227;
    out.out_var_SV_Target2 = _228;
    out_var_SV_Target3 = ((sqrt(abs(_248)) * select(float2(-1.0), float2(1.0), _248 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

