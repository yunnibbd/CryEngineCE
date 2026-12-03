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
constant float4 _83 = {};

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_COLOR0 [[user(locn4)]];
    float3 out_var_TEXCOORD4 [[user(locn5)]];
    float4 gl_Position [[position]];
};

struct Common_ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_ZPassVS_out out = {};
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
    float4x4 _133 = _128;
    _133[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _143 = (float3(_122, _127, _81) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _81)).xy;
    float _147 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _163 = windGridTex.sample(ssMaterialBilinearClamp, float4((_143 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _164 = _163.xy;
    float _165 = _163.x;
    float _167 = _163.y;
    float2 _180 = ((sin(((float2(_147, _147 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_143 * 0.125)) * 3.141592502593994140625) * float2((_165 * 0.008000000379979610443115234375) + (_167 * 0.00200000009499490261077880859375), (_167 * 0.008000000379979610443115234375) - (_165 * 0.00200000009499490261077880859375))) * 50.0) + _164;
    float4 _181 = float4(_180.x, _180.y, _82.z, _82.w);
    _181.z = length(_164) * 2.0;
    float3 _186 = _181.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _202 = float3x3(_114[0].xyz, _128[1].xyz, _133[2].xyz);
    float _210 = in.in_var_POSITION.z * _186.z;
    float2 _216 = _93.xy + (float2(((_202 * float3(_186.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_210 * _210));
    float3 _219 = fast::normalize(float3(_216.x, _216.y, _93.z)) * length(_93.xyz);
    float4 _221 = float4(_219.x, _219.y, _219.z, _93.w) * _133;
    float3 _223 = _221.xyz;
    float3 _224 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3 _227 = _89.xyz * _202;
    float3 _228 = (fast::normalize(cross(_99.xyz, _89.xyz)) * _88.w) * _202;
    float4 _243;
    _243.w = 1.0 + (precise::max(fast::clamp((abs(dot(fast::normalize(_223), _228)) * 4.0) + (-0.20000000298023223876953125), 0.0, 1.0), PER_MATERIAL._0CapOpacityFalloff_1_2_3) * (PER_MATERIAL.CM_DetailTilingAndAlphaRef.z - 1.0));
    float3 _254 = float3(mix(1.0, in.in_var_COLOR.w, PER_MATERIAL._0VertexAlphaBlendFactor_1_2_3));
    out.gl_Position = _221 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_99.xyz * _202, _88.w);
    out.out_var_TEXCOORD2 = float4(_227.x, _227.y, _227.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_228.x, _228.y, _228.z, _243.w);
    out.out_var_COLOR0 = float4(_254.x, _254.y, _254.z, in.in_var_COLOR.w);
    out.out_var_TEXCOORD4 = (_223 + _224) - _224;
    return out;
}

