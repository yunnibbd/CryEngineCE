#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 psParams[16];
    float AnimGenParams;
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

struct ScreenBloodPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct ScreenBloodPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment ScreenBloodPS_out ScreenBloodPS(ScreenBloodPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> sbWaterDropletsBumpTex [[texture(0)]], sampler sbTrilinearWrapSampler [[sampler(0)]])
{
    ScreenBloodPS_out out = {};
    float2 _65 = in.in_var_TEXCOORD0.xy * 2.0;
    float _68 = length((_65 - float2(1.0)) * PER_BATCH.psParams[0].xy);
    float _69 = _68 * _68;
    float _71 = fast::clamp(_68, 0.0, 1.0);
    float _72 = _71 * _71;
    float4 _102 = precise::max(sbWaterDropletsBumpTex.sample(sbTrilinearWrapSampler, (((in.in_var_TEXCOORD0.xy * 1.5) + float2(0.0, PER_BATCH.AnimGenParams * (-0.00850000046193599700927734375))) + (((sbWaterDropletsBumpTex.sample(sbTrilinearWrapSampler, (in.in_var_TEXCOORD0.xy * 0.3300000131130218505859375)) * 2.0) - float4(1.0)).xy * 0.0199999995529651641845703125)), level(1.5)), sbWaterDropletsBumpTex.sample(sbTrilinearWrapSampler, _65));
    float _103 = _102.x;
    float3 _127 = float3(CBPerViewGlobal.CV_CameraFrontVector.xyz);
    float2 _135 = _127.xy - float2((((_102 * 2.0) - float4(1.0)) * 0.5).xy);
    float3 _158 = fast::clamp(mix(float3(1.0), float3(0.60000002384185791015625, 0.0, 0.0) * (abs(dot(fast::normalize(float3(_135.x, _135.y, _127.z)), -CBPerViewGlobal.CV_SunLightDir.xyz)) + 0.5), float3(fast::clamp(fast::clamp((_103 - (1.0 - _69)) - PER_BATCH.psParams[0].w, 0.0, 1.0) / (9.9999999747524270787835121154785e-07 + fast::clamp((_69 - PER_BATCH.psParams[0].w) + 0.100000001490116119384765625, 0.0, 1.0)), 0.0, 1.0))), float3(0.0), float3(1.0)) * PER_BATCH.psParams[0].z;
    float4 _159 = float4(_158.x, _158.y, _158.z, float4(0.0).w);
    _159.w = mix(1.0, powr(fast::clamp((((_102.z * 2.0) - 1.0) + (_103 * 2.0)) - 1.0, 0.0, 1.0) * fast::clamp(fast::clamp((_103 - (1.0 - _72)) - PER_BATCH.psParams[0].w, 0.0, 1.0) / (9.9999999747524270787835121154785e-07 + fast::clamp((_72 - PER_BATCH.psParams[0].w) + 0.100000001490116119384765625, 0.0, 1.0)), 0.0, 1.0), 16.0) * 5.0, PER_BATCH.psParams[0].z);
    out.out_var_SV_Target0 = _159;
    return out;
}

