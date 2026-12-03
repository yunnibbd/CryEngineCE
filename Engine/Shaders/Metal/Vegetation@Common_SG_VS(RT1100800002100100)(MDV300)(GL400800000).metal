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

struct type_CBPerPassShadowGen
{
    float4 CP_ShadowGen_LightPos;
    float4 CP_ShadowGen_ViewPos;
    float4 CP_ShadowGen_DepthTestBias;
    float4 CP_ShadowGen_FrustumInfo;
    float4 CP_ShadowGen_VegetationAlphaClamp;
};

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

constant float4 _86 = {};

struct Common_SG_VS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float out_var_TEXCOORD1 [[user(locn1)]];
    float3 out_var_TEXCOORD2 [[user(locn2)]];
    float2 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct Common_SG_VS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(2)]], constant type_CBPerDraw& CBPerDraw [[buffer(3)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_SG_VS_out out = {};
    float4 _91 = in.in_var_TANGENT;
    float4 _92 = in.in_var_BITANGENT;
    float4 _96 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _99 = _91;
    _99.x = _91.x + 9.9999999747524270787835121154785e-07;
    _92.x = _92.x - 9.9999999747524270787835121154785e-07;
    float3 _105 = cross(_99.xyz, _92.xyz);
    float4x4 _114 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _114[0] = CBPerDraw.CD_WorldMatrix[0];
    _114[1] = CBPerDraw.CD_WorldMatrix[1];
    _114[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _122 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, CBPerDraw.CD_WorldMatrix[2].w);
    float2 _129 = _122.xy;
    float _133 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _149 = windGridTex.sample(ssMaterialBilinearClamp, float4((_129 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _150 = _149.xy;
    float _151 = _149.x;
    float _153 = _149.y;
    float2 _164 = sin(((float2(_133, _133 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_129 * 0.125)) * 3.141592502593994140625) * float2((_151 * 0.008000000379979610443115234375) + (_153 * 0.00200000009499490261077880859375), (_153 * 0.008000000379979610443115234375) - (_151 * 0.00200000009499490261077880859375));
    float2 _166 = (_164 * 50.0) + _150;
    float4 _167 = float4(_166.x, _166.y, _86.z, _86.w);
    _167.z = length(_150) * 2.0;
    float3 _175 = _167.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _194 = float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    float3 _200 = _96.xyz;
    float _206 = in.in_var_COLOR.y + dot(_122, float3(2.0));
    float4 _223 = abs((fract(((((fract((float2(CBPerViewGlobal.CV_AnimGenParams.z) + float2(dot(_200, float3(_206)), _206)).xxyy * float4(1.97500002384185791015625, 0.7929999828338623046875, 0.375, 0.19300000369548797607421875)) * 2.0) - float4(1.0)) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.x) * (length(_164 + _150) * 0.300000011920928955078125)) + float4(0.5)) * 2.0) - float4(1.0));
    float3 _236 = _200 + ((_223.xz + _223.yw).xxy * float3((fast::normalize(_105) * _91.w).xy * (in.in_var_COLOR.z * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.y), (1.0 - in.in_var_COLOR.x) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.z));
    float _239 = _236.z * _175.z;
    float2 _245 = _236.xy + (float2(((_194 * float3(_175.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_239 * _239));
    float3 _248 = fast::normalize(float3(_245.x, _245.y, _236.z)) * length(_236);
    float4 _251 = (float4(_248.x, _248.y, _248.z, _96.w) * _114) * CBPerViewGlobal.CV_ViewProjMatr;
    out.gl_Position = _251;
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    out.out_var_TEXCOORD1 = (_251.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    out.out_var_TEXCOORD2 = (_105 * _91.w) * _194;
    out.out_var_TEXCOORD3 = float2(0.0);
    return out;
}

