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
    float _0EmittanceMapGamma_1_2_3;
    char _m4_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m5_pad[32];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

struct IlluminationVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_COLOR0 [[user(locn5)]];
    float4 gl_Position [[position]];
};

struct IlluminationVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex IlluminationVS_out IlluminationVS(IlluminationVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    IlluminationVS_out out = {};
    float4 _87 = in.in_var_TANGENT;
    float4 _88 = in.in_var_BITANGENT;
    float4 _92 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _99 = _87;
    _99.x = _87.x + 9.9999999747524270787835121154785e-07;
    _88.x = _88.x - 9.9999999747524270787835121154785e-07;
    float4x4 _111 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _111[0] = CBPerDraw.CD_WorldMatrix[0];
    _111[1] = CBPerDraw.CD_WorldMatrix[1];
    _111[2] = CBPerDraw.CD_WorldMatrix[2];
    float _119 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _111[0].w = _119;
    float _124 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _125 = _111;
    _125[1].w = _124;
    float4x4 _130 = _125;
    _130[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _140 = (float3(_119, _124, _81) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _81)).xy;
    float _144 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _160 = windGridTex.sample(ssMaterialBilinearClamp, float4((_140 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _161 = _160.xy;
    float _162 = _160.x;
    float _164 = _160.y;
    float2 _177 = ((sin(((float2(_144, _144 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_140 * 0.125)) * 3.141592502593994140625) * float2((_162 * 0.008000000379979610443115234375) + (_164 * 0.00200000009499490261077880859375), (_164 * 0.008000000379979610443115234375) - (_162 * 0.00200000009499490261077880859375))) * 50.0) + _161;
    float4 _178 = float4(_177.x, _177.y, _82.z, _82.w);
    _178.z = length(_161) * 2.0;
    float3 _183 = _178.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _199 = float3x3(_111[0].xyz, _125[1].xyz, _130[2].xyz);
    float _207 = in.in_var_POSITION.z * _183.z;
    float2 _213 = _92.xy + (float2(((_199 * float3(_183.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_207 * _207));
    float3 _216 = fast::normalize(float3(_213.x, _213.y, _92.z)) * length(_92.xyz);
    float4 _218 = float4(_216.x, _216.y, _216.z, _92.w) * _130;
    float4 _219 = _218 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float3 _226 = fast::normalize(_88.xyz * _199);
    float4 _232 = float4(_218.x, _218.y, _218.z, float4(0.0).w);
    float2 _244 = (((_219.xy * float2(1.0, -1.0)) + _219.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _232.w = 1.0;
    out.gl_Position = _219;
    out.out_var_TEXCOORD0 = PER_MATERIAL.CM_MatrixTCM * float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_99.xyz * _199), _87.w);
    out.out_var_TEXCOORD2 = float4(_226.x, _226.y, _226.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _232;
    out.out_var_TEXCOORD4 = float4(_244.x, _244.y, _219.z, _219.w);
    out.out_var_COLOR0 = in.in_var_COLOR.zyxw;
    return out;
}

