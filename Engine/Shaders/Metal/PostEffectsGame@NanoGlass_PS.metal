#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psParams[16];
    float4 PS_ScreenSize;
};

constant float4 _56 = {};

struct NanoGlass_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct NanoGlass_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float2 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment NanoGlass_PS_out NanoGlass_PS(NanoGlass_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> ng_hexOutlineTex [[texture(0)]], texture2d<float> ng_hudMaskTex [[texture(1)]], texture2d<float> ng_noiseTex [[texture(2)]], sampler ng_noiseSS [[sampler(0)]], sampler ng_hexOutlineSS [[sampler(1)]], sampler ng_hudMaskSS [[sampler(2)]])
{
    NanoGlass_PS_out out = {};
    float2 _65 = in.in_var_TEXCOORD1 - float2(0.5);
    float2 _71 = abs(_65) * 2.0;
    float2 _76 = (_71 * _71) * PER_BATCH.psParams[4].zw;
    float _79 = _76.x + _76.y;
    float4 _98 = ng_hexOutlineTex.sample(ng_hexOutlineSS, float4((_65 * PER_BATCH.psParams[0].x) * 1.0, 0.0, 0.0).xy, level(0.0));
    float _103 = mix(_98.z, _98.y, PER_BATCH.psParams[4].y);
    float2 _104 = in.in_var_TEXCOORD1 * 0.800000011920928955078125;
    float _129 = (precise::max(((ng_noiseTex.sample(ng_noiseSS, (_104 + float2(-PER_BATCH.psParams[2].x, 0.0))).x + ng_noiseTex.sample(ng_noiseSS, (_104 + float2(PER_BATCH.psParams[2].x, 0.0))).x) * 0.5) - PER_BATCH.psParams[1].y, 0.0) * 18.75) * _103;
    float _130 = _129 * PER_BATCH.psParams[4].y;
    float _164 = ((abs((fract((in.in_var_TEXCOORD1.y * PER_BATCH.PS_ScreenSize.y) * 0.300000011920928955078125) * 2.0) - 1.0) * 0.5) + 0.5) + (PER_BATCH.psParams[5].w * 0.25);
    float _166 = ((mix(_129, ((_129 * 0.5) + ((((_130 * _130) * _130) * _130) * 0.4000000059604644775390625)) * 0.5, PER_BATCH.psParams[4].y - PER_BATCH.psParams[6].x) * (1.0 + (PER_BATCH.psParams[5].w * 0.100000001490116119384765625))) * PER_BATCH.psParams[3].z) * mix(_164, 1.0, PER_BATCH.psParams[4].y);
    float3 _179 = PER_BATCH.psParams[5].xyz * _166;
    float4 _180 = float4(_179.x, _179.y, _179.z, _56.w);
    _180.w = ((((((1.0 - (_103 * (PER_BATCH.psParams[1].w * PER_BATCH.psParams[1].w))) * _164) * (2.0 - PER_BATCH.psParams[1].w)) + _166) * (1.0 - ng_hudMaskTex.sample(ng_hudMaskSS, (in.in_var_TEXCOORD0.xy / float2(in.in_var_TEXCOORD0.w))).w)) * PER_BATCH.psParams[4].x) * fast::clamp(precise::max(powr(_79 + ((1.0 - _79) * (1.0 - PER_BATCH.psParams[3].w)), 4.0) - 0.100000001490116119384765625, 0.0) * 1.11000001430511474609375, 0.0, 1.0);
    out.out_var_SV_Target0 = _180;
    return out;
}

