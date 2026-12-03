#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vDofParamsFocus1;
    float4 vDofParamsFocus0;
    float4 PS_NearFarClipDist;
    float4 PS_ScreenSize;
};

struct CompositeDofPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct CompositeDofPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment CompositeDofPS_out CompositeDofPS(CompositeDofPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> CDOF_HDRDoF1 [[texture(0)]], texture2d<float> CDOF_HDRDoF0 [[texture(1)]], texture2d<float> CDOF_STarg [[texture(2)]], texture2d<float> CDOF_Depth [[texture(3)]], sampler CDOF_PCSamp [[sampler(0)]], sampler CDOF_LCSamp [[sampler(1)]])
{
    CompositeDofPS_out out = {};
    float2 _64 = PER_BATCH.PS_ScreenSize.xy * 0.5;
    float2 _66 = (in.in_var_TEXCOORD0.xy * _64) + float2(0.5);
    float2 _67 = floor(_66);
    float2 _68 = fract(_66);
    float _69 = _68.x;
    float _75 = _69 * _69;
    float _79 = (_75 * ((3.0 * _69) - 6.0)) + 4.0;
    float _81 = 0.16666667163372039794921875 * (((_69 * ((_69 * (3.0 - _69)) - 3.0)) + 1.0) + _79);
    float _88 = _75 * _69;
    float _90 = 0.16666667163372039794921875 * (((_69 * ((_69 * (((-3.0) * _69) + 3.0)) + 3.0)) + 1.0) + _88);
    float _97 = _68.y;
    float _98 = _97 * _97;
    float _102 = (_98 * ((3.0 * _97) - 6.0)) + 4.0;
    float _110 = 0.16666667163372039794921875 * (((_97 * ((_97 * (3.0 - _97)) - 3.0)) + 1.0) + _102);
    float _113 = _98 * _97;
    float _122 = 0.16666667163372039794921875 * (((_97 * ((_97 * (((-3.0) * _97) + 3.0)) + 3.0)) + 1.0) + _113);
    float _125 = _67.x;
    float _126 = _125 + ((-1.0) + ((0.16666667163372039794921875 * _79) / _81));
    float _127 = _67.y;
    float _128 = _127 + ((-1.0) + ((0.16666667163372039794921875 * _102) / _110));
    float2 _131 = (float2(_126, _128) - float2(0.5)) / _64;
    float _132 = _125 + (1.0 + ((0.16666667163372039794921875 * _88) / _90));
    float2 _135 = (float2(_132, _128) - float2(0.5)) / _64;
    float _136 = _127 + (1.0 + ((0.16666667163372039794921875 * _113) / _122));
    float2 _139 = (float2(_126, _136) - float2(0.5)) / _64;
    float2 _142 = (float2(_132, _136) - float2(0.5)) / _64;
    float4 _159 = (((CDOF_HDRDoF0.sample(CDOF_LCSamp, _131) * _81) + (CDOF_HDRDoF0.sample(CDOF_LCSamp, _135) * _90)) * _110) + (((CDOF_HDRDoF0.sample(CDOF_LCSamp, _139) * _81) + (CDOF_HDRDoF0.sample(CDOF_LCSamp, _142) * _90)) * _122);
    float4 _178 = (((CDOF_HDRDoF1.sample(CDOF_LCSamp, _131) * _81) + (CDOF_HDRDoF1.sample(CDOF_LCSamp, _135) * _90)) * _110) + (((CDOF_HDRDoF1.sample(CDOF_LCSamp, _139) * _81) + (CDOF_HDRDoF1.sample(CDOF_LCSamp, _142) * _90)) * _122);
    float4 _195 = fast::clamp((float4(CDOF_Depth.sample(CDOF_PCSamp, in.in_var_TEXCOORD0.xy).x * PER_BATCH.PS_NearFarClipDist.y) * PER_BATCH.vDofParamsFocus0.x) + float4(PER_BATCH.vDofParamsFocus0.y), float4(0.0), float4(1.0));
    float _202 = _178.w;
    float3 _207 = _178.xyz / float3((_202 > 0.0) ? _202 : 1.0);
    float4 _208 = float4(_207.x, _207.y, _207.z, _178.w);
    float _210 = fast::clamp(fast::clamp(precise::max((_195 * _195) * PER_BATCH.vDofParamsFocus1.w, float4(9.9999997473787516355514526367188e-06)), float4(-4.0), float4(4.0)).x, 0.0, 1.0);
    _208.w = _210;
    float _213 = _159.w;
    float3 _217 = _159.xyz / float3((_213 > 0.0) ? _213 : 1.0);
    float4 _218 = float4(_217.x, _217.y, _217.z, _159.w);
    float _219 = fast::clamp(_213, 0.0, 1.0);
    _218.w = _219;
    out.out_var_SV_Target0 = mix(mix(CDOF_STarg.sample(CDOF_PCSamp, in.in_var_TEXCOORD0.xy), _208, float4(_210)), _218, float4(_219));
    return out;
}

