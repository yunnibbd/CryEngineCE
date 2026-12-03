#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct CopyDeviceDepthToColorPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment CopyDeviceDepthToColorPS_out CopyDeviceDepthToColorPS(texture2d<float> LinearizeDepth_DepthTex [[texture(0)]], float4 gl_FragCoord [[position]])
{
    CopyDeviceDepthToColorPS_out out = {};
    float out_var_SV_Target0 = {};
    out_var_SV_Target0 = LinearizeDepth_DepthTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0).x;
    out.out_var_SV_Target0.x = out_var_SV_Target0;
    return out;
}

