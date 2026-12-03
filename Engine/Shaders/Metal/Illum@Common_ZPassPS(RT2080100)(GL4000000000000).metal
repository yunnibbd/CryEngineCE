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

constant float4 _61 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> smoothnessTex [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - in.in_var_TEXCOORD3.w) < 0.0)
    {
        discard_fragment();
    }
    int _105 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _107 = (fast::normalize(in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * 0.5) + float3(0.5);
    float4 _108 = float4(_107.x, _107.y, _107.z, float4(0.0).w);
    _108.w = 0.0;
    float3 _110 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _111 = float4(_110.x, _110.y, _110.z, float4(0.0).w);
    _111.w = 0.0;
    float4 _113;
    _113.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _114 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _122 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _114), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _114) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _114) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _123 = float4(_113.x, _122.x, _122.y, _122.z);
    float4 _140;
    float4 _141;
    float4 _142;
    if (_105 == 1)
    {
        float4 _137 = _111;
        _137.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _138 = _108;
        _138.w = 0.0;
        _140 = _137;
        _141 = float4(_123.x, _123.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _142 = _138;
    }
    else
    {
        float4 _132;
        if (_105 == 2)
        {
            float4 _131 = _123;
            _131.z = 0.4980392158031463623046875;
            _132 = _131;
        }
        else
        {
            _132 = _123;
        }
        _140 = _111;
        _141 = _132;
        _142 = _108;
    }
    float4 _148 = _142;
    _148.w = (float(_105) + (_142.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _148;
    out.out_var_SV_Target1 = _140;
    out.out_var_SV_Target2 = _141;
    return out;
}

