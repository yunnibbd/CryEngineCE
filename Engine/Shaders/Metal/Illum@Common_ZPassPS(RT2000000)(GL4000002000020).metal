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
    float2 _0EmittanceMapGamma_1ObmDisplacement_2_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[64];
    float2 _0_1SSSIndex_2_3;
};

constant float3 _69 = {};
constant float4 _71 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _87 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _88 = float3(_87.y, _87.x, _69.z);
    float2 _89 = _87.yx;
    _88.z = sqrt(fast::clamp(1.0 + dot(_89, -_89), 0.0, 1.0));
    int _122 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _124 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _88) * 0.5) + float3(0.5);
    float4 _125 = float4(_124.x, _124.y, _124.z, float4(0.0).w);
    _125.w = 0.0;
    float3 _132 = fast::normalize(((_125.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _133 = abs(_132);
    float _134 = _133.z;
    float _136 = _133.y;
    float _138 = precise::max(_134, precise::max(_133.x, _136));
    float2 _147 = select(_133.xy, select(_133.xz, _133.yz, bool2(_136 < _138)), bool2(_134 < _138));
    float2 _153 = select(_147, _147.yx, bool2(_147.x < _147.y));
    _153.y = _153.y / _153.x;
    float4 _163 = normalsFittingTex.sample(ssPointClamp, _153);
    float3 _169 = (((_132 / float3(_138)).xyz * _163.w).xyz * 0.5) + float3(0.5);
    float4 _170 = float4(_169.x, _169.y, _169.z, _125.w);
    float3 _171 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _172 = float4(_171.x, _171.y, _171.z, float4(0.0).w);
    _172.w = 0.0;
    float4 _174;
    _174.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _175 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _183 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _175), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _175) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _175) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _184 = float4(_174.x, _183.x, _183.y, _183.z);
    float4 _201;
    float4 _202;
    float4 _203;
    if (_122 == 1)
    {
        float4 _198 = _172;
        _198.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _199 = _170;
        _199.w = 0.0;
        _201 = _198;
        _202 = float4(_184.x, _184.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _203 = _199;
    }
    else
    {
        float4 _193;
        if (_122 == 2)
        {
            float4 _192 = _184;
            _192.z = 0.4980392158031463623046875;
            _193 = _192;
        }
        else
        {
            _193 = _184;
        }
        _201 = _172;
        _202 = _193;
        _203 = _170;
    }
    float4 _209 = _203;
    _209.w = (float(_122) + (_203.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _209;
    out.out_var_SV_Target1 = _201;
    out.out_var_SV_Target2 = _202;
    return out;
}

