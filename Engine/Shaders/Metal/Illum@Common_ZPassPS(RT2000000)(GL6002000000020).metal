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

constant float3 _71 = {};
constant float4 _73 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> specularTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> normalsFittingTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _90 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _91 = float3(_90.y, _90.x, _71.z);
    float2 _92 = _90.yx;
    _91.z = sqrt(fast::clamp(1.0 + dot(_92, -_92), 0.0, 1.0));
    float4 _121 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    int _133 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _135 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _91) * 0.5) + float3(0.5);
    float4 _136 = float4(_135.x, _135.y, _135.z, float4(0.0).w);
    _136.w = 0.0;
    float3 _143 = fast::normalize(((_136.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _144 = abs(_143);
    float _145 = _144.z;
    float _147 = _144.y;
    float _149 = precise::max(_145, precise::max(_144.x, _147));
    float2 _158 = select(_144.xy, select(_144.xz, _144.yz, bool2(_147 < _149)), bool2(_145 < _149));
    float2 _164 = select(_158, _158.yx, bool2(_158.x < _158.y));
    _164.y = _164.y / _164.x;
    float4 _174 = normalsFittingTex.sample(ssPointClamp, _164);
    float3 _180 = (((_143 / float3(_149)).xyz * _174.w).xyz * 0.5) + float3(0.5);
    float4 _181 = float4(_180.x, _180.y, _180.z, _136.w);
    float3 _182 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _183 = float4(_182.x, _182.y, _182.z, float4(0.0).w);
    _183.w = 0.0;
    float4 _185;
    _185.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _186 = sqrt(PER_MATERIAL.MatSpecColor.xyz * _121.xyz);
    float3 _194 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _186), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _186) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _186) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _195 = float4(_185.x, _194.x, _194.y, _194.z);
    float4 _212;
    float4 _213;
    float4 _214;
    if (_133 == 1)
    {
        float4 _209 = _183;
        _209.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _210 = _181;
        _210.w = 0.0;
        _212 = _209;
        _213 = float4(_195.x, _195.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _214 = _210;
    }
    else
    {
        float4 _204;
        if (_133 == 2)
        {
            float4 _203 = _195;
            _203.z = 0.4980392158031463623046875;
            _204 = _203;
        }
        else
        {
            _204 = _195;
        }
        _212 = _183;
        _213 = _204;
        _214 = _181;
    }
    float4 _220 = _214;
    _220.w = (float(_133) + (_214.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _220;
    out.out_var_SV_Target1 = _212;
    out.out_var_SV_Target2 = _213;
    return out;
}

