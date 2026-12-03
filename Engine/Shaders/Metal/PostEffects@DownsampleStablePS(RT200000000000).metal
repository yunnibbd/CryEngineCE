#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PS_ScreenSize;
};

struct DownsampleStablePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DownsampleStablePS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DownsampleStablePS_out DownsampleStablePS(DownsampleStablePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> Tx2Tx_Source [[texture(0)]], sampler Tx2Tx_Sampler [[sampler(0)]])
{
    DownsampleStablePS_out out = {};
    float2 _63 = PER_BATCH.PS_ScreenSize.xy * 2.0;
    float3 _71 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(-2.0) / _63))).xyz;
    float3 _82 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(0.0, -2.0) / _63))).xyz;
    float3 _86 = _82 / float3(1.0 + dot(_82, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float3 _94 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(2.0, -2.0) / _63))).xyz;
    float3 _106 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(-2.0, 0.0) / _63))).xyz;
    float3 _110 = _106 / float3(1.0 + dot(_106, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float3 _116 = Tx2Tx_Source.sample(Tx2Tx_Sampler, in.in_var_TEXCOORD0).xyz;
    float3 _120 = _116 / float3(1.0 + dot(_116, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float3 _130 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(2.0, 0.0) / _63))).xyz;
    float3 _134 = _130 / float3(1.0 + dot(_130, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float3 _143 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(-2.0, 2.0) / _63))).xyz;
    float3 _155 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(0.0, 2.0) / _63))).xyz;
    float3 _159 = _155 / float3(1.0 + dot(_155, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float3 _168 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(2.0) / _63))).xyz;
    float3 _180 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(-1.0) / _63))).xyz;
    float3 _191 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(1.0, -1.0) / _63))).xyz;
    float3 _202 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(1.0) / _63))).xyz;
    float3 _214 = Tx2Tx_Source.sample(Tx2Tx_Sampler, (in.in_var_TEXCOORD0 + (float2(-1.0, 1.0) / _63))).xyz;
    float3 _220 = ((((_71 / float3(1.0 + dot(_71, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)))) + _86) + _110) + _120) * float3(0.25);
    float3 _221 = (((_86 + (_94 / float3(1.0 + dot(_94, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))))) + _120) + _134) * float3(0.25);
    float3 _222 = (((_120 + _134) + _159) + (_168 / float3(1.0 + dot(_168, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))))) * float3(0.25);
    float3 _223 = (((_110 + _120) + (_143 / float3(1.0 + dot(_143, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))))) + _159) * float3(0.25);
    float3 _224 = ((((_180 / float3(1.0 + dot(_180, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)))) + (_191 / float3(1.0 + dot(_191, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))))) + (_202 / float3(1.0 + dot(_202, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))))) + (_214 / float3(1.0 + dot(_214, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))))) * float3(0.25);
    float3 _251 = (((_224 / float3(1.0 - dot(_224, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)))) * 0.5) + (((((_220 / float3(1.0 - dot(_220, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)))) + (_221 / float3(1.0 - dot(_221, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))))) + (_222 / float3(1.0 - dot(_222, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))))) + (_223 / float3(1.0 - dot(_223, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))))) * 0.125)).xyz;
    float3 _257 = select(float3(0.0), _251, bool3(all((as_type<uint3>(_251) & uint3(2139095040u)) != uint3(2139095040u))));
    out.out_var_SV_Target0 = float4(_257.x, _257.y, _257.z, float4(0.0).w);
    return out;
}

