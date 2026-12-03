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
    float4 _61 = GaussB_Source.sample(GaussB_Sampler, in.in_var_TEXCOORD0.xy);
    float2 _62 = dfdx(in.in_var_TEXCOORD0.xy);
    float2 _63 = dfdy(in.in_var_TEXCOORD0.xy);
    float _64 = _61.w;
    float4 _351;
    if (_64 < 0.00390625)
    {
        float4 _76 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-1.0, 0.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        bool _78 = _76.w > _64;
        float _79 = _78 ? 1.00100004673004150390625 : 0.001000000047497451305389404296875;
        float4 _81 = select(float4(0.0), _76, bool4(_78));
        float4 _87 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(1.0, 0.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _94;
        float4 _95;
        if (_87.w > _64)
        {
            _94 = _79 + 1.0;
            _95 = _81 + _87;
        }
        else
        {
            _94 = _79;
            _95 = _81;
        }
        float4 _101 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(0.0, -1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _108;
        float4 _109;
        if (_101.w > _64)
        {
            _108 = _94 + 1.0;
            _109 = _95 + _101;
        }
        else
        {
            _108 = _94;
            _109 = _95;
        }
        float4 _115 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(0.0, 1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _122;
        float4 _123;
        if (_115.w > _64)
        {
            _122 = _108 + 1.0;
            _123 = _109 + _115;
        }
        else
        {
            _122 = _108;
            _123 = _109;
        }
        float4 _129 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _136;
        float4 _137;
        if (_129.w > _64)
        {
            _136 = _122 + 1.0;
            _137 = _123 + _129;
        }
        else
        {
            _136 = _122;
            _137 = _123;
        }
        float4 _143 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-1.0, 1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _150;
        float4 _151;
        if (_143.w > _64)
        {
            _150 = _136 + 1.0;
            _151 = _137 + _143;
        }
        else
        {
            _150 = _136;
            _151 = _137;
        }
        float4 _157 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(1.0, -1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _164;
        float4 _165;
        if (_157.w > _64)
        {
            _164 = _150 + 1.0;
            _165 = _151 + _157;
        }
        else
        {
            _164 = _150;
            _165 = _151;
        }
        float4 _170 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.vPixelOffset.xy), gradient2d(_62, _63));
        float _177;
        float4 _178;
        if (_170.w > _64)
        {
            _177 = _164 + 1.0;
            _178 = _165 + _170;
        }
        else
        {
            _177 = _164;
            _178 = _165;
        }
        float4 _184 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-2.0, 0.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _191;
        float4 _192;
        if (_184.w > _64)
        {
            _191 = _177 + 1.0;
            _192 = _178 + _184;
        }
        else
        {
            _191 = _177;
            _192 = _178;
        }
        float4 _198 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(2.0, 0.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _205;
        float4 _206;
        if (_198.w > _64)
        {
            _205 = _191 + 1.0;
            _206 = _192 + _198;
        }
        else
        {
            _205 = _191;
            _206 = _192;
        }
        float4 _212 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(0.0, -2.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _219;
        float4 _220;
        if (_212.w > _64)
        {
            _219 = _205 + 1.0;
            _220 = _206 + _212;
        }
        else
        {
            _219 = _205;
            _220 = _206;
        }
        float4 _226 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(0.0, 2.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _233;
        float4 _234;
        if (_226.w > _64)
        {
            _233 = _219 + 1.0;
            _234 = _220 + _226;
        }
        else
        {
            _233 = _219;
            _234 = _220;
        }
        float4 _240 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-2.0, 1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _247;
        float4 _248;
        if (_240.w > _64)
        {
            _247 = _233 + 1.0;
            _248 = _234 + _240;
        }
        else
        {
            _247 = _233;
            _248 = _234;
        }
        float4 _254 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(2.0, 1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _261;
        float4 _262;
        if (_254.w > _64)
        {
            _261 = _247 + 1.0;
            _262 = _248 + _254;
        }
        else
        {
            _261 = _247;
            _262 = _248;
        }
        float4 _268 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(1.0, -2.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _275;
        float4 _276;
        if (_268.w > _64)
        {
            _275 = _261 + 1.0;
            _276 = _262 + _268;
        }
        else
        {
            _275 = _261;
            _276 = _262;
        }
        float4 _282 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(1.0, 2.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _289;
        float4 _290;
        if (_282.w > _64)
        {
            _289 = _275 + 1.0;
            _290 = _276 + _282;
        }
        else
        {
            _289 = _275;
            _290 = _276;
        }
        float4 _296 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-2.0, -1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _303;
        float4 _304;
        if (_296.w > _64)
        {
            _303 = _289 + 1.0;
            _304 = _290 + _296;
        }
        else
        {
            _303 = _289;
            _304 = _290;
        }
        float4 _310 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(2.0, -1.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _317;
        float4 _318;
        if (_310.w > _64)
        {
            _317 = _303 + 1.0;
            _318 = _304 + _310;
        }
        else
        {
            _317 = _303;
            _318 = _304;
        }
        float4 _324 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-1.0, -2.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _331;
        float4 _332;
        if (_324.w > _64)
        {
            _331 = _317 + 1.0;
            _332 = _318 + _324;
        }
        else
        {
            _331 = _317;
            _332 = _318;
        }
        float4 _338 = GaussB_Source.sample(GaussB_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-1.0, 2.0) * PER_BATCH.vPixelOffset.xy)), gradient2d(_62, _63));
        float _345;
        float4 _346;
        if (_338.w > _64)
        {
            _345 = _331 + 1.0;
            _346 = _332 + _338;
        }
        else
        {
            _345 = _331;
            _346 = _332;
        }
        float3 _349 = _346.xyz / float3(_345);
        _351 = float4(_349.x, _349.y, _349.z, _61.w);
    }
    else
    {
        _351 = _61;
    }
    float4 _356 = _351;
    _356.w = float(_351.w > 0.0) * _351.w;
    out.out_var_SV_Target0 = _356;
    return out;
}

