#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 SampleLumOffsets1;
    float4 SampleLumOffsets0;
};

struct HDRSampleLumInitialPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct HDRSampleLumInitialPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment HDRSampleLumInitialPS_out HDRSampleLumInitialPS(HDRSampleLumInitialPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> HDRLum_Norm [[texture(0)]], texture2d<float> HDRLum_Spec [[texture(1)]], texture2d<float> HDRLum_Targ [[texture(2)]], texture2d<float> HDRLum_Diff [[texture(3)]], sampler HDRLum_LClampSampler [[sampler(0)]])
{
    HDRSampleLumInitialPS_out out = {};
    float2 out_var_SV_Target = {};
    float2 _66 = in.in_var_TEXCOORD0.xy + PER_BATCH.SampleLumOffsets0.xy;
    float4 _74 = HDRLum_Diff.sample(HDRLum_LClampSampler, _66);
    float4 _78 = HDRLum_Spec.sample(HDRLum_LClampSampler, _66);
    float3 _83 = _74.xyz;
    float3 _93 = float3(_78.y, (_78.z * 2.007874011993408203125) - 1.0, (_78.w * 2.007874011993408203125) - 1.0);
    float3 _98;
    if (!(int(floor(HDRLum_Norm.sample(HDRLum_LClampSampler, _66).w * 3.99609375)) == 0))
    {
        _98 = float3(_93.x, float2(0.0).x, float2(0.0).y);
    }
    else
    {
        _98 = _93;
    }
    float3 _107 = float3(_98.x + (1.401999950408935546875 * _98.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _98), _98.x + (1.77199995517730712890625 * _98.y));
    float _109 = dot(_83 * _83, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875));
    float4 _118 = HDRLum_Targ.sample(HDRLum_LClampSampler, _66);
    float3 _119 = _118.xyz;
    float _125 = all((as_type<uint3>(_119) & uint3(2139095040u)) != uint3(2139095040u)) ? dot(_119, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : 0.0;
    float2 _132 = in.in_var_TEXCOORD0.xy + PER_BATCH.SampleLumOffsets0.zw;
    float4 _140 = HDRLum_Diff.sample(HDRLum_LClampSampler, _132);
    float4 _144 = HDRLum_Spec.sample(HDRLum_LClampSampler, _132);
    float3 _149 = _140.xyz;
    float3 _159 = float3(_144.y, (_144.z * 2.007874011993408203125) - 1.0, (_144.w * 2.007874011993408203125) - 1.0);
    float3 _164;
    if (!(int(floor(HDRLum_Norm.sample(HDRLum_LClampSampler, _132).w * 3.99609375)) == 0))
    {
        _164 = float3(_159.x, float2(0.0).x, float2(0.0).y);
    }
    else
    {
        _164 = _159;
    }
    float3 _173 = float3(_164.x + (1.401999950408935546875 * _164.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _164), _164.x + (1.77199995517730712890625 * _164.y));
    float _175 = dot(_149 * _149, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875));
    float4 _184 = HDRLum_Targ.sample(HDRLum_LClampSampler, _132);
    float3 _185 = _184.xyz;
    float _191 = all((as_type<uint3>(_185) & uint3(2139095040u)) != uint3(2139095040u)) ? dot(_185, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : 0.0;
    float2 _200 = in.in_var_TEXCOORD0.xy + PER_BATCH.SampleLumOffsets1.xy;
    float4 _208 = HDRLum_Diff.sample(HDRLum_LClampSampler, _200);
    float4 _212 = HDRLum_Spec.sample(HDRLum_LClampSampler, _200);
    float3 _217 = _208.xyz;
    float3 _227 = float3(_212.y, (_212.z * 2.007874011993408203125) - 1.0, (_212.w * 2.007874011993408203125) - 1.0);
    float3 _232;
    if (!(int(floor(HDRLum_Norm.sample(HDRLum_LClampSampler, _200).w * 3.99609375)) == 0))
    {
        _232 = float3(_227.x, float2(0.0).x, float2(0.0).y);
    }
    else
    {
        _232 = _227;
    }
    float3 _241 = float3(_232.x + (1.401999950408935546875 * _232.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _232), _232.x + (1.77199995517730712890625 * _232.y));
    float _243 = dot(_217 * _217, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875));
    float4 _252 = HDRLum_Targ.sample(HDRLum_LClampSampler, _200);
    float3 _253 = _252.xyz;
    float _259 = all((as_type<uint3>(_253) & uint3(2139095040u)) != uint3(2139095040u)) ? dot(_253, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : 0.0;
    float2 _268 = in.in_var_TEXCOORD0.xy + PER_BATCH.SampleLumOffsets1.zw;
    float4 _276 = HDRLum_Diff.sample(HDRLum_LClampSampler, _268);
    float4 _280 = HDRLum_Spec.sample(HDRLum_LClampSampler, _268);
    float3 _285 = _276.xyz;
    float3 _295 = float3(_280.y, (_280.z * 2.007874011993408203125) - 1.0, (_280.w * 2.007874011993408203125) - 1.0);
    float3 _300;
    if (!(int(floor(HDRLum_Norm.sample(HDRLum_LClampSampler, _268).w * 3.99609375)) == 0))
    {
        _300 = float3(_295.x, float2(0.0).x, float2(0.0).y);
    }
    else
    {
        _300 = _295;
    }
    float3 _309 = float3(_300.x + (1.401999950408935546875 * _300.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _300), _300.x + (1.77199995517730712890625 * _300.y));
    float _311 = dot(_285 * _285, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875));
    float3 _321 = HDRLum_Targ.sample(HDRLum_LClampSampler, _268).xyz;
    float _327 = all((as_type<uint3>(_321) & uint3(2139095040u)) != uint3(2139095040u)) ? dot(_321, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : 0.0;
    float2 _337 = float2(((log(_125 + 9.9999999747524270787835121154785e-07) + log(_191 + 9.9999999747524270787835121154785e-07)) + log(_259 + 9.9999999747524270787835121154785e-07)) + log(_327 + 9.9999999747524270787835121154785e-07), ((log(((_125 / ((_109 == 0.0) ? 0.20000000298023223876953125 : precise::max(precise::max(_109, dot(_107 * _107, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))), 0.00999999977648258209228515625))) * 3.141499996185302734375) + 9.9999999747524270787835121154785e-07) + log(((_191 / ((_175 == 0.0) ? 0.20000000298023223876953125 : precise::max(precise::max(_175, dot(_173 * _173, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))), 0.00999999977648258209228515625))) * 3.141499996185302734375) + 9.9999999747524270787835121154785e-07)) + log(((_259 / ((_243 == 0.0) ? 0.20000000298023223876953125 : precise::max(precise::max(_243, dot(_241 * _241, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))), 0.00999999977648258209228515625))) * 3.141499996185302734375) + 9.9999999747524270787835121154785e-07)) + log(((_327 / ((_311 == 0.0) ? 0.20000000298023223876953125 : precise::max(precise::max(_311, dot(_309 * _309, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))), 0.00999999977648258209228515625))) * 3.141499996185302734375) + 9.9999999747524270787835121154785e-07)) * 0.25;
    out_var_SV_Target = _337;
    out.out_var_SV_Target.xy = out_var_SV_Target;
    return out;
}

