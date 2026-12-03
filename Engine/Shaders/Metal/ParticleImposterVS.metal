#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[608];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m1_pad[48];
    float4 _0AnimSpeed_1AnimAmplitude_2AnimOffset_3BumpTilling;
    float4 _0BumpAnimSpeed_1BumpScale_2DiffuseRange_3SoftIntersectionFactor;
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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

struct ParticleImposterVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float3 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct ParticleImposterVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex ParticleImposterVS_out ParticleImposterVS(ParticleImposterVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]])
{
    ParticleImposterVS_out out = {};
    float4x4 _57 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _57[0] = CBPerDraw.CD_WorldMatrix[0];
    _57[1] = CBPerDraw.CD_WorldMatrix[1];
    _57[2] = CBPerDraw.CD_WorldMatrix[2];
    float2 _84 = (CBPerViewGlobal.CV_AnimGenParams.zz * PER_MATERIAL._0AnimSpeed_1AnimAmplitude_2AnimOffset_3BumpTilling.x) * float2(1.0, -PER_MATERIAL._0BumpAnimSpeed_1BumpScale_2DiffuseRange_3SoftIntersectionFactor.x);
    float2 _97 = fract(float2(_84.x) - float2(0.0, 0.5));
    float2 _112 = (((in.in_var_TEXCOORD0 - float2(0.5)) * PER_MATERIAL._0AnimSpeed_1AnimAmplitude_2AnimOffset_3BumpTilling.w) + float2(0.5)) + float2(0.0, _84.y);
    float3 _113 = float3(_112.x, _112.y, float3(0.0).z);
    _113.z = fast::clamp(abs(0.5 - _97.x) * 2.0, 0.0, 1.0);
    out.gl_Position = float4((float4(in.in_var_POSITION.xyz, 1.0) * _57).xyz, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0.xyxy + (((_97 * (PER_MATERIAL._0AnimSpeed_1AnimAmplitude_2AnimOffset_3BumpTilling.y * fast::clamp((1.0 + PER_MATERIAL._0AnimSpeed_1AnimAmplitude_2AnimOffset_3BumpTilling.z) - in.in_var_TEXCOORD0.y, 0.0, 1.0))) - float2(PER_MATERIAL._0AnimSpeed_1AnimAmplitude_2AnimOffset_3BumpTilling.z)).xxyy * float4(0.0, 1.0, 0.0, 1.0));
    out.out_var_TEXCOORD1 = _113;
    return out;
}

