#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[496];
    float4x4 CM_MatrixTCM;
    float4 CM_DeformWave;
    float4 CM_DetailTilingAndAlphaRef;
    char _m3_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m4_pad[48];
    float _0CapOpacityFalloff_1_2_3;
    float4 TransmittanceColor;
    float2 _0NormalViewDependency_1BackDiffuseMultiplier_2_3;
    char _m7_pad[40];
    float _0VertexAlphaBlendFactor_1_2_3;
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

constant float _73 = {};
constant float4 _74 = {};

struct Common_ZPrePassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct Common_ZPrePassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_ZPrePassVS_out Common_ZPrePassVS(Common_ZPrePassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_ZPrePassVS_out out = {};
    float4 _78 = in.in_var_TANGENT;
    float4 _79 = in.in_var_BITANGENT;
    float4 _83 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _86 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    float4 _89 = _78;
    _89.x = _78.x + 9.9999999747524270787835121154785e-07;
    _79.x = _79.x - 9.9999999747524270787835121154785e-07;
    float4x4 _104 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _104[0] = CBPerDraw.CD_WorldMatrix[0];
    _104[1] = CBPerDraw.CD_WorldMatrix[1];
    _104[2] = CBPerDraw.CD_WorldMatrix[2];
    float _112 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _104[0].w = _112;
    float _117 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _118 = _104;
    _118[1].w = _117;
    float4x4 _123 = _118;
    _123[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _133 = (float3(_112, _117, _73) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _73)).xy;
    float _137 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _153 = windGridTex.sample(ssMaterialBilinearClamp, float4((_133 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _154 = _153.xy;
    float _155 = _153.x;
    float _157 = _153.y;
    float2 _170 = ((sin(((float2(_137, _137 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_133 * 0.125)) * 3.141592502593994140625) * float2((_155 * 0.008000000379979610443115234375) + (_157 * 0.00200000009499490261077880859375), (_157 * 0.008000000379979610443115234375) - (_155 * 0.00200000009499490261077880859375))) * 50.0) + _154;
    float4 _171 = float4(_170.x, _170.y, _74.z, _74.w);
    _171.z = length(_154) * 2.0;
    float3 _176 = _171.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _192 = float3x3(_104[0].xyz, _118[1].xyz, _123[2].xyz);
    float _200 = in.in_var_POSITION.z * _176.z;
    float2 _206 = _83.xy + (float2(((_192 * float3(_176.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_200 * _200));
    float3 _209 = fast::normalize(float3(_206.x, _206.y, _83.z)) * length(_83.xyz);
    float4 _211 = float4(_209.x, _209.y, _209.z, _83.w) * _123;
    _86.w = 1.0 + (precise::max(fast::clamp((abs(dot(fast::normalize(_211.xyz), (fast::normalize(cross(_89.xyz, _79.xyz)) * _78.w) * _192)) * 4.0) + (-0.20000000298023223876953125), 0.0, 1.0), PER_MATERIAL._0CapOpacityFalloff_1_2_3) * (PER_MATERIAL.CM_DetailTilingAndAlphaRef.z - 1.0));
    out.gl_Position = _211 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = _86;
    return out;
}

