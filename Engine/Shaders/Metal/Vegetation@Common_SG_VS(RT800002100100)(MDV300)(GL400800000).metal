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

constant float4 _80 = {};

struct Common_SG_VS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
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
    float4 _85 = in.in_var_TANGENT;
    float4 _86 = in.in_var_BITANGENT;
    float4 _90 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _93 = _85;
    _93.x = _85.x + 9.9999999747524270787835121154785e-07;
    _86.x = _86.x - 9.9999999747524270787835121154785e-07;
    float4x4 _108 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _108[0] = CBPerDraw.CD_WorldMatrix[0];
    _108[1] = CBPerDraw.CD_WorldMatrix[1];
    _108[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _116 = float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, CBPerDraw.CD_WorldMatrix[2].w);
    float2 _123 = _116.xy;
    float _127 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _143 = windGridTex.sample(ssMaterialBilinearClamp, float4((_123 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _144 = _143.xy;
    float _145 = _143.x;
    float _147 = _143.y;
    float2 _158 = sin(((float2(_127, _127 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_123 * 0.125)) * 3.141592502593994140625) * float2((_145 * 0.008000000379979610443115234375) + (_147 * 0.00200000009499490261077880859375), (_147 * 0.008000000379979610443115234375) - (_145 * 0.00200000009499490261077880859375));
    float2 _160 = (_158 * 50.0) + _144;
    float4 _161 = float4(_160.x, _160.y, _80.z, _80.w);
    _161.z = length(_144) * 2.0;
    float3 _169 = _161.xyz * CBPerDraw.CD_CustomData.y;
    float3 _194 = _90.xyz;
    float _200 = in.in_var_COLOR.y + dot(_116, float3(2.0));
    float4 _217 = abs((fract(((((fract((float2(CBPerViewGlobal.CV_AnimGenParams.z) + float2(dot(_194, float3(_200)), _200)).xxyy * float4(1.97500002384185791015625, 0.7929999828338623046875, 0.375, 0.19300000369548797607421875)) * 2.0) - float4(1.0)) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.x) * (length(_158 + _144) * 0.300000011920928955078125)) + float4(0.5)) * 2.0) - float4(1.0));
    float3 _230 = _194 + ((_217.xz + _217.yw).xxy * float3((fast::normalize(cross(_93.xyz, _86.xyz)) * _85.w).xy * (in.in_var_COLOR.z * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.y), (1.0 - in.in_var_COLOR.x) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.z));
    float _233 = _230.z * _169.z;
    float2 _239 = _230.xy + (float2(((float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz) * float3(_169.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_233 * _233));
    float3 _242 = fast::normalize(float3(_239.x, _239.y, _230.z)) * length(_230);
    float4 _245 = (float4(_242.x, _242.y, _242.z, _90.w) * _108) * CBPerViewGlobal.CV_ViewProjMatr;
    _245.z = (_245.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) * _245.w;
    out.gl_Position = _245;
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    return out;
}

