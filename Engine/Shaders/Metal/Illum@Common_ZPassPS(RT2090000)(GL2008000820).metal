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
    char _m5_pad[64];
    float4 _0_1_2DecalFalloff_3DecalAlphaMult;
    float4 _0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity;
};

constant float _80 = {};
constant float3 _81 = {};
constant float4 _82 = {};
constant float _83 = {};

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
    float3 in_var_TEXCOORD4 [[user(locn5)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> DecalOpacityTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _102 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _104 = float(_102.x);
    float _106 = float(_102.y);
    float2 _107 = float2(_104, _106);
    float3x3 _114 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _117 = fast::normalize((in.in_var_TEXCOORD4 * _114) * float3((float2(1.0) / _107) * precise::min(_104, _106), 1.0));
    float2 _119 = in.in_var_TEXCOORD0.xy * _107;
    float2 _124 = abs(dfdx(_119)) + abs(dfdy(_119));
    float2 _136 = (float2(_117.xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z) / float2(_117.z * (-15.0));
    float2 _140 = in.in_var_TEXCOORD0.xy - (_136 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _146 = _140 + _136;
    float4 _156;
    float _159;
    float _161;
    float _161_copy;
    float _165;
    _156 = float4(_146, 0.0, log2(precise::max(_124.x, _124.y)));
    _159 = 0.933333337306976318359375;
    _161 = heightTex.sample(ssMaterialTrilinear, _146).x;
    _165 = heightTex.sample(ssMaterialTrilinear, _140).x;
    float4 _157;
    float _160;
    float _162;
    for (int _163 = 0; _163 < 15; _156 = _157, _159 = _160, _161_copy = _161, _161 = _162, _163++, _165 = _161_copy)
    {
        if (_161 >= _159)
        {
            break;
        }
        _160 = _159 - 0.066666670143604278564453125;
        float2 _173 = _156.xy + _136;
        _157 = float4(_173.x, _173.y, _156.z, _156.w);
        _162 = heightTex.sample(ssMaterialTrilinear, _173.xy, level(_156.w)).x;
    }
    float _180 = _159 + 0.066666670143604278564453125;
    float _181 = _159 - _161;
    float _182 = _180 - _165;
    float2 _183 = _136 * 15.0;
    float4 _189 = float4(_183, _183 + _140);
    float4 _191;
    _191 = _156;
    float4 _192;
    float _195;
    float _197;
    float _199;
    float _201;
    float _203;
    float _194 = _159;
    float _196 = _180;
    float _198 = _182;
    float _200 = _181;
    float _202 = 1.0;
    int _204 = 0;
    for (; _204 < 10; _191 = _192, _194 = _195, _196 = _197, _198 = _199, _200 = _201, _202 = _203, _204++)
    {
        if (abs(_202) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _217 = ((_196 * _200) - (_194 * _198)) / (_200 - _198);
        float2 _222 = (_189.xy * (-_217)) + _189.zw;
        _192 = float4(_222.x, _222.y, _191.z, _191.w);
        _203 = _217 - heightTex.sample(ssMaterialTrilinear, _222.xy, level(_191.w)).x;
        bool _230 = _203 < 0.0;
        _195 = _230 ? _217 : _194;
        _197 = _230 ? _196 : _217;
        _199 = _230 ? _198 : _203;
        _201 = _230 ? _203 : _200;
    }
    float2 _235 = float3(_191.xy, _80).xy;
    float4 _238 = normalsTex.sample(ssMaterialAnisoHigh, _235);
    float3 _239 = float3(_238.y, _238.x, _81.z);
    float2 _240 = _238.yx;
    _239.z = sqrt(fast::clamp(1.0 + dot(_240, -_240), 0.0, 1.0));
    float3 _274 = (fast::normalize(_114 * _239) * 0.5) + float3(0.5);
    float4 _275 = float4(_274.x, _274.y, _274.z, float4(0.0).w);
    float3 _276 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _235).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _277 = float4(_276.x, _276.y, _276.z, float4(0.0).w);
    float4 _278;
    _278.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _235).x;
    float3 _279 = sqrt(float3(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))));
    float3 _284 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _279), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _279) * 0.4980392158031463623046875) + 0.4980392158031463623046875, _83);
    float4 _285 = float4(_278.x, _284.x, _284.y, _284.z);
    float _311 = fast::clamp(fast::clamp(powr((((diffuseTex.sample(ssMaterialAnisoHigh, _235).w * PER_MATERIAL.MatDifColor.w) * in.in_var_COLOR0.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0), 0.0, 1.0);
    _275.w = _311 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.z;
    _277.w = _311 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.y;
    _285.w = _311 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.w;
    out.out_var_SV_Target0 = _275;
    out.out_var_SV_Target1 = _277;
    out.out_var_SV_Target2 = _285;
    return out;
}

