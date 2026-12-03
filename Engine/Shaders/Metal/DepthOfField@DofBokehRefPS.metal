#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vAspectRatio;
};

struct DofBokehRefPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
};

struct DofBokehRefPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn1)]];
    float4 in_var_COLOR0 [[user(locn2)]];
};

fragment DofBokehRefPS_out DofBokehRefPS(DofBokehRefPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> texDofBkRef_Dither [[texture(0)]], sampler ssDofBkRef_Dither [[sampler(0)]])
{
    DofBokehRefPS_out out = {};
    float2 _43 = (in.in_var_TEXCOORD0.xy * 2.0) - float2(1.0);
    float _44 = dot(_43, _43);
    if ((1.0 - _44) < 0.0)
    {
        discard_fragment();
    }
    float _51 = powr(_44, in.in_var_COLOR0.w);
    float4 _61 = float4(fast::clamp(1.0 - _51, 0.0, 1.0)) + float4(fast::clamp(1.0 - abs((_51 * 2.0) - 1.0), 0.0, 1.0));
    float4 _72 = float4(in.in_var_COLOR0.xyz, 1.0) * float4(_61.xyz, dot(_61.xyz, float3(0.333000004291534423828125)));
    float4 _80 = (_72 * fast::clamp(1.0 - in.in_var_TEXCOORD0.z, 0.0, 1.0)) * PER_BATCH.vAspectRatio.z;
    float4 _83 = (_72 * PER_BATCH.vAspectRatio.z) * fast::clamp(in.in_var_TEXCOORD0.z, 0.0, 1.0);
    float4 _87 = texDofBkRef_Dither.sample(ssDofBkRef_Dither, in.in_var_TEXCOORD0.xy);
    float _88 = _87.w;
    out.out_var_SV_Target0 = _83 + (_83 * _88);
    out.out_var_SV_Target1 = _80 + (_80 * _88);
    return out;
}

