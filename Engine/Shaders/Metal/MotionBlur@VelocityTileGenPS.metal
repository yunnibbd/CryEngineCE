#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vMotionBlurParams;
};

struct VelocityTileGenPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct VelocityTileGenPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment VelocityTileGenPS_out VelocityTileGenPS(VelocityTileGenPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> MB_Tex0 [[texture(0)]])
{
    VelocityTileGenPS_out out = {};
    float2 _39 = in.in_var_TEXCOORD0.xy * PER_BATCH.vMotionBlurParams.xy;
    float2 _44 = select(float2(0.0, 1.0), float2(1.0, 0.0), bool2(PER_BATCH.vMotionBlurParams.w == 0.0));
    float3 _58;
    _58 = float3(MB_Tex0.read(uint2(int3(int(_39.x), int(_39.y), 0).xy), 0).xyz);
    for (float _61 = 0.0; _61 < PER_BATCH.vMotionBlurParams.z; )
    {
        float2 _68 = _39 + (_44 * _61);
        float4 _76 = MB_Tex0.read(uint2(int3(int(_68.x), int(_68.y), 0).xy), 0);
        _58 = select(_58, float3(_76.xyz), bool3(_76.z > _58.z));
        _61 += 1.0;
        continue;
    }
    out.out_var_SV_Target0 = float4(_58, 0.0);
    return out;
}

