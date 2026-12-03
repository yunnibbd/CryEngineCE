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

constant float4 _81 = {};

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
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float3 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsFittingTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    int _116 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _118 = (fast::normalize(in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * 0.5) + float3(0.5);
    float4 _119 = float4(_118.x, _118.y, _118.z, float4(0.0).w);
    _119.w = 0.0;
    float3 _126 = fast::normalize(((_119.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _127 = abs(_126);
    float _128 = _127.z;
    float _130 = _127.y;
    float _132 = precise::max(_128, precise::max(_127.x, _130));
    float2 _141 = select(_127.xy, select(_127.xz, _127.yz, bool2(_130 < _132)), bool2(_128 < _132));
    float2 _147 = select(_141, _141.yx, bool2(_141.x < _141.y));
    float _148 = _147.x;
    float3 _164 = (((_126 / float3(_132)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_148, _147.y / _148, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _165 = float4(_164.x, _164.y, _164.z, _119.w);
    float3 _166 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _167 = float4(_166.x, _166.y, _166.z, float4(0.0).w);
    _167.w = 0.0;
    float4 _169;
    _169.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _170 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _178 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _170), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _170) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _170) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _179 = float4(_169.x, _178.x, _178.y, _178.z);
    float4 _196;
    float4 _197;
    float4 _198;
    if (_116 == 1)
    {
        float4 _193 = _167;
        _193.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _194 = _165;
        _194.w = 0.0;
        _196 = _193;
        _197 = float4(_179.x, _179.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _198 = _194;
    }
    else
    {
        float4 _188;
        if (_116 == 2)
        {
            float4 _187 = _179;
            _187.z = 0.4980392158031463623046875;
            _188 = _187;
        }
        else
        {
            _188 = _179;
        }
        _196 = _167;
        _197 = _188;
        _198 = _165;
    }
    float4 _204 = _198;
    _204.w = (float(_116) + (_198.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _217 = ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _204;
    out.out_var_SV_Target1 = _196;
    out.out_var_SV_Target2 = _197;
    out_var_SV_Target3 = ((sqrt(abs(_217)) * select(float2(-1.0), float2(1.0), _217 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

