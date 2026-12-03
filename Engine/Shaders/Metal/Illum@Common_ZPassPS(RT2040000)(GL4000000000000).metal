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

constant float4 _65 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsFittingTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    int _98 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _100 = (fast::normalize(in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * 0.5) + float3(0.5);
    float4 _101 = float4(_100.x, _100.y, _100.z, float4(0.0).w);
    _101.w = 0.0;
    float3 _108 = fast::normalize(((_101.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _109 = abs(_108);
    float _110 = _109.z;
    float _112 = _109.y;
    float _114 = precise::max(_110, precise::max(_109.x, _112));
    float2 _123 = select(_109.xy, select(_109.xz, _109.yz, bool2(_112 < _114)), bool2(_110 < _114));
    float2 _129 = select(_123, _123.yx, bool2(_123.x < _123.y));
    float _130 = _129.x;
    float3 _146 = (((_108 / float3(_114)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_130, _129.y / _130, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _147 = float4(_146.x, _146.y, _146.z, _101.w);
    float3 _148 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _149 = float4(_148.x, _148.y, _148.z, float4(0.0).w);
    _149.w = 0.0;
    float4 _151;
    _151.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _152 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _160 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _152), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _152) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _152) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _161 = float4(_151.x, _160.x, _160.y, _160.z);
    float4 _178;
    float4 _179;
    float4 _180;
    if (_98 == 1)
    {
        float4 _175 = _149;
        _175.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _176 = _147;
        _176.w = 0.0;
        _178 = _175;
        _179 = float4(_161.x, _161.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _180 = _176;
    }
    else
    {
        float4 _170;
        if (_98 == 2)
        {
            float4 _169 = _161;
            _169.z = 0.4980392158031463623046875;
            _170 = _169;
        }
        else
        {
            _170 = _161;
        }
        _178 = _149;
        _179 = _170;
        _180 = _147;
    }
    float4 _186 = _180;
    _186.w = (float(_98) + (_180.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _186;
    out.out_var_SV_Target1 = _178;
    out.out_var_SV_Target2 = _179;
    return out;
}

