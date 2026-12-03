#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vfHeightDensityRampParams;
    float4 vfScatteringParams;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 vfDistributionParams;
    float4 vfSamplingParams;
    float3 vfColGradDelta;
    float4 vfRampParams;
    float4 vfColGradRadial;
    float4 PS_NearFarClipDist;
    float4 vfColGradParams;
    float4 volFogShadowBufSampleOffsets[8];
    float4 vfHeightDensityParams;
    float4 volFogShadowDarkeningSunAmb;
    float4 PS_ScreenSize;
    float3 vfColGradBase;
    float4 volFogShadowRange;
    float4 vfDistanceParams;
    float4 vfParams;
    float4 vfTimeParams;
    float4 volFogShadowDarkening;
    float4 vfScatteringSecondaryColor;
    float4 vfSunDir;
    float4 vfViewPos;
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

struct FogPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct FogPassPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment FogPassPS_out FogPassPS(FogPassPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> zMap [[texture(0)]], texture2d<float> volFogShadowTex [[texture(1)]], sampler volFogPointSamplerState [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    FogPassPS_out out = {};
    float4 _81 = zMap.read(uint2(int3(int2(in.in_var_TEXCOORD0 * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0);
    float _82 = _81.x;
    float3 _92 = float4(float2(int2(gl_FragCoord.xy)) * _82, _82, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
    float _102 = precise::min(_82, PER_BATCH.volFogShadowRange.x) * PER_BATCH.volFogShadowRange.y;
    float _106;
    float _109;
    _106 = 0.0;
    _109 = 0.0;
    for (int _111 = 0; _111 < 5; )
    {
        float4 _120 = volFogShadowTex.sample(volFogPointSamplerState, (in.in_var_TEXCOORD0 + PER_BATCH.volFogShadowBufSampleOffsets[_111].xy));
        float _126 = exp2(abs(_120.x - _102) * (-100.0));
        _106 += _126;
        _109 += (_120.y * _126);
        _111++;
        continue;
    }
    float _128 = _109 / _106;
    float2 _135 = fast::clamp((PER_BATCH.volFogShadowDarkeningSunAmb.xz * _128) + PER_BATCH.volFogShadowDarkeningSunAmb.yw, float2(0.0), float2(1.0));
    float _171 = PER_BATCH.vfParams.x * _92.z;
    float _181;
    if (abs(_171) > 0.00999999977648258209228515625)
    {
        _181 = (exp(_171 + PER_BATCH.vfParams.z) - PER_BATCH.vfParams.w) / _171;
    }
    else
    {
        _181 = PER_BATCH.vfParams.w;
    }
    float _182 = length(_92);
    float _192 = fast::clamp((_182 * PER_BATCH.vfRampParams.x) + PER_BATCH.vfRampParams.y, 0.0, 1.0);
    float _202 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_181 * (_182 * PER_BATCH.vfParams.y))), 0.0, 1.0)) * (((_192 * (2.0 - _192)) * PER_BATCH.vfRampParams.z) + PER_BATCH.vfRampParams.w)), PER_BATCH.vfSunDir.w);
    float _206 = fast::clamp(((_92 + PER_BATCH.vfViewPos.xyz).z * PER_BATCH.vfColGradParams.x) + PER_BATCH.vfColGradParams.y, 0.0, 1.0);
    float3 _224 = ((PER_BATCH.vfColGradBase + (PER_BATCH.vfColGradDelta * (_206 * (2.0 - _206)))) * _135.y) + ((PER_BATCH.vfColGradRadial.xyz * (powr(fast::clamp(_182 * PER_BATCH.vfColGradRadial.w, 0.0, 1.0), PER_BATCH.vfColGradParams.w) * exp2((dot(fast::normalize(_92), PER_BATCH.vfSunDir.xyz) * (-PER_BATCH.vfColGradParams.z)) + PER_BATCH.vfColGradParams.z))) * _135.x);
    float4 _228 = float4(_224, _202);
    float3 _229 = _228.xyz;
    float _236 = fast::clamp(1.0 - _202, 0.0, 1.0);
    float3 _238 = mix(_229 * PER_BATCH.volFogShadowDarkening.x, _229, float3(_128)).xyz * _236;
    float4 _239 = float4(_238.x, _238.y, _238.z, _228.w);
    _239.w = fast::clamp(1.0 - _236, 0.0, 1.0);
    out.out_var_SV_Target0 = _239;
    return out;
}

