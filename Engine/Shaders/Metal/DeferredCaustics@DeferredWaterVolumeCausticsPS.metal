#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PS_NearFarClipDist;
    float4 PS_ScreenSize;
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

struct DeferredWaterVolumeCausticsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DeferredWaterVolumeCausticsPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DeferredWaterVolumeCausticsPS_out DeferredWaterVolumeCausticsPS(DeferredWaterVolumeCausticsPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> waterCausticsTex [[texture(0)]], texture2d<float> sceneDepthTexture [[texture(1)]], texture2d<float> wcSceneNormalsTex [[texture(2)]], sampler trilinearClampSState [[sampler(0)]], sampler pointClampSState [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    DeferredWaterVolumeCausticsPS_out out = {};
    float4 _235;
    do
    {
        float4 _89 = sceneDepthTexture.read(uint2(int3(int2(in.in_var_TEXCOORD0.xy * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0);
        float _90 = _89.x;
        float3 _100 = float4(float2(int2(gl_FragCoord.xy)) * _90, _90, 1.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
        float4 _104 = wcSceneNormalsTex.sample(pointClampSState, in.in_var_TEXCOORD0.xy);
        float3 _108 = fast::normalize((_104.xyz * 2.0) - float3(1.0));
        float4 _115 = float4(_100, 1.0) * PER_BATCH.mLightView;
        float2 _119 = _115.xy / float2(_115.w);
        float4 _120 = float4(_119.x, _119.y, _115.z, _115.w);
        _120.y = -_119.y;
        float4 _131 = waterCausticsTex.sample(pointClampSState, ((_120.xy * 0.5) + float2(0.5)).xy);
        float _138 = 1.0 / ((_131.y * 0.00390625) + _131.x);
        if (_131.z < 0.001000000047497451305389404296875)
        {
            _235 = float4(0.0);
            break;
        }
        float2 _146 = float2(_138, _138 + (_131.w * 10.0)) - float2(_100.z);
        float _147 = _146.y;
        float _154 = _146.x;
        float _155 = smoothstep(-0.100000001490116119384765625, 0.0, _154);
        float _161 = 1.0 - fast::clamp(_154, 0.0, 1.0);
        float3 _171 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w) - _100;
        float3 _189 = _100 + (_108 * 0.25);
        float4 _197 = float4(_189.xy + ((CBPerViewGlobal.CV_SunLightDir.xyz * _154) * mix(-1.0, 1.0, _155)).xy, _189.z, 1.0) * PER_BATCH.mLightView;
        float2 _201 = _197.xy / float2(_197.w);
        float4 _202 = float4(_201.x, _201.y, _197.z, _197.w);
        _202.y = -_201.y;
        float2 _211 = ((_202.xy * 0.5) + float2(0.5)).xy;
        float3 _227 = float3(waterCausticsTex.sample(trilinearClampSState, _211, level(0.0)).z, waterCausticsTex.sample(trilinearClampSState, (_211 - float2(0.00019999999494757503271102905273438)), level(0.0)).z, waterCausticsTex.sample(trilinearClampSState, (_211 - float2(0.00039999998989515006542205810546875)), level(0.0)).z);
        float3 _232 = (_227 * _227) * CBPerViewGlobal.CV_SunColor.xyz;
        _235 = float4(_232.x, _232.y, _232.z, float4(0.0).w) * ((((fast::clamp(1.0 - exp((_147 * abs(_147)) * (-2.0)), 0.0, 1.0) * precise::max(0.25 - _108.z, _155)) * (_161 * _161)) * fast::clamp(100.0 / dot(_171, _171), 0.0, 1.0)) * fast::clamp((_90 * CBPerViewGlobal.CV_NearFarClipDist.y) - 0.3300000131130218505859375, 0.0, 1.0));
        break;
    } while(false);
    out.out_var_SV_Target0 = _235;
    return out;
}

