#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 waterFlowParams;
};

struct type_CBPerViewGlobal
{
    float4x4 CV_ViewProjZeroMatr;
    float4 CV_AnimGenParams;
    float4x4 CV_ViewProjMatr;
    float4x4 CV_ViewProjNearestMatr;
    float4x4 CV_InvViewProj;
    float4x4 CV_PrevViewProjMatr;
    float4x4 CV_PrevViewProjNearestMatr;
    float3x4 CV_ScreenToWorldBasis;
    float4 CV_TessInfo;
    float4 CV_WorldViewPosition;
    float4 CV_CameraRightVector;
    float4 CV_CameraFrontVector;
    float4 CV_CameraUpVector;
    float4 CV_ScreenSize;
    float4 CV_HPosScale;
    float4 CV_ProjRatio;
    float4 CV_NearestScaled;
    float4 CV_NearFarClipDist;
    float4 CV_SunLightDir;
    float4 CV_SunColor;
    float4 CV_SkyColor;
    float4 CV_FogColor;
    float4 CV_TerrainInfo;
    float4 CV_DecalZFightingRemedy;
    float4x4 CV_FrustumPlaneEquation;
    float4 CV_WindGridOffset;
    float4x4 CV_ViewMatr;
    float4x4 CV_InvViewMatr;
    float4x4 CV_ProjMatr;
    float4x4 CV_ProjMatrUnjittered;
};

constant float3 _50 = {};
constant float4 _51 = {};

struct waterFlowPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct waterFlowPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment waterFlowPS_out waterFlowPS(waterFlowPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> wfWaterFlowBumpTex [[texture(0)]], texture2d<float> wfScreenTex [[texture(1)]], sampler wfPointClampSampler [[sampler(0)]], sampler wfTrilinearWrapSampler [[sampler(1)]])
{
    waterFlowPS_out out = {};
    float4 _60 = wfWaterFlowBumpTex.sample(wfTrilinearWrapSampler, in.in_var_TEXCOORD1.xy);
    float3 _61 = float3(_60.y, _60.x, _50.z);
    float2 _62 = _60.yx;
    _61.z = sqrt(fast::clamp(1.0 + dot(_62, -_62), 0.0, 1.0));
    float2 _80 = (_61.xy * 0.100000001490116119384765625) + (wfWaterFlowBumpTex.sample(wfTrilinearWrapSampler, (in.in_var_TEXCOORD1.zw + (_61.xy * 0.00999999977648258209228515625))).yx * 10.0);
    float4 _87 = wfWaterFlowBumpTex.sample(wfTrilinearWrapSampler, in.in_var_TEXCOORD2.xy);
    float3 _88 = float3(_87.y, _87.x, _50.z);
    float2 _89 = _87.yx;
    _88.z = sqrt(fast::clamp(1.0 + dot(_89, -_89), 0.0, 1.0));
    float4 _103 = wfWaterFlowBumpTex.sample(wfTrilinearWrapSampler, (in.in_var_TEXCOORD2.zw + (_88.xy * 0.00999999977648258209228515625)));
    float3 _104 = float3(_103.y, _103.x, _50.z);
    float2 _105 = _103.yx;
    _104.z = sqrt(fast::clamp(1.0 + dot(_105, -_105), 0.0, 1.0));
    float3 _119 = mix(fast::normalize(_88 + _104), fast::normalize(float3(_80.x, _80.y, _61.z)), float3(fast::clamp(CBPerViewGlobal.CV_CameraFrontVector.z + 0.5, 0.0, 1.0)));
    float2 _120 = _119.xy;
    float _122 = 1.0 - fast::clamp(CBPerViewGlobal.CV_CameraFrontVector.z, 0.0, 1.0);
    float3 _154 = float3(mix(wfScreenTex.sample(wfPointClampSampler, in.in_var_TEXCOORD0, level(0.0)), wfScreenTex.sample(wfPointClampSampler, (in.in_var_TEXCOORD0 + ((fast::normalize(float3(_120 * _122, dot(_120, float2(1.0)))).xy * 0.014999999664723873138427734375) * PER_BATCH.waterFlowParams.w)), level(0.0)), float4(fast::clamp(0.5 + (0.5 * fast::clamp(dot(_119, float3(2.0)), 0.0, 1.0)), 0.0, 1.0) * _122)).xyz);
    float4 _155 = float4(_154.x, _154.y, _154.z, _51.w);
    _155.w = 1.0;
    out.out_var_SV_Target0 = _155;
    return out;
}

