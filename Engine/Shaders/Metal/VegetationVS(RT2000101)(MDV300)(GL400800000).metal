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

constant float4 _94 = {};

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
    float4 _99 = in.in_var_TANGENT;
    float4 _100 = in.in_var_BITANGENT;
    float4 _104 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _110 = _99;
    _110.x = _99.x + 9.9999999747524270787835121154785e-07;
    _100.x = _100.x - 9.9999999747524270787835121154785e-07;
    float3 _119 = fast::normalize(cross(_110.xyz, _100.xyz)) * _99.w;
    float4x4 _125 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _125[0] = CBPerDraw.CD_WorldMatrix[0];
    _125[1] = CBPerDraw.CD_WorldMatrix[1];
    _125[2] = CBPerDraw.CD_WorldMatrix[2];
    float _133 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _125[0].w = _133;
    float _138 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _139 = _125;
    _139[1].w = _138;
    float _143 = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4x4 _144 = _139;
    _144[2].w = _143;
    float3 _146 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3 _147 = float3(_133, _138, _143) + _146;
    float2 _154 = _147.xy;
    float _158 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _174 = windGridTex.sample(ssMaterialBilinearClamp, float4((_154 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _175 = _174.xy;
    float _176 = _174.x;
    float _178 = _174.y;
    float2 _189 = sin(((float2(_158, _158 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_154 * 0.125)) * 3.141592502593994140625) * float2((_176 * 0.008000000379979610443115234375) + (_178 * 0.00200000009499490261077880859375), (_178 * 0.008000000379979610443115234375) - (_176 * 0.00200000009499490261077880859375));
    float2 _191 = (_189 * 50.0) + _175;
    float4 _192 = float4(_191.x, _191.y, _94.z, _94.w);
    _192.z = length(_175) * 2.0;
    float3 _200 = _192.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _222 = float3x3(_125[0].xyz, _139[1].xyz, _144[2].xyz);
    float3 _228 = _104.xyz;
    float _234 = in.in_var_COLOR.y + dot(_147, float3(2.0));
    float4 _251 = abs((fract(((((fract((float2(CBPerViewGlobal.CV_AnimGenParams.z) + float2(dot(_228, float3(_234)), _234)).xxyy * float4(1.97500002384185791015625, 0.7929999828338623046875, 0.375, 0.19300000369548797607421875)) * 2.0) - float4(1.0)) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.x) * (length(_189 + _175) * 0.300000011920928955078125)) + float4(0.5)) * 2.0) - float4(1.0));
    float3 _264 = _228 + ((_251.xz + _251.yw).xxy * float3(_119.xy * (in.in_var_COLOR.z * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.y), (1.0 - in.in_var_COLOR.x) * PER_MATERIAL._0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3.z));
    float _267 = _264.z * _200.z;
    float2 _273 = _264.xy + (float2(((_222 * float3(_200.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_267 * _267));
    float3 _276 = fast::normalize(float3(_273.x, _273.y, _264.z)) * length(_264);
    float4 _278 = float4(_276.x, _276.y, _276.z, _104.w) * _144;
    float4 _279 = _278 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float2 _291 = (((_279.xy * float2(1.0, -1.0)) + _279.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3 _296 = fast::normalize(_100.xyz * _222);
    float4 _306 = float4(_296.x, _296.y, _296.z, float4(0.0).w);
    float4 _311 = float4(0.0);
    _311.w = mix(1.0, in.in_var_COLOR.w, PER_MATERIAL._0VertexAlphaBlendFactor_1_2_3);
    _306.w = 1.0 + (precise::max(fast::clamp((abs(dot(fast::normalize((_278.xyz + _146).xyz), fast::normalize(_119 * _222))) * 4.0) + (-0.20000000298023223876953125), 0.0, 1.0), PER_MATERIAL._0CapOpacityFalloff_1_2_3) * (PER_MATERIAL.CM_DetailTilingAndAlphaRef.z - 1.0));
    out.gl_Position = _279;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_278.x, _278.y, _278.z, float4(0.0).w);
    out.out_var_TEXCOORD2 = float4(_291.x, _291.y, _279.z, _279.w);
    out.out_var_TEXCOORD3 = _311;
    out.out_var_TEXCOORD4 = float4(fast::normalize(_110.xyz * _222), _99.w);
    out.out_var_TEXCOORD5 = _306;
    return out;
}

