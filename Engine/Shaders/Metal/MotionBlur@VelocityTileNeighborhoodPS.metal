#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vMotionBlurParams;
};

struct VelocityTileNeighborhoodPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct VelocityTileNeighborhoodPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment VelocityTileNeighborhoodPS_out VelocityTileNeighborhoodPS(VelocityTileNeighborhoodPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> VTileN_VelTile [[texture(0)]], sampler VTileN_Sampler [[sampler(0)]])
{
    VelocityTileNeighborhoodPS_out out = {};
    float4 _50 = VTileN_VelTile.sample(VTileN_Sampler, in.in_var_TEXCOORD0.xy);
    float4 _60 = VTileN_VelTile.sample(VTileN_Sampler, (in.in_var_TEXCOORD0.xy + (float2(0.0, -1.0) * PER_BATCH.vMotionBlurParams.xy)));
    float3 _66 = select(_50.xyz, _60.xyz, bool3(_60.z > _50.z));
    float4 _72 = VTileN_VelTile.sample(VTileN_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-1.0, 0.0) * PER_BATCH.vMotionBlurParams.xy)));
    float3 _78 = select(_66, _72.xyz, bool3(_72.z > _66.z));
    float4 _84 = VTileN_VelTile.sample(VTileN_Sampler, (in.in_var_TEXCOORD0.xy + (float2(1.0, 0.0) * PER_BATCH.vMotionBlurParams.xy)));
    float3 _90 = select(_78, _84.xyz, bool3(_84.z > _78.z));
    float4 _96 = VTileN_VelTile.sample(VTileN_Sampler, (in.in_var_TEXCOORD0.xy + (float2(0.0, 1.0) * PER_BATCH.vMotionBlurParams.xy)));
    float3 _102 = select(_90, _96.xyz, bool3(_96.z > _90.z));
    float4 _108 = VTileN_VelTile.sample(VTileN_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-1.0) * PER_BATCH.vMotionBlurParams.xy)));
    float2 _115 = (_108.xy - float2(0.4980392158031463623046875)) * 2.0;
    float3 _124 = select(_102, _108.xyz, bool3((_108.z > _102.z) && (dot((_115 * _115) * select(float2(-1.0), float2(1.0), _115 > float2(0.0)), float2(1.0)) > 0.0)));
    float4 _130 = VTileN_VelTile.sample(VTileN_Sampler, (in.in_var_TEXCOORD0.xy + (float2(1.0, -1.0) * PER_BATCH.vMotionBlurParams.xy)));
    float2 _137 = (_130.xy - float2(0.4980392158031463623046875)) * 2.0;
    float3 _146 = select(_124, _130.xyz, bool3((_130.z > _124.z) && (dot((_137 * _137) * select(float2(-1.0), float2(1.0), _137 > float2(0.0)), float2(-1.0, 1.0)) > 0.0)));
    float4 _152 = VTileN_VelTile.sample(VTileN_Sampler, (in.in_var_TEXCOORD0.xy + (float2(-1.0, 1.0) * PER_BATCH.vMotionBlurParams.xy)));
    float2 _159 = (_152.xy - float2(0.4980392158031463623046875)) * 2.0;
    float3 _168 = select(_146, _152.xyz, bool3((_152.z > _146.z) && (dot((_159 * _159) * select(float2(-1.0), float2(1.0), _159 > float2(0.0)), float2(1.0, -1.0)) > 0.0)));
    float4 _173 = VTileN_VelTile.sample(VTileN_Sampler, (in.in_var_TEXCOORD0.xy + PER_BATCH.vMotionBlurParams.xy));
    float2 _180 = (_173.xy - float2(0.4980392158031463623046875)) * 2.0;
    out.out_var_SV_Target0 = float4(select(_168, _173.xyz, bool3((_173.z > _168.z) && (dot((_180 * _180) * select(float2(-1.0), float2(1.0), _180 > float2(0.0)), float2(-1.0)) > 0.0))), 0.0);
    return out;
}

