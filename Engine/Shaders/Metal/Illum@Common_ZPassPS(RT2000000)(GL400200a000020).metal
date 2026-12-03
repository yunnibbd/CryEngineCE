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
    float3 _0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[64];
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
    float4 in_var_COLOR0 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _89 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _90 = float3(_89.y, _89.x, _70.z);
    float2 _91 = _89.yx;
    _90.z = sqrt(fast::clamp(1.0 + dot(_91, -_91), 0.0, 1.0));
    int _126 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _128 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _90) * 0.5) + float3(0.5);
    float4 _129 = float4(_128.x, _128.y, _128.z, float4(0.0).w);
    _129.w = 0.0;
    float3 _136 = fast::normalize(((_129.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _137 = abs(_136);
    float _138 = _137.z;
    float _140 = _137.y;
    float _142 = precise::max(_138, precise::max(_137.x, _140));
    float2 _151 = select(_137.xy, select(_137.xz, _137.yz, bool2(_140 < _142)), bool2(_138 < _142));
    float2 _157 = select(_151, _151.yx, bool2(_151.x < _151.y));
    _157.y = _157.y / _157.x;
    float4 _167 = normalsFittingTex.sample(ssPointClamp, _157);
    float3 _173 = (((_136 / float3(_142)).xyz * _167.w).xyz * 0.5) + float3(0.5);
    float4 _174 = float4(_173.x, _173.y, _173.z, _129.w);
    float3 _175 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _176 = float4(_175.x, _175.y, _175.z, float4(0.0).w);
    _176.w = 0.0;
    float4 _178;
    _178.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _179 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _187 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _179), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _179) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _179) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _188 = float4(_178.x, _187.x, _187.y, _187.z);
    float4 _205;
    float4 _206;
    float4 _207;
    if (_126 == 1)
    {
        float4 _202 = _176;
        _202.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _203 = _174;
        _203.w = 0.0;
        _205 = _202;
        _206 = float4(_188.x, _188.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _207 = _203;
    }
    else
    {
        float4 _197;
        if (_126 == 2)
        {
            float4 _196 = _188;
            _196.z = 0.4980392158031463623046875;
            _197 = _196;
        }
        else
        {
            _197 = _188;
        }
        _205 = _176;
        _206 = _197;
        _207 = _174;
    }
    float4 _213 = _207;
    _213.w = (float(_126) + (_207.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _213;
    out.out_var_SV_Target1 = _205;
    out.out_var_SV_Target2 = _206;
    return out;
}

