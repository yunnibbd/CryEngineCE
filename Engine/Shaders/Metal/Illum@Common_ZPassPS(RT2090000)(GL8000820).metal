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

constant float _78 = {};
constant float3 _79 = {};
constant float4 _80 = {};
constant float _81 = {};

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
    float3 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> DecalOpacityTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _99 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _101 = float(_99.x);
    float _103 = float(_99.y);
    float2 _104 = float2(_101, _103);
    float3x3 _111 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _114 = fast::normalize((in.in_var_TEXCOORD4 * _111) * float3((float2(1.0) / _104) * precise::min(_101, _103), 1.0));
    float2 _116 = in.in_var_TEXCOORD0.xy * _104;
    float2 _121 = abs(dfdx(_116)) + abs(dfdy(_116));
    float2 _133 = (float2(_114.xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z) / float2(_114.z * (-15.0));
    float2 _137 = in.in_var_TEXCOORD0.xy - (_133 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _143 = _137 + _133;
    float4 _153;
    float _156;
    float _158;
    float _158_copy;
    float _162;
    _153 = float4(_143, 0.0, log2(precise::max(_121.x, _121.y)));
    _156 = 0.933333337306976318359375;
    _158 = heightTex.sample(ssMaterialTrilinear, _143).x;
    _162 = heightTex.sample(ssMaterialTrilinear, _137).x;
    float4 _154;
    float _157;
    float _159;
    for (int _160 = 0; _160 < 15; _153 = _154, _156 = _157, _158_copy = _158, _158 = _159, _160++, _162 = _158_copy)
    {
        if (_158 >= _156)
        {
            break;
        }
        _157 = _156 - 0.066666670143604278564453125;
        float2 _170 = _153.xy + _133;
        _154 = float4(_170.x, _170.y, _153.z, _153.w);
        _159 = heightTex.sample(ssMaterialTrilinear, _170.xy, level(_153.w)).x;
    }
    float _177 = _156 + 0.066666670143604278564453125;
    float _178 = _156 - _158;
    float _179 = _177 - _162;
    float2 _180 = _133 * 15.0;
    float4 _186 = float4(_180, _180 + _137);
    float4 _188;
    _188 = _153;
    float4 _189;
    float _192;
    float _194;
    float _196;
    float _198;
    float _200;
    float _191 = _156;
    float _193 = _177;
    float _195 = _179;
    float _197 = _178;
    float _199 = 1.0;
    int _201 = 0;
    for (; _201 < 10; _188 = _189, _191 = _192, _193 = _194, _195 = _196, _197 = _198, _199 = _200, _201++)
    {
        if (abs(_199) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _214 = ((_193 * _197) - (_191 * _195)) / (_197 - _195);
        float2 _219 = (_186.xy * (-_214)) + _186.zw;
        _189 = float4(_219.x, _219.y, _188.z, _188.w);
        _200 = _214 - heightTex.sample(ssMaterialTrilinear, _219.xy, level(_188.w)).x;
        bool _227 = _200 < 0.0;
        _192 = _227 ? _214 : _191;
        _194 = _227 ? _193 : _214;
        _196 = _227 ? _195 : _200;
        _198 = _227 ? _200 : _197;
    }
    float2 _232 = float3(_188.xy, _78).xy;
    float4 _235 = normalsTex.sample(ssMaterialAnisoHigh, _232);
    float3 _236 = float3(_235.y, _235.x, _79.z);
    float2 _237 = _235.yx;
    _236.z = sqrt(fast::clamp(1.0 + dot(_237, -_237), 0.0, 1.0));
    float3 _269 = (fast::normalize(_111 * _236) * 0.5) + float3(0.5);
    float4 _270 = float4(_269.x, _269.y, _269.z, float4(0.0).w);
    float3 _271 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, _232).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _272 = float4(_271.x, _271.y, _271.z, float4(0.0).w);
    float4 _273;
    _273.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _232).x;
    float3 _274 = sqrt(float3(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))));
    float3 _279 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _274), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _274) * 0.4980392158031463623046875) + 0.4980392158031463623046875, _81);
    float4 _280 = float4(_273.x, _279.x, _279.y, _279.z);
    float _303 = fast::clamp(fast::clamp(powr(((diffuseTex.sample(ssMaterialAnisoHigh, _232).w * PER_MATERIAL.MatDifColor.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0), 0.0, 1.0);
    _270.w = _303 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.z;
    _272.w = _303 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.y;
    _280.w = _303 * PER_MATERIAL._0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity.w;
    out.out_var_SV_Target0 = _270;
    out.out_var_SV_Target1 = _272;
    out.out_var_SV_Target2 = _280;
    return out;
}

