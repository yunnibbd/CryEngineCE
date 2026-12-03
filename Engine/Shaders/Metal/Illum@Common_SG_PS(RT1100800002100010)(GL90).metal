#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
};

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    char _m1_pad[112];
    float4 CM_DetailTilingAndAlphaRef;
    char _m2_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float _0EmittanceMapGamma_1_2_3;
    char _m4_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m5_pad[32];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
};

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

constant spvUnsafeArray<float, 8> _88 = spvUnsafeArray<float, 8>({ 0.0, 0.5, 0.25, 0.75, 0.0625, 0.5625, 0.3125, 0.8125 });
constant spvUnsafeArray<float, 8> _89 = spvUnsafeArray<float, 8>({ 0.375, 0.875, 0.125, 0.625, 0.4375, 0.9375, 0.1875, 0.6875 });
constant spvUnsafeArray<float, 8> _90 = spvUnsafeArray<float, 8>({ 0.09375, 0.59375, 0.34375, 0.84375, 0.03125, 0.53125, 0.28125, 0.78125 });
constant spvUnsafeArray<float, 8> _91 = spvUnsafeArray<float, 8>({ 0.46875, 0.96875, 0.21875, 0.71875, 0.40625, 0.90625, 0.15625, 0.65625 });
constant spvUnsafeArray<spvUnsafeArray<float, 8>, 4> _92 = spvUnsafeArray<spvUnsafeArray<float, 8>, 4>({ spvUnsafeArray<float, 8>({ 0.0, 0.5, 0.25, 0.75, 0.0625, 0.5625, 0.3125, 0.8125 }), spvUnsafeArray<float, 8>({ 0.375, 0.875, 0.125, 0.625, 0.4375, 0.9375, 0.1875, 0.6875 }), spvUnsafeArray<float, 8>({ 0.09375, 0.59375, 0.34375, 0.84375, 0.03125, 0.53125, 0.28125, 0.78125 }), spvUnsafeArray<float, 8>({ 0.46875, 0.96875, 0.21875, 0.71875, 0.40625, 0.90625, 0.15625, 0.65625 }) });

struct Common_SG_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float gl_FragDepth [[depth(any)]];
};

struct Common_SG_PS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float in_var_TEXCOORD1 [[user(locn1)]];
    float3 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment Common_SG_PS_out Common_SG_PS(Common_SG_PS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> diffuseTex [[texture(0)]], sampler ssMaterialAnisoHigh [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    Common_SG_PS_out out = {};
    float3 _108 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0).xyz * PER_MATERIAL.MatDifColor.xyz;
    float4 _109 = float4(_108.x, _108.y, _108.z, float4(0.0).w);
    _109.w = 1.0;
    float3 _113 = (fast::normalize(in.in_var_TEXCOORD2) * 0.5) + float3(0.5);
    float4 _114 = float4(_113.x, _113.y, _113.z, float4(0.0).w);
    _114.w = 1.0;
    int2 _119 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_92[_119.y & 3][_119.x & 7] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = _109;
    out.out_var_SV_Target1 = _114;
    out.gl_FragDepth = in.in_var_TEXCOORD1;
    return out;
}

