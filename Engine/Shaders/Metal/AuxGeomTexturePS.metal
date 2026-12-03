#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct AuxGeomTexturePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct AuxGeomTexturePS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_COLOR0 [[user(locn1)]];
};

fragment AuxGeomTexturePS_out AuxGeomTexturePS(AuxGeomTexturePS_in in [[stage_in]], texture2d<float> texAux [[texture(0)]], sampler smpAux [[sampler(0)]])
{
    AuxGeomTexturePS_out out = {};
    out.out_var_SV_Target0 = in.in_var_COLOR0 * texAux.sample(smpAux, in.in_var_TEXCOORD0);
    return out;
}

