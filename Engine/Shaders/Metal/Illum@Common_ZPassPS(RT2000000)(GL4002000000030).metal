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
    char _m4_pad[64];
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
    float4 _106 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _112 = fast::clamp(powr((in.in_var_COLOR0.w * _106.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float4 _116 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _117 = float3(_116.y, _116.x, _76.z);
    float2 _118 = _116.yx;
    _117.z = sqrt(fast::clamp(1.0 + dot(_118, -_118), 0.0, 1.0));
    float2 _126 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _129 = Bump2Tex.sample(ssMaterialAnisoHigh, _126);
    float3 _130 = float3(_129.y, _129.x, _76.z);
    float2 _131 = _129.yx;
    _130.z = sqrt(fast::clamp(1.0 + dot(_131, -_131), 0.0, 1.0));
    float3 _138 = float3(_112);
    int _184 = int(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y != 0.0);
    float3 _186 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * mix(_117, _130, _138)) * 0.5) + float3(0.5);
    float4 _187 = float4(_186.x, _186.y, _186.z, float4(0.0).w);
    _187.w = 0.0;
    float3 _194 = fast::normalize(((_187.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _195 = abs(_194);
    float _196 = _195.z;
    float _198 = _195.y;
    float _200 = precise::max(_196, precise::max(_195.x, _198));
    float2 _209 = select(_195.xy, select(_195.xz, _195.yz, bool2(_198 < _200)), bool2(_196 < _200));
    float2 _215 = select(_209, _209.yx, bool2(_209.x < _209.y));
    _215.y = _215.y / _215.x;
    float4 _225 = normalsFittingTex.sample(ssPointClamp, _215);
    float3 _231 = (((_194 / float3(_200)).xyz * _225.w).xyz * 0.5) + float3(0.5);
    float4 _232 = float4(_231.x, _231.y, _231.z, _187.w);
    float3 _233 = sqrt((mix(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _126).xyz, _138) * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _234 = float4(_233.x, _233.y, _233.z, float4(0.0).w);
    _234.w = 0.0;
    float4 _236;
    _236.x = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _126).x, _112);
    float3 _237 = sqrt(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _138));
    float3 _245 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _237), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _237) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _237) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _246 = float4(_236.x, _245.x, _245.y, _245.z);
    float4 _263;
    float4 _264;
    float4 _265;
    if (_184 == 1)
    {
        float4 _260 = _234;
        _260.w = (fract(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _261 = _232;
        _261.w = 0.0;
        _263 = _260;
        _264 = float4(_246.x, _246.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _265 = _261;
    }
    else
    {
        float4 _255;
        if (_184 == 2)
        {
            float4 _254 = _246;
            _254.z = 0.4980392158031463623046875;
            _255 = _254;
        }
        else
        {
            _255 = _246;
        }
        _263 = _234;
        _264 = _255;
        _265 = _232;
    }
    float4 _271 = _265;
    _271.w = (float(_184) + (_265.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _271;
    out.out_var_SV_Target1 = _263;
    out.out_var_SV_Target2 = _264;
    return out;
}

