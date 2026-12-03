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

constant float4 _91 = {};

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
    float4 _96 = in.in_var_TANGENT;
    float4 _97 = in.in_var_BITANGENT;
    float4 _101 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _107 = _96;
    _107.x = _96.x + 9.9999999747524270787835121154785e-07;
    _97.x = _97.x - 9.9999999747524270787835121154785e-07;
    float4x4 _122 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _122[0] = CBPerDraw.CD_WorldMatrix[0];
    _122[1] = CBPerDraw.CD_WorldMatrix[1];
    _122[2] = CBPerDraw.CD_WorldMatrix[2];
    float _130 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _122[0].w = _130;
    float _135 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _136 = _122;
    _136[1].w = _135;
    float _140 = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4x4 _141 = _136;
    _141[2].w = _140;
    float3 _144 = float3(_130, _135, _140) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _151 = _144.xy;
    float _155 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _171 = windGridTex.sample(ssMaterialBilinearClamp, float4((_151 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _172 = _171.xy;
    float _173 = _171.x;
    float _175 = _171.y;
    float2 _186 = sin(((float2(_155, _155 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_151 * 0.125)) * 3.141592502593994140625) * float2((_173 * 0.008000000379979610443115234375) + (_175 * 0.00200000009499490261077880859375), (_175 * 0.008000000379979610443115234375) - (_173 * 0.00200000009499490261077880859375));
    float2 _188 = (_186 * 50.0) + _172;
    float4 _189 = float4(_188.x, _188.y, _91.z, _91.w);
    _189.z = length(_172) * 2.0;
    float3 _197 = _189.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _219 = float3x3(_122[0].xyz, _136[1].xyz, _141[2].xyz);
    float3 _225 = _101.xyz;
    float _231 = in.in_var_COLOR.y + dot(_144, float3(2.0));
    float4 _248 = abs((fract(((((fract((float2(CBPerViewGlobal.CV_AnimGenParams.z) + float2(dot(_225, float3(_231)), _231)).xxyy * float4(1.97500002384185791015625, 0.7929999828338623046875, 0.375, 0.19300000369548797607421875)) * 2.0) - float4(1.0)) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.x) * (length(_186 + _172) * 0.300000011920928955078125)) + float4(0.5)) * 2.0) - float4(1.0));
    float3 _261 = _225 + ((_248.xz + _248.yw).xxy * float3((fast::normalize(cross(_107.xyz, _97.xyz)) * _96.w).xy * (in.in_var_COLOR.z * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.y), (1.0 - in.in_var_COLOR.x) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.z));
    float _264 = _261.z * _197.z;
    float2 _270 = _261.xy + (float2(((_219 * float3(_197.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_264 * _264));
    float3 _273 = fast::normalize(float3(_270.x, _270.y, _261.z)) * length(_261);
    float4 _275 = float4(_273.x, _273.y, _273.z, _101.w) * _141;
    float4 _276 = _275 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float2 _288 = (((_276.xy * float2(1.0, -1.0)) + _276.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3 _293 = fast::normalize(_97.xyz * _219);
    float4 _304 = float4(0.0);
    _304.w = mix(1.0, in.in_var_COLOR.w, PER_MATERIAL._0VertexAlphaBlendFactor_1_2_3);
    out.gl_Position = _276;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_275.x, _275.y, _275.z, float4(0.0).w);
    out.out_var_TEXCOORD2 = float4(_288.x, _288.y, _276.z, _276.w);
    out.out_var_TEXCOORD3 = _304;
    out.out_var_TEXCOORD4 = float4(fast::normalize(_107.xyz * _219), _96.w);
    out.out_var_TEXCOORD5 = float4(_293.x, _293.y, _293.z, float4(0.0).w);
    return out;
}

