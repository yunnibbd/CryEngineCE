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
    float _0EmittanceMapGamma_1_2_3;
    char _m5_pad[88];
    float2 _0_1SSSIndex_2_3;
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

constant float _74 = {};
constant float4 _75 = {};
constant float4 _76 = {};

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct Common_ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    Common_ZPassVS_out out = {};
    float4 _80 = in.in_var_TANGENT;
    float4 _81 = in.in_var_BITANGENT;
    float4 _85 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _91 = _80;
    _91.x = _80.x + 9.9999999747524270787835121154785e-07;
    _81.x = _81.x - 9.9999999747524270787835121154785e-07;
    float4x4 _106 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _106[0] = CBPerDraw.CD_WorldMatrix[0];
    _106[1] = CBPerDraw.CD_WorldMatrix[1];
    _106[2] = CBPerDraw.CD_WorldMatrix[2];
    float _114 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _106[0].w = _114;
    float _119 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _120 = _106;
    _120[1].w = _119;
    float4x4 _125 = _120;
    _125[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float2 _135 = (float3(_114, _119, _74) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _74)).xy;
    float _139 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _155 = windGridTex.sample(ssMaterialBilinearClamp, float4((_135 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _156 = _155.xy;
    float _157 = _155.x;
    float _159 = _155.y;
    float2 _172 = ((sin(((float2(_139, _139 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_135 * 0.125)) * 3.141592502593994140625) * float2((_157 * 0.008000000379979610443115234375) + (_159 * 0.00200000009499490261077880859375), (_159 * 0.008000000379979610443115234375) - (_157 * 0.00200000009499490261077880859375))) * 50.0) + _156;
    float4 _173 = float4(_172.x, _172.y, _75.z, _75.w);
    _173.z = length(_156) * 2.0;
    float3 _178 = _173.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _194 = float3x3(_106[0].xyz, _120[1].xyz, _125[2].xyz);
    float _202 = in.in_var_POSITION.z * _178.z;
    float2 _208 = _85.xy + (float2(((_194 * float3(_178.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_202 * _202));
    float3 _211 = fast::normalize(float3(_208.x, _208.y, _85.z)) * length(_85.xyz);
    float3 _216 = _81.xyz * _194;
    float3 _217 = (fast::normalize(cross(_91.xyz, _81.xyz)) * _80.w) * _194;
    float4 _220;
    _220.w = PER_MATERIAL.CM_DetailTilingAndAlphaRef.z;
    out.gl_Position = (float4(_211.x, _211.y, _211.z, _85.w) * _125) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_91.xyz * _194, _80.w);
    out.out_var_TEXCOORD2 = float4(_216.x, _216.y, _216.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_217.x, _217.y, _217.z, _220.w);
    return out;
}

