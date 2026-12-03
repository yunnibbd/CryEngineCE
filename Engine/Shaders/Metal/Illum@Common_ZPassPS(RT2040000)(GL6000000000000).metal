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

constant float4 _66 = {};

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> specularTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _95 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    int _105 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _107 = (fast::normalize(in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * 0.5) + float3(0.5);
    float4 _108 = float4(_107.x, _107.y, _107.z, float4(0.0).w);
    _108.w = 0.0;
    float3 _115 = fast::normalize(((_108.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _116 = abs(_115);
    float _117 = _116.z;
    float _119 = _116.y;
    float _121 = precise::max(_117, precise::max(_116.x, _119));
    float2 _130 = select(_116.xy, select(_116.xz, _116.yz, bool2(_119 < _121)), bool2(_117 < _121));
    float2 _136 = select(_130, _130.yx, bool2(_130.x < _130.y));
    float _137 = _136.x;
    float3 _153 = (((_115 / float3(_121)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_137, _136.y / _137, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _154 = float4(_153.x, _153.y, _153.z, _108.w);
    float3 _155 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _156 = float4(_155.x, _155.y, _155.z, float4(0.0).w);
    _156.w = 0.0;
    float4 _158;
    _158.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _159 = sqrt(PER_MATERIAL.MatSpecColor.xyz * _95.xyz);
    float3 _167 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _159), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _159) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _159) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _168 = float4(_158.x, _167.x, _167.y, _167.z);
    float4 _185;
    float4 _186;
    float4 _187;
    if (_105 == 1)
    {
        float4 _182 = _156;
        _182.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _183 = _154;
        _183.w = 0.0;
        _185 = _182;
        _186 = float4(_168.x, _168.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _187 = _183;
    }
    else
    {
        float4 _177;
        if (_105 == 2)
        {
            float4 _176 = _168;
            _176.z = 0.4980392158031463623046875;
            _177 = _176;
        }
        else
        {
            _177 = _168;
        }
        _185 = _156;
        _186 = _177;
        _187 = _154;
    }
    float4 _193 = _187;
    _193.w = (float(_105) + (_187.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _193;
    out.out_var_SV_Target1 = _185;
    out.out_var_SV_Target2 = _186;
    return out;
}

