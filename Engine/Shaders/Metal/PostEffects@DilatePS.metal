#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vPixelOffset;
};

struct DilatePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DilatePS_in
{
    float3 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DilatePS_out DilatePS(DilatePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> GaussB_Source [[texture(0)]], sampler GaussB_Sampler [[sampler(0)]])
{
    DilatePS_out out = {};
    float4 _47 = GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD0.xy);
    float2 _48 = dfdx(in.in_var_TEXCOORD0.xy);
    float2 _49 = dfdy(in.in_var_TEXCOORD0.xy);
    float _50 = _47.w;
    float4 _169;
    if (_50 < 0.00390625)
    {
        float4 _62 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-1.0, 0.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_48, _49));
        bool _64 = _62.w > _50;
        float _65 = _64 ? 1.00100004673004150390625 : 0.001000000047497451305389404296875;
        float4 _67 = select(float4(0.0), _62, bool4(_64));
        float4 _73 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(1.0, 0.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_48, _49));
        float _80;
        float4 _81;
        if (_73.w > _50)
        {
            _80 = _65 + 1.0;
            _81 = _67 + _73;
        }
        else
        {
            _80 = _65;
            _81 = _67;
        }
        float4 _87 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(0.0, -1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_48, _49));
        float _94;
        float4 _95;
        if (_87.w > _50)
        {
            _94 = _80 + 1.0;
            _95 = _81 + _87;
        }
        else
        {
            _94 = _80;
            _95 = _81;
        }
        float4 _101 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(0.0, 1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_48, _49));
        float _108;
        float4 _109;
        if (_101.w > _50)
        {
            _108 = _94 + 1.0;
            _109 = _95 + _101;
        }
        else
        {
            _108 = _94;
            _109 = _95;
        }
        float4 _115 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_48, _49));
        float _122;
        float4 _123;
        if (_115.w > _50)
        {
            _122 = _108 + 1.0;
            _123 = _109 + _115;
        }
        else
        {
            _122 = _108;
            _123 = _109;
        }
        float4 _129 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-1.0, 1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_48, _49));
        float _136;
        float4 _137;
        if (_129.w > _50)
        {
            _136 = _122 + 1.0;
            _137 = _123 + _129;
        }
        else
        {
            _136 = _122;
            _137 = _123;
        }
        float4 _143 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(1.0, -1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_48, _49));
        float _150;
        float4 _151;
        if (_143.w > _50)
        {
            _150 = _136 + 1.0;
            _151 = _137 + _143;
        }
        else
        {
            _150 = _136;
            _151 = _137;
        }
        float4 _156 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.vPixelOffset.xy), gradient2d(_48, _49));
        float _163;
        float4 _164;
        if (_156.w > _50)
        {
            _163 = _150 + 1.0;
            _164 = _151 + _156;
        }
        else
        {
            _163 = _150;
            _164 = _151;
        }
        float3 _167 = _164.xyz / float3(_163);
        _169 = float4(_167.x, _167.y, _167.z, _47.w);
    }
    else
    {
        _169 = _47;
    }
    float4 _174 = _169;
    _174.w = float(_169.w > 0.0) * _169.w;
    out.out_var_SV_Target0 = _174;
    return out;
}

