#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct Common_SG_PS_out
{
    float gl_FragDepth [[depth(any)]];
};

struct Common_SG_PS_in
{
    float in_var_TEXCOORD0 [[user(locn0)]];
};

fragment Common_SG_PS_out Common_SG_PS(Common_SG_PS_in in [[stage_in]])
{
    Common_SG_PS_out out = {};
    out.gl_FragDepth = in.in_var_TEXCOORD0;
    return out;
}

