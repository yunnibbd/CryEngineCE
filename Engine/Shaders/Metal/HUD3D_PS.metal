#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 HudParams;
    float4 HudOverrideColorMult;
    float4 PS_ScreenSize;
    float4 HudEffectParams[5];
};

struct HUD3D_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct HUD3D_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment HUD3D_PS_out HUD3D_PS(HUD3D_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> HUD3D_Tex [[texture(0)]], texture2d<float> HUD3D_BBuf [[texture(1)]], sampler HUD3D_SSTex [[sampler(0)]])
{
    HUD3D_PS_out out = {};
    float4 _65 = HUD3D_BBuf.sample(HUD3D_SSTex, ((in.in_var_TEXCOORD1.xy / float2(in.in_var_TEXCOORD1.w)) + (PER_BATCH.PS_ScreenSize.zw * 4.0)));
    float4 _70 = _65 * fast::clamp(1.0 - (8.0 * _65.w), 0.0, 1.0);
    float4 _87 = mix(HUD3D_Tex.sample(HUD3D_SSTex, float2(in.in_var_TEXCOORD0.xy)) * (1.0 + PER_BATCH.HudEffectParams[0].y), _70, float4(fast::clamp(precise::max(0.449999988079071044921875, PER_BATCH.HudEffectParams[0].x), 0.0, 1.0)));
    float3 _107 = (_87.xyz * ((fract(((in.in_var_TEXCOORD1.y / in.in_var_TEXCOORD1.w) * PER_BATCH.PS_ScreenSize.y) * 0.5) > 0.5) ? 1.099999904632568359375 : 0.89999997615814208984375)).xyz + float3(((_70 * PER_BATCH.HudEffectParams[0].y) * 2.0).xyz);
    float4 _111 = float4(_107.x, _107.y, _107.z, _87.w) * PER_BATCH.HudParams;
    _111.w = _111.w + dot(_70.xyz, float3(PER_BATCH.HudEffectParams[0].w));
    float4 _121 = _111 * PER_BATCH.HudOverrideColorMult.w;
    float3 _125 = _121.xyz * PER_BATCH.HudOverrideColorMult.xyz;
    out.out_var_SV_Target0 = float4(_125.x, _125.y, _125.z, _121.w);
    return out;
}

