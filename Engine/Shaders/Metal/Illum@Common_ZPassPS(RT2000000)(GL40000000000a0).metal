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
    char _m6_pad[48];
    float2 _0_1SSSIndex_2_3;
};

constant float3 _68 = {};
constant float4 _70 = {};

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> detailTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _86 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _87 = float3(_86.y, _86.x, _68.z);
    float2 _88 = _86.yx;
    _87.z = sqrt(fast::clamp(1.0 + dot(_88, -_88), 0.0, 1.0));
    float4 _114 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _117 = _87.xy + _114.xy;
    float _130 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _144 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz;
    int _151 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _153 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * float3(_117.x, _117.y, _87.z)) * 0.5) + float3(0.5);
    float4 _154 = float4(_153.x, _153.y, _153.z, float4(0.0).w);
    _154.w = 0.0;
    float3 _156 = sqrt(_144 + (_144 * _114.z));
    float4 _157 = float4(_156.x, _156.y, _156.z, float4(0.0).w);
    _157.w = 0.0;
    float4 _159;
    _159.x = _130 + (_130 * _114.w);
    float3 _160 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _168 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _160), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _160) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _160) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _169 = float4(_159.x, _168.x, _168.y, _168.z);
    float4 _186;
    float4 _187;
    float4 _188;
    if (_151 == 1)
    {
        float4 _183 = _157;
        _183.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _184 = _154;
        _184.w = 0.0;
        _186 = _183;
        _187 = float4(_169.x, _169.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _188 = _184;
    }
    else
    {
        float4 _178;
        if (_151 == 2)
        {
            float4 _177 = _169;
            _177.z = 0.4980392158031463623046875;
            _178 = _177;
        }
        else
        {
            _178 = _169;
        }
        _186 = _157;
        _187 = _178;
        _188 = _154;
    }
    float4 _194 = _188;
    _194.w = (float(_151) + (_188.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _194;
    out.out_var_SV_Target1 = _186;
    out.out_var_SV_Target2 = _187;
    return out;
}

