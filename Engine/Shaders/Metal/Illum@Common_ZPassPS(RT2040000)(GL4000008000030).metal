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
    float3 _0EmittanceMapGamma_1_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[48];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
};

constant float3 _76 = {};
constant float4 _78 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> Bump2Tex [[texture(2)]], texture2d<float> normalsFittingTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> BlendTex [[texture(5)]], texture2d<float> smoothness2Tex [[texture(6)]], texture2d<float> diffuseTex [[texture(7)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _105 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _111 = fast::clamp(powr((in.in_var_COLOR0.w * _105.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float4 _115 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _116 = float3(_115.y, _115.x, _76.z);
    float2 _117 = _115.yx;
    _116.z = sqrt(fast::clamp(1.0 + dot(_117, -_117), 0.0, 1.0));
    float2 _125 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _128 = Bump2Tex.sample(ssMaterialAnisoHigh, _125);
    float3 _129 = float3(_128.y, _128.x, _76.z);
    float2 _130 = _128.yx;
    _129.z = sqrt(fast::clamp(1.0 + dot(_130, -_130), 0.0, 1.0));
    float3 _137 = float3(_111);
    int _181 = int(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y != 0.0);
    float3 _183 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * mix(_116, _129, _137)) * 0.5) + float3(0.5);
    float4 _184 = float4(_183.x, _183.y, _183.z, float4(0.0).w);
    _184.w = 0.0;
    float3 _191 = fast::normalize(((_184.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _192 = abs(_191);
    float _193 = _192.z;
    float _195 = _192.y;
    float _197 = precise::max(_193, precise::max(_192.x, _195));
    float2 _206 = select(_192.xy, select(_192.xz, _192.yz, bool2(_195 < _197)), bool2(_193 < _197));
    float2 _212 = select(_206, _206.yx, bool2(_206.x < _206.y));
    float _213 = _212.x;
    float3 _229 = (((_191 / float3(_197)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_213, _212.y / _213, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _230 = float4(_229.x, _229.y, _229.z, _184.w);
    float3 _231 = sqrt(mix(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _125).xyz, _137) * PER_MATERIAL.MatDifColor.xyz);
    float4 _232 = float4(_231.x, _231.y, _231.z, float4(0.0).w);
    _232.w = 0.0;
    float4 _234;
    _234.x = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _125).x, _111);
    float3 _235 = sqrt(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _137));
    float3 _243 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _235), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _235) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _235) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _244 = float4(_234.x, _243.x, _243.y, _243.z);
    float4 _261;
    float4 _262;
    float4 _263;
    if (_181 == 1)
    {
        float4 _258 = _232;
        _258.w = (fract(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _259 = _230;
        _259.w = 0.0;
        _261 = _258;
        _262 = float4(_244.x, _244.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _263 = _259;
    }
    else
    {
        float4 _253;
        if (_181 == 2)
        {
            float4 _252 = _244;
            _252.z = 0.4980392158031463623046875;
            _253 = _252;
        }
        else
        {
            _253 = _244;
        }
        _261 = _232;
        _262 = _253;
        _263 = _230;
    }
    float4 _269 = _263;
    _269.w = (float(_181) + (_263.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _269;
    out.out_var_SV_Target1 = _261;
    out.out_var_SV_Target2 = _262;
    return out;
}

