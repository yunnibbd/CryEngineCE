#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct ResolveStencilPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

fragment ResolveStencilPS_out ResolveStencilPS(texture2d<uint> StencilTex [[texture(0)]], float4 gl_FragCoord [[position]])
{
    ResolveStencilPS_out out = {};
    float2 out_var_SV_Target = {};
    out_var_SV_Target = float2(float(max(((int2(StencilTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0).xy) & int2(127)) - int2(64)), int2(0)).y) * 0.0039215688593685626983642578125, 0.0);
    out.out_var_SV_Target.xy = out_var_SV_Target;
    return out;
}

