#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct renderOccPlanePS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct renderOccPlanePS_in
{
    float3 in_var_TEXCOORD0 [[user(locn1)]];
};

fragment renderOccPlanePS_out renderOccPlanePS(renderOccPlanePS_in in [[stage_in]], texture2d<float> depthTex [[texture(0)]], sampler ssDepth [[sampler(0)]])
{
    renderOccPlanePS_out out = {};
    float out_var_SV_Target = {};
    out_var_SV_Target = float(int(sign(depthTex.sample(ssDepth, in.in_var_TEXCOORD0.xy).x - in.in_var_TEXCOORD0.z)));
    out.out_var_SV_Target.x = out_var_SV_Target;
    return out;
}

