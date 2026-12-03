#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[496];
    float4x4 CM_MatrixTCM;
    float4 CM_DeformWave;
    char _m2_pad[32];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float _0CapOpacityFalloff_1_2_3;
    float4 TransmittanceColor;
    float2 _0NormalViewDependency_1BackDiffuseMultiplier_2_3;
    char _m6_pad[40];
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

constant float4 _83 = {};

struct Common_DebugPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct Common_DebugPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_DebugPassVS_out Common_DebugPassVS(Common_DebugPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_DebugPassVS_out out = {};
    float4 _88 = in.in_var_TANGENT;
    float4 _89 = in.in_var_BITANGENT;
    float4 _93 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _99 = _88;
    _99.x = _88.x + 9.9999999747524270787835121154785e-07;
    _89.x = _89.x - 9.9999999747524270787835121154785e-07;
    float4x4 _114 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _114[0] = CBPerDraw.CD_WorldMatrix[0];
    _114[1] = CBPerDraw.CD_WorldMatrix[1];
    _114[2] = CBPerDraw.CD_WorldMatrix[2];
    float _122 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _114[0].w = _122;
    float _127 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _128 = _114;
    _128[1].w = _127;
    float _132 = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4x4 _133 = _128;
    _133[2].w = _132;
    float3 _136 = float3(_122, _127, _132) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _143 = _136.xy;
    float _147 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _163 = windGridTex.sample(ssMaterialBilinearClamp, float4((_143 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _164 = _163.xy;
    float _165 = _163.x;
    float _167 = _163.y;
    float2 _178 = sin(((float2(_147, _147 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_143 * 0.125)) * 3.141592502593994140625) * float2((_165 * 0.008000000379979610443115234375) + (_167 * 0.00200000009499490261077880859375), (_167 * 0.008000000379979610443115234375) - (_165 * 0.00200000009499490261077880859375));
    float2 _180 = (_178 * 50.0) + _164;
    float4 _181 = float4(_180.x, _180.y, _83.z, _83.w);
    _181.z = length(_164) * 2.0;
    float3 _189 = _181.xyz * CBPerDraw.CD_CustomData.y;
    float3 _217 = _93.xyz;
    float _223 = in.in_var_COLOR.y + dot(_136, float3(2.0));
    float4 _240 = abs((fract(((((fract((float2(CBPerViewGlobal.CV_AnimGenParams.z) + float2(dot(_217, float3(_223)), _223)).xxyy * float4(1.97500002384185791015625, 0.7929999828338623046875, 0.375, 0.19300000369548797607421875)) * 2.0) - float4(1.0)) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.x) * (length(_178 + _164) * 0.300000011920928955078125)) + float4(0.5)) * 2.0) - float4(1.0));
    float3 _253 = _217 + ((_240.xz + _240.yw).xxy * float3((fast::normalize(cross(_99.xyz, _89.xyz)) * _88.w).xy * (in.in_var_COLOR.z * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.y), (1.0 - in.in_var_COLOR.x) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.z));
    float _256 = _253.z * _189.z;
    float2 _262 = _253.xy + (float2(((float3x3(_114[0].xyz, _128[1].xyz, _133[2].xyz) * float3(_189.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_256 * _256));
    float3 _265 = fast::normalize(float3(_262.x, _262.y, _253.z)) * length(_253);
    float4 _267 = float4(_265.x, _265.y, _265.z, _93.w) * _133;
    out.gl_Position = _267 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_267.x, _267.y, _267.z, float4(0.0).w);
    return out;
}

