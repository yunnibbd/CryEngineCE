#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vDofParamsFocus1;
    float4 vDofParamsFocus0;
    float4 PS_NearFarClipDist;
};

struct DownscaleDofPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct DownscaleDofPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
    float4 in_var_TEXCOORD6 [[user(locn6)]];
};

fragment DownscaleDofPS_out DownscaleDofPS(DownscaleDofPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> DnScDoF_HDRTarg [[texture(0)]], texture2d<float> DnScDoF_Depth [[texture(1)]], sampler DnScDoF_DepthSamp [[sampler(0)]], sampler DnScDoF_HDRTargSamp [[sampler(1)]])
{
    DownscaleDofPS_out out = {};
    float2 out_var_SV_Target2 = {};
    float4 _82 = float4(DnScDoF_Depth.sample(DnScDoF_DepthSamp, in.in_var_TEXCOORD5.xy).x, DnScDoF_Depth.sample(DnScDoF_DepthSamp, in.in_var_TEXCOORD5.zw).x, DnScDoF_Depth.sample(DnScDoF_DepthSamp, in.in_var_TEXCOORD6.xy).x, DnScDoF_Depth.sample(DnScDoF_DepthSamp, in.in_var_TEXCOORD6.zw).x) * PER_BATCH.PS_NearFarClipDist.y;
    float4 _132 = ((((float4(DnScDoF_HDRTarg.sample(DnScDoF_HDRTargSamp, in.in_var_TEXCOORD2.xy).xyz, 1.0) + float4(DnScDoF_HDRTarg.sample(DnScDoF_HDRTargSamp, in.in_var_TEXCOORD0.xy).xyz, 1.0)) + float4(DnScDoF_HDRTarg.sample(DnScDoF_HDRTargSamp, in.in_var_TEXCOORD0.zw).xyz, 1.0)) + float4(DnScDoF_HDRTarg.sample(DnScDoF_HDRTargSamp, in.in_var_TEXCOORD1.xy).xyz, 1.0)) + float4(DnScDoF_HDRTarg.sample(DnScDoF_HDRTargSamp, in.in_var_TEXCOORD1.zw).xyz, 1.0)) * 0.20000000298023223876953125;
    float4 _149 = fast::clamp((_82 * PER_BATCH.vDofParamsFocus0.x) + float4(PER_BATCH.vDofParamsFocus0.y), float4(0.0), float4(1.0));
    float4 _158 = fast::clamp((_82 * PER_BATCH.vDofParamsFocus0.z) + float4(PER_BATCH.vDofParamsFocus0.w), float4(0.0), float4(1.0)) + (fast::clamp(float4(1.0) - (_82 / float4(PER_BATCH.vDofParamsFocus1.x)), float4(0.0), float4(1.0)) * PER_BATCH.vDofParamsFocus1.y);
    float4 _166 = fast::clamp(precise::max((_149 * _149) * PER_BATCH.vDofParamsFocus1.w, float4(9.9999997473787516355514526367188e-06)), float4(-4.0), float4(4.0));
    float4 _167 = fast::clamp((_158 * _158) * PER_BATCH.vDofParamsFocus1.w, float4(-4.0), float4(4.0));
    float _174 = precise::max(precise::max(precise::max(_167.x, _167.y), _167.z), _167.w);
    float _181 = precise::min(precise::min(precise::min(_166.x, _166.y), _166.z), _166.w);
    float4 _182 = _132;
    _182.w = _181;
    float _184 = fast::clamp(_174, 0.0, 1.0);
    float4 _185 = _132;
    _185.w = _184;
    float3 _187 = _182.xyz * _181;
    float3 _190 = _185.xyz * _184;
    out.out_var_SV_Target0 = float4(_190.x, _190.y, _190.z, _185.w);
    out.out_var_SV_Target1 = float4(_187.x, _187.y, _187.z, _182.w);
    out_var_SV_Target2 = float2(_174, _181);
    out.out_var_SV_Target2.xy = out_var_SV_Target2;
    return out;
}

