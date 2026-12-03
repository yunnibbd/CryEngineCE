#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct TileMinCoCPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TileMinCoCPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment TileMinCoCPS_out TileMinCoCPS(TileMinCoCPS_in in [[stage_in]], texture2d<float> TMCoC_SCoC [[texture(0)]], sampler TMCoC_SCoCSamp [[sampler(0)]])
{
    TileMinCoCPS_out out = {};
    float2 out_var_SV_Target0 = {};
    float2 _32 = TMCoC_SCoC.sample(TMCoC_SCoCSamp, in.in_var_TEXCOORD0.xy).xy;
    float2 _38 = TMCoC_SCoC.sample(TMCoC_SCoCSamp, in.in_var_TEXCOORD0.zw).xy;
    float2 _44 = TMCoC_SCoC.sample(TMCoC_SCoCSamp, in.in_var_TEXCOORD1.xy).xy;
    float2 _50 = TMCoC_SCoC.sample(TMCoC_SCoCSamp, in.in_var_TEXCOORD1.zw).xy;
    float2 _56 = TMCoC_SCoC.sample(TMCoC_SCoCSamp, in.in_var_TEXCOORD2.xy).xy;
    float2 _62 = TMCoC_SCoC.sample(TMCoC_SCoCSamp, in.in_var_TEXCOORD2.zw).xy;
    float2 _68 = TMCoC_SCoC.sample(TMCoC_SCoCSamp, in.in_var_TEXCOORD3.xy).xy;
    float2 _74 = TMCoC_SCoC.sample(TMCoC_SCoCSamp, in.in_var_TEXCOORD3.zw).xy;
    float2 _83 = float2(precise::max(_32, precise::max(_38, precise::max(_44, _50))).x, precise::min(_32, precise::min(_38, precise::min(_44, _50))).y);
    out_var_SV_Target0 = float2(precise::max(_83, precise::max(_56, precise::max(_62, precise::max(_68, _74)))).x, precise::min(_83, precise::min(_56, precise::min(_62, precise::min(_68, _74)))).y);
    out.out_var_SV_Target0.xy = out_var_SV_Target0;
    return out;
}

