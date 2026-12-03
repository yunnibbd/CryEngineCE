#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

constant float4 _31 = {};

struct HelperPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct HelperPS_in
{
    float3 in_var_COLOR [[user(locn0)]];
};

fragment HelperPS_out HelperPS(HelperPS_in in [[stage_in]], constant type_CBPerDraw& CBPerDraw [[buffer(0)]])
{
    HelperPS_out out = {};
    uint _36 = as_type<uint>(CBPerDraw.CD_CustomData2.y);
    float _55 = fast::clamp(float(_36 & 255u) * 0.0039215688593685626983642578125, 0.0, 1.0);
    float4 _61;
    _61.w = _55;
    float3 _64 = (float4(fast::clamp(float((_36 >> 24u) & 255u) * 0.0039215688593685626983642578125, 0.0, 1.0), fast::clamp(float((_36 >> 16u) & 255u) * 0.0039215688593685626983642578125, 0.0, 1.0), fast::clamp(float((_36 >> 8u) & 255u) * 0.0039215688593685626983642578125, 0.0, 1.0), _55).xyz * (0.20000000298023223876953125 + precise::max(0.20000000298023223876953125, dot(in.in_var_COLOR, fast::normalize(float3(1.0)))))) * 2.0;
    out.out_var_SV_Target0 = float4(_64.x, _64.y, _64.z, _61.w);
    return out;
}

