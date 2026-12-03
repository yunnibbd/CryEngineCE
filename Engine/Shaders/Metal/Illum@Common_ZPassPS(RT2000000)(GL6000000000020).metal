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

constant float3 _70 = {};
constant float4 _72 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> specularTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> normalsFittingTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _88 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _89 = float3(_88.y, _88.x, _70.z);
    float2 _90 = _88.yx;
    _89.z = sqrt(fast::clamp(1.0 + dot(_90, -_90), 0.0, 1.0));
    float4 _119 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    int _129 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _131 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _89) * 0.5) + float3(0.5);
    float4 _132 = float4(_131.x, _131.y, _131.z, float4(0.0).w);
    _132.w = 0.0;
    float3 _139 = fast::normalize(((_132.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _140 = abs(_139);
    float _141 = _140.z;
    float _143 = _140.y;
    float _145 = precise::max(_141, precise::max(_140.x, _143));
    float2 _154 = select(_140.xy, select(_140.xz, _140.yz, bool2(_143 < _145)), bool2(_141 < _145));
    float2 _160 = select(_154, _154.yx, bool2(_154.x < _154.y));
    _160.y = _160.y / _160.x;
    float4 _170 = normalsFittingTex.sample(ssPointClamp, _160);
    float3 _176 = (((_139 / float3(_145)).xyz * _170.w).xyz * 0.5) + float3(0.5);
    float4 _177 = float4(_176.x, _176.y, _176.z, _132.w);
    float3 _178 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _179 = float4(_178.x, _178.y, _178.z, float4(0.0).w);
    _179.w = 0.0;
    float4 _181;
    _181.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _182 = sqrt(PER_MATERIAL.MatSpecColor.xyz * _119.xyz);
    float3 _190 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _182), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _182) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _182) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _191 = float4(_181.x, _190.x, _190.y, _190.z);
    float4 _208;
    float4 _209;
    float4 _210;
    if (_129 == 1)
    {
        float4 _205 = _179;
        _205.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _206 = _177;
        _206.w = 0.0;
        _208 = _205;
        _209 = float4(_191.x, _191.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _210 = _206;
    }
    else
    {
        float4 _200;
        if (_129 == 2)
        {
            float4 _199 = _191;
            _199.z = 0.4980392158031463623046875;
            _200 = _199;
        }
        else
        {
            _200 = _191;
        }
        _208 = _179;
        _209 = _200;
        _210 = _177;
    }
    float4 _216 = _210;
    _216.w = (float(_129) + (_210.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _216;
    out.out_var_SV_Target1 = _208;
    out.out_var_SV_Target2 = _209;
    return out;
}

