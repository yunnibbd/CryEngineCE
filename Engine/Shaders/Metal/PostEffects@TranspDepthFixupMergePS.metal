#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct TranspDepthFixupMergePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment TranspDepthFixupMergePS_out TranspDepthFixupMergePS(texture2d<float> TZFixMrg_Source [[texture(0)]], float4 gl_FragCoord [[position]])
{
    TranspDepthFixupMergePS_out out = {};
    float4 _30 = TZFixMrg_Source.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0);
    float _31 = _30.w;
    if (_31 >= 0.0)
    {
        discard_fragment();
    }
    float4 _36 = float4(0.0);
    _36.x = abs(_31);
    out.out_var_SV_Target0 = _36;
    return out;
}

