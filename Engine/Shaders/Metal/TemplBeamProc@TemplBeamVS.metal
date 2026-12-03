#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    char _m1_pad[32];
    float4x4 CM_MatrixTCM;
    float4 CM_DeformWave;
    char _m3_pad[32];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m4_pad[48];
    float4 _0BeamLength_1OrigLength_2OrigWidth_3StartRadius;
    float4 _0EndRadius_1FinalMultiplier_2SoftIntersectionFactor_3viewDependencyFactor;
    float4 StartColor;
    float4 EndColor;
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

struct TemplBeamVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct TemplBeamVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex TemplBeamVS_out TemplBeamVS(TemplBeamVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]])
{
    TemplBeamVS_out out = {};
    float4 _65 = in.in_var_TANGENT;
    float4 _66 = in.in_var_BITANGENT;
    float4 _70 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _76 = _65;
    _76.x = _65.x + 9.9999999747524270787835121154785e-07;
    _66.x = _66.x - 9.9999999747524270787835121154785e-07;
    float _89 = in.in_var_POSITION.x * (1.0 / PER_MATERIAL._0BeamLength_1OrigLength_2OrigWidth_3StartRadius.y);
    _70.x = _89 * PER_MATERIAL._0BeamLength_1OrigLength_2OrigWidth_3StartRadius.x;
    float2 _104 = (_70.yz * (1.0 / PER_MATERIAL._0BeamLength_1OrigLength_2OrigWidth_3StartRadius.z)) * mix(PER_MATERIAL._0BeamLength_1OrigLength_2OrigWidth_3StartRadius.w, PER_MATERIAL._0EndRadius_1FinalMultiplier_2SoftIntersectionFactor_3viewDependencyFactor.x, _89);
    float4 _105 = float4(_70.x, _104.x, _104.y, _70.w);
    float4 _114 = (PER_MATERIAL.StartColor * fast::clamp(1.0 - _89, 0.0, 1.0)) + (PER_MATERIAL.EndColor * _89);
    float4x4 _120 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _120[0] = CBPerDraw.CD_WorldMatrix[0];
    _120[1] = CBPerDraw.CD_WorldMatrix[1];
    _120[2] = CBPerDraw.CD_WorldMatrix[2];
    _120[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _120[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _120[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4 _143 = (_105 * _120) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float _159 = dot(float3(fast::normalize(float4(_105.x, _105.y, _105.z, _70.w) * _120).xyz), float3(fast::normalize(float4(fast::normalize(cross(_76.xyz, _66.xyz)) * _65.w, 0.0) * _120).xyz));
    float _164 = fast::clamp((_159 * _159) * PER_MATERIAL._0EndRadius_1FinalMultiplier_2SoftIntersectionFactor_3viewDependencyFactor.w, 0.0, 1.0);
    float3 _173 = _114.xyz * float3(PER_MATERIAL.MatDifColor.xyz);
    float2 _190 = (((_143.xy * float2(1.0, -1.0)) + _143.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    out.gl_Position = _143;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_190.x, _190.y, _143.z, _143.w);
    out.out_var_TEXCOORD2 = (float4(_173.x, _173.y, _173.z, _114.w) * PER_MATERIAL._0EndRadius_1FinalMultiplier_2SoftIntersectionFactor_3viewDependencyFactor.y) * (_164 * _164);
    return out;
}

