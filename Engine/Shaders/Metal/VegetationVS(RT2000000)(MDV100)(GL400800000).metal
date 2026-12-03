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

constant float _81 = {};
constant float4 _82 = {};

struct VegetationVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_TEXCOORD5 [[user(locn5)]];
    float4 gl_Position [[position]];
};

struct VegetationVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex VegetationVS_out VegetationVS(VegetationVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    VegetationVS_out out = {};
    float4 _87 = in.in_var_TANGENT;
    float4 _88 = in.in_var_BITANGENT;
    float4 _92 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _98 = _87;
    _98.x = _87.x + 9.9999999747524270787835121154785e-07;
    _88.x = _88.x - 9.9999999747524270787835121154785e-07;
    float4x4 _110 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _110[0] = CBPerDraw.CD_WorldMatrix[0];
    _110[1] = CBPerDraw.CD_WorldMatrix[1];
    _110[2] = CBPerDraw.CD_WorldMatrix[2];
    float _118 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _110[0].w = _118;
    float _123 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _124 = _110;
    _124[1].w = _123;
    float4x4 _129 = _124;
    _129[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _139 = (float3(_118, _123, _81) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _81)).xy;
    float _143 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _159 = windGridTex.sample(ssMaterialBilinearClamp, float4((_139 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _160 = _159.xy;
    float _161 = _159.x;
    float _163 = _159.y;
    float2 _176 = ((sin(((float2(_143, _143 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_139 * 0.125)) * 3.141592502593994140625) * float2((_161 * 0.008000000379979610443115234375) + (_163 * 0.00200000009499490261077880859375), (_163 * 0.008000000379979610443115234375) - (_161 * 0.00200000009499490261077880859375))) * 50.0) + _160;
    float4 _177 = float4(_176.x, _176.y, _82.z, _82.w);
    _177.z = length(_160) * 2.0;
    float3 _182 = _177.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _198 = float3x3(_110[0].xyz, _124[1].xyz, _129[2].xyz);
    float _206 = in.in_var_POSITION.z * _182.z;
    float2 _212 = _92.xy + (float2(((_198 * float3(_182.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_206 * _206));
    float3 _215 = fast::normalize(float3(_212.x, _212.y, _92.z)) * length(_92.xyz);
    float4 _217 = float4(_215.x, _215.y, _215.z, _92.w) * _129;
    float4 _218 = _217 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float2 _230 = (((_218.xy * float2(1.0, -1.0)) + _218.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3 _235 = fast::normalize(_88.xyz * _198);
    float4 _246 = float4(0.0);
    _246.w = mix(1.0, in.in_var_COLOR.w, PER_MATERIAL._0VertexAlphaBlendFactor_1_2_3);
    out.gl_Position = _218;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_217.x, _217.y, _217.z, float4(0.0).w);
    out.out_var_TEXCOORD2 = float4(_230.x, _230.y, _218.z, _218.w);
    out.out_var_TEXCOORD3 = _246;
    out.out_var_TEXCOORD4 = float4(fast::normalize(_98.xyz * _198), _87.w);
    out.out_var_TEXCOORD5 = float4(_235.x, _235.y, _235.z, float4(0.0).w);
    return out;
}

