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
    int _52 = int(PER_BATCH.vDofParamsFocus1.z);
    float2 _69 = ((in.in_var_TEXCOORD0.xy * 2.0) - float2(1.0)) * 0.20000000298023223876953125;
    float2 _70 = ((PER_BATCH.PS_ScreenSize.zw * 2.0) * (precise::max(PER_BATCH.PS_ScreenSize.x * 0.0005208333604969084262847900390625, PER_BATCH.PS_ScreenSize.y * 0.000925925909541547298431396484375) * 4.0)) * 0.1500000059604644775390625;
    float2 _76 = float4(in.in_var_TEXCOORD0.xy, 0.0, 0.0).xy;
    float4 _78 = DOF_HDRDoF1.sample(DOF_LCSamp, _76, level(0.0));
    float _79 = _78.w;
    float4 _84 = DOF_CoCM.sample(DOF_PCSamp, _76, level(0.0));
    float _85 = _84.x;
    float4 _115;
    if (_85 > 0.0)
    {
        float4 _90;
        _90 = float4(0.0);
        for (int _93 = 0; _93 < _52; )
        {
            _90 = precise::max(_90, DOF_HDRDoF0.sample(DOF_LCSamp, float4(in.in_var_TEXCOORD0.xy + ((_70 * (_85 * (1.0 - abs(dot(_69, PER_BATCH.g_Taps[_93].xy))))) * PER_BATCH.g_Taps[_93].xy), 0.0, 0.0).xy, level(0.0)));
            _93++;
            continue;
        }
        _115 = _90;
    }
    else
    {
        _115 = float4(0.0);
    }
    float4 _117;
    _117 = float4(0.0, 0.0, 0.0, _79);
    for (int _120 = 0; _120 < _52; )
    {
        float4 _141 = DOF_HDRDoF1.sample(DOF_LCSamp, float4(in.in_var_TEXCOORD0.xy + ((_70 * (_79 * (1.0 - abs(dot(_69, PER_BATCH.g_Taps[_120].xy))))) * PER_BATCH.g_Taps[_120].xy), 0.0, 0.0).xy, level(0.0));
        float _142 = _141.w;
        _117 = precise::max(_117, _141 * ((_142 >= _79) ? 1.0 : fast::clamp(_142, 0.0, 1.0)));
        _120++;
        continue;
    }
    float4 _148 = _115;
    _148.w = _115.w;
    float4 _150 = _117;
    _150.w = _117.w;
    out.out_var_SV_Target0 = _148;
    out.out_var_SV_Target1 = _150;
    out_var_SV_Target2 = float2(_115.w, _117.w);
    out.out_var_SV_Target2.xy = out_var_SV_Target2;
    return out;
}

