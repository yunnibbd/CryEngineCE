#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vCausticParams;
    float4 PS_NearFarClipDist;
    float4 vAnimParams;
    float4 PS_ScreenSize;
    float4 g_fWaterLevel;
    float4 CausticSmoothSunDir;
    float4 CausticParams;
    float4x4 mLightView;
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

struct DeferredCausticsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DeferredCausticsPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DeferredCausticsPS_out DeferredCausticsPS(DeferredCausticsPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> oceanCausticsTex [[texture(0)]], texture2d<float> sceneDepthTexture [[texture(1)]], texture2d<float> oceanWavesTex [[texture(2)]], texture2d<float> oceanMaskTex [[texture(3)]], texture2d<float> wcSceneNormalsTex [[texture(4)]], sampler ocTrilinearWrapSState [[sampler(0)]], sampler ocPointClampSState [[sampler(1)]], sampler ocTrilinearClampSState [[sampler(2)]], float4 gl_FragCoord [[position]])
{
    DeferredCausticsPS_out out = {};
    if (oceanMaskTex.sample(ocPointClampSState, in.in_var_TEXCOORD0.xy, level(0.0)).x > 0.0)
    {
        discard_fragment();
    }
    float4 _106 = sceneDepthTexture.read(uint2(int3(int2(in.in_var_TEXCOORD0.xy * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0);
    float _107 = _106.x;
    float3 _117 = float4(float2(int2(gl_FragCoord.xy)) * _107, _107, 1.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
    float3 _125 = fast::normalize((wcSceneNormalsTex.sample(ocPointClampSState, in.in_var_TEXCOORD0.xy).xyz * 2.0) - float3(1.0));
    float2 _142 = float2(PER_BATCH.g_fWaterLevel.z, PER_BATCH.vCausticParams.w) - _117.zz;
    float4 _146 = ((_117 * float3x3(PER_BATCH.mLightView[0].xyz, PER_BATCH.mLightView[1].xyz, PER_BATCH.mLightView[2].xyz)) * PER_BATCH.CausticParams.w).xyxy;
    float4 _151 = (_146 * float4(0.00023999999393709003925323486328125, 0.00023999999393709003925323486328125, 0.00019999999494757503271102905273438, 0.00019999999494757503271102905273438)) + PER_BATCH.vAnimParams.xxyy;
    float4 _152 = _146 * float4(0.004999999888241291046142578125, 0.004999999888241291046142578125, 0.0199999995529651641845703125, 0.0199999995529651641845703125);
    float4 _155 = _152.xyyx + PER_BATCH.vAnimParams.zzww;
    float4 _157 = _152.zwwz + PER_BATCH.vAnimParams.zzww;
    float2 _171 = (oceanWavesTex.sample(ocTrilinearWrapSState, _151.xy).yx + oceanWavesTex.sample(ocTrilinearWrapSState, _151.wz).yx) * 0.0199999995529651641845703125;
    float2 _207 = ((oceanWavesTex.sample(ocTrilinearWrapSState, (_157.xy + _171)).yx + oceanWavesTex.sample(ocTrilinearWrapSState, (_157.wz + _171)).yx) + ((oceanWavesTex.sample(ocTrilinearWrapSState, (_155.xy + _171)).yx + oceanWavesTex.sample(ocTrilinearWrapSState, (_155.wz + _171)).yx).xy * 0.5)) + (_125.xy * 0.25);
    float3 _209 = fast::normalize(float3(_207.x, _207.y, float3(1.0).z));
    float3 _230 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w) - _117;
    float2 _240 = refract(CBPerViewGlobal.CV_SunLightDir.xyz, _209, 0.89999997615814208984375).xy;
    float2 _241 = _209.xy;
    float3 _267 = float3(oceanCausticsTex.sample(ocTrilinearClampSState, ((_240 * 0.5) + float2(0.5)), level(0.0)).x, oceanCausticsTex.sample(ocTrilinearClampSState, (((_240 - (_241 * 0.0500000007450580596923828125)) * 0.5) + float2(0.5)), level(0.0)).x, oceanCausticsTex.sample(ocTrilinearClampSState, (((_240 - (_241 * 0.100000001490116119384765625)) * 0.5) + float2(0.5)), level(0.0)).x);
    float3 _270 = fast::clamp((_267 * 5.650000095367431640625) - float3(4.659999847412109375), float3(0.0), float3(1.0));
    float3 _282 = (((_270 * _270) * fast::clamp(dot(_209, PER_BATCH.CausticSmoothSunDir.xyz), 0.0, 1.0)) * CBPerViewGlobal.CV_SunColor.xyz) * 0.5;
    float4 _283 = float4(_282.x, _282.y, _282.z, float4(0.0).w);
    _283.w = fast::clamp(dot(float3(1.0) - _267, float3(0.25)), 0.0, 1.0);
    float3 _291 = _283.xyz * PER_BATCH.vCausticParams.y;
    out.out_var_SV_Target0 = float4(_291.x, _291.y, _291.z, _283.w) * (fast::clamp((1.0 - exp(_142.y * (-2.0))) * precise::max(0.25 - _125.z, step(0.0, _142.x)), 0.0, 1.0) * fast::clamp(PER_BATCH.vCausticParams.x / (0.07500000298023223876953125 * dot(_230, _230)), 0.0, 1.0));
    return out;
}

