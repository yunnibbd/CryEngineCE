#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vDofParamsFocus1;
    float4 PS_ScreenSize;
    float4 g_Taps[49];
};

struct DofPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct DofPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DofPS_out DofPS(DofPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> DOF_CoCM [[texture(0)]], texture2d<float> DOF_HDRDoF0 [[texture(1)]], texture2d<float> DOF_HDRDoF1 [[texture(2)]], sampler DOF_LCSamp [[sampler(0)]], sampler DOF_PCSamp [[sampler(1)]])
{
    DofPS_out out = {};
    float2 out_var_SV_Target2 = {};
    int _53 = int(PER_BATCH.vDofParamsFocus1.z);
    float2 _66 = (PER_BATCH.PS_ScreenSize.zw * 2.0) * (precise::max(PER_BATCH.PS_ScreenSize.x * 0.0005208333604969084262847900390625, PER_BATCH.PS_ScreenSize.y * 0.000925925909541547298431396484375) * 4.0);
    float2 _70 = ((in.in_var_TEXCOORD0.xy * 2.0) - float2(1.0)) * 0.20000000298023223876953125;
    float2 _76 = float4(in.in_var_TEXCOORD0.xy, 0.0, 0.0).xy;
    float4 _82 = DOF_HDRDoF1.sample(DOF_LCSamp, _76, level(0.0));
    float _83 = _82.w;
    float4 _87 = DOF_CoCM.sample(DOF_PCSamp, _76, level(0.0));
    float _88 = _87.x;
    float4 _127;
    float _128;
    if (_88 > 0.0)
    {
        float4 _93;
        float _96;
        _93 = float4(0.0);
        _96 = 0.0;
        for (int _98 = 0; _98 < _53; )
        {
            float4 _119 = DOF_HDRDoF0.sample(DOF_LCSamp, float4(in.in_var_TEXCOORD0.xy + ((_66 * (_88 * (1.0 - abs(dot(_70, PER_BATCH.g_Taps[_98].xy))))) * PER_BATCH.g_Taps[_98].xy), 0.0, 0.0).xy, level(0.0));
            float _120 = _119.w;
            float _121 = _88 * 1.0750000476837158203125;
            float _125 = (_120 >= _121) ? 1.0 : fast::clamp(_121 - _120, 0.0, 1.0);
            _93 += (_119 * _125);
            _96 += _125;
            _98++;
            continue;
        }
        _127 = _93;
        _128 = _96;
    }
    else
    {
        _127 = float4(0.0);
        _128 = 0.0;
    }
    float4 _130;
    float _133;
    _130 = float4(0.0);
    _133 = 0.0;
    for (int _135 = 0; _135 < _53; )
    {
        float4 _156 = DOF_HDRDoF1.sample(DOF_LCSamp, float4(in.in_var_TEXCOORD0.xy + ((_66 * (_83 * (1.0 - abs(dot(_70, PER_BATCH.g_Taps[_135].xy))))) * PER_BATCH.g_Taps[_135].xy), 0.0, 0.0).xy, level(0.0));
        float _157 = _156.w;
        float _160 = (_157 >= _83) ? 1.0 : fast::clamp(_157, 0.0, 1.0);
        _130 += (_156 * _160);
        _133 += _160;
        _135++;
        continue;
    }
    float4 _166 = select(DOF_HDRDoF0.sample(DOF_LCSamp, _76, level(0.0)), _127 * (1.0 / _128), bool4(_128 != 0.0));
    float4 _171 = select(_82, _130 * (1.0 / _133), bool4(_133 != 0.0));
    float _172 = _166.w;
    float4 _173 = _166;
    _173.w = _172;
    float _174 = _171.w;
    float4 _175 = _171;
    _175.w = _174;
    out.out_var_SV_Target0 = _173;
    out.out_var_SV_Target1 = _175;
    out_var_SV_Target2 = float2(_172, _174);
    out.out_var_SV_Target2.xy = out_var_SV_Target2;
    return out;
}

