#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct WaterCausticsInfoDilatePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct WaterCausticsInfoDilatePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment WaterCausticsInfoDilatePS_out WaterCausticsInfoDilatePS(WaterCausticsInfoDilatePS_in in [[stage_in]], texture2d<float> waterCausticsDilationSrcTex [[texture(0)]], sampler waterCausticsDilationSState [[sampler(0)]])
{
    WaterCausticsInfoDilatePS_out out = {};
    float4 _39 = waterCausticsDilationSrcTex.sample(waterCausticsDilationSState, in.in_var_TEXCOORD0.xy, level(0.0));
    float4 _44 = waterCausticsDilationSrcTex.sample(waterCausticsDilationSState, (float2(-0.015625, 0.0) + in.in_var_TEXCOORD0.xy), level(0.0));
    float4 _52 = select(_39, select(_44, _39, bool4(_39.x > 0.001000000047497451305389404296875)), bool4(_44.x > 0.001000000047497451305389404296875));
    float _53 = _52.x;
    float3 _56 = float3(_53, _52.yz);
    float4 _57 = float4(_56.x, _56.y, _56.z, _39.w);
    float4 _62 = waterCausticsDilationSrcTex.sample(waterCausticsDilationSState, (float2(0.015625, 0.0) + in.in_var_TEXCOORD0.xy), level(0.0));
    float4 _69 = select(_57, select(_62, _57, bool4(_53 > 0.001000000047497451305389404296875)), bool4(_62.x > 0.001000000047497451305389404296875));
    float _70 = _69.x;
    float3 _73 = float3(_70, _69.yz);
    float4 _74 = float4(_73.x, _73.y, _73.z, _39.w);
    float4 _79 = waterCausticsDilationSrcTex.sample(waterCausticsDilationSState, (float2(-0.015625) + in.in_var_TEXCOORD0.xy), level(0.0));
    float4 _86 = select(_74, select(_79, _74, bool4(_70 > 0.001000000047497451305389404296875)), bool4(_79.x > 0.001000000047497451305389404296875));
    float _87 = _86.x;
    float3 _90 = float3(_87, _86.yz);
    float4 _91 = float4(_90.x, _90.y, _90.z, _39.w);
    float4 _96 = waterCausticsDilationSrcTex.sample(waterCausticsDilationSState, (float2(0.015625) + in.in_var_TEXCOORD0.xy), level(0.0));
    float4 _103 = select(_91, select(_96, _91, bool4(_87 > 0.001000000047497451305389404296875)), bool4(_96.x > 0.001000000047497451305389404296875));
    float _104 = _103.x;
    float3 _107 = float3(_104, _103.yz);
    float4 _108 = float4(_107.x, _107.y, _107.z, _39.w);
    float4 _113 = waterCausticsDilationSrcTex.sample(waterCausticsDilationSState, (float2(0.0, -0.015625) + in.in_var_TEXCOORD0.xy), level(0.0));
    float4 _120 = select(_108, select(_113, _108, bool4(_104 > 0.001000000047497451305389404296875)), bool4(_113.x > 0.001000000047497451305389404296875));
    float _121 = _120.x;
    float3 _124 = float3(_121, _120.yz);
    float4 _125 = float4(_124.x, _124.y, _124.z, _39.w);
    float4 _130 = waterCausticsDilationSrcTex.sample(waterCausticsDilationSState, (float2(0.0, 0.015625) + in.in_var_TEXCOORD0.xy), level(0.0));
    float4 _137 = select(_125, select(_130, _125, bool4(_121 > 0.001000000047497451305389404296875)), bool4(_130.x > 0.001000000047497451305389404296875));
    float _138 = _137.x;
    float3 _141 = float3(_138, _137.yz);
    float4 _142 = float4(_141.x, _141.y, _141.z, _39.w);
    float4 _147 = waterCausticsDilationSrcTex.sample(waterCausticsDilationSState, (float2(0.015625, -0.015625) + in.in_var_TEXCOORD0.xy), level(0.0));
    float4 _154 = select(_142, select(_147, _142, bool4(_138 > 0.001000000047497451305389404296875)), bool4(_147.x > 0.001000000047497451305389404296875));
    float _155 = _154.x;
    float3 _158 = float3(_155, _154.yz);
    float4 _159 = float4(_158.x, _158.y, _158.z, _39.w);
    float4 _164 = waterCausticsDilationSrcTex.sample(waterCausticsDilationSState, (float2(-0.015625, 0.015625) + in.in_var_TEXCOORD0.xy), level(0.0));
    float3 _175 = float3(select(_159, select(_164, _159, bool4(_155 > 0.001000000047497451305389404296875)), bool4(_164.x > 0.001000000047497451305389404296875)).xyz);
    out.out_var_SV_Target0 = float4(_175.x, _175.y, _175.z, _39.w);
    return out;
}

