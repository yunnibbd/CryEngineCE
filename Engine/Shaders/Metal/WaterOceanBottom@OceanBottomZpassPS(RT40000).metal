#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct OceanBottomZpassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

fragment OceanBottomZpassPS_out OceanBottomZpassPS(texture2d<float> normalsFittingTex [[texture(0)]], sampler ssPointClamp [[sampler(0)]])
{
    OceanBottomZpassPS_out out = {};
    float3 _35 = fast::normalize(float3(0.0, 0.0, 1.0)).xyz;
    float3 _36 = abs(_35);
    float _37 = _36.z;
    float _39 = _36.y;
    float _41 = precise::max(_37, precise::max(_36.x, _39));
    float2 _50 = select(_36.xy, select(_36.xz, _36.yz, bool2(_39 < _41)), bool2(_37 < _41));
    float2 _56 = select(_50, _50.yx, bool2(_50.x < _50.y));
    float _57 = _56.x;
    float3 _73 = (((_35 / float3(_41)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_57, _56.y / _57, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _74 = float4(_73.x, _73.y, _73.z, float4(0.5, 0.5, 1.0, 0.0).w);
    _74.w = 0.0;
    out.out_var_SV_Target0 = _74;
    out.out_var_SV_Target1 = float4(0.0);
    out.out_var_SV_Target2 = float4(0.0, 0.0, 0.4980392158031463623046875, 0.4980392158031463623046875);
    return out;
}

