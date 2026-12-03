#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct ResolveStencilVolFogPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

fragment ResolveStencilVolFogPS_out ResolveStencilVolFogPS(texture2d<uint> StencilTex [[texture(0)]], float4 gl_FragCoord [[position]])
{
    ResolveStencilVolFogPS_out out = {};
    float out_var_SV_Target = {};
    out_var_SV_Target = float((int2(StencilTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0).xy) & int2(127)).y) * 0.0039215688593685626983642578125;
    out.out_var_SV_Target.x = out_var_SV_Target;
    return out;
}

