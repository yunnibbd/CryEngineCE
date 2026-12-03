#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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

constant float _76 = {};
constant float4 _77 = {};

struct IlluminationVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 gl_Position [[position]];
};

struct IlluminationVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BITANGENT [[attribute(4)]];
};

vertex IlluminationVS_out IlluminationVS(IlluminationVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> windGridTex [[texture(0)]], sampler ssMaterialBilinearClamp [[sampler(0)]])
{
    IlluminationVS_out out = {};
    float4 _81 = in.in_var_TANGENT;
    float4 _82 = in.in_var_BITANGENT;
    float4 _86 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _92 = _81;
    _92.x = _81.x + 9.9999999747524270787835121154785e-07;
    _82.x = _82.x - 9.9999999747524270787835121154785e-07;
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
    float2 _133 = (float3(_112, _117, _76) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _76)).xy;
    float _137 = (0.4000000059604644775390625 / (CBPerDraw.CD_CustomData.x + 1.0)) + 0.20000000298023223876953125;
    float4 _153 = windGridTex.sample(ssMaterialBilinearClamp, float4((_133 - CBPerViewGlobal.CV_WindGridOffset.xy) * CBPerViewGlobal.CV_WindGridOffset.zw, 0.0, 0.0).xy, level(0.0));
    float2 _154 = _153.xy;
    float _155 = _153.x;
    float _157 = _153.y;
    float2 _170 = ((sin(((float2(_137, _137 * 1.125) * CBPerViewGlobal.CV_AnimGenParams.z) + (_133 * 0.125)) * 3.141592502593994140625) * float2((_155 * 0.008000000379979610443115234375) + (_157 * 0.00200000009499490261077880859375), (_157 * 0.008000000379979610443115234375) - (_155 * 0.00200000009499490261077880859375))) * 50.0) + _154;
    float4 _171 = float4(_170.x, _170.y, _77.z, _77.w);
    _171.z = length(_154) * 2.0;
    float3 _176 = _171.xyz * CBPerDraw.CD_CustomData.y;
    float3x3 _192 = float3x3(_104[0].xyz, _118[1].xyz, _123[2].xyz);
    float _200 = in.in_var_POSITION.z * _176.z;
    float2 _206 = _86.xy + (float2(((_192 * float3(_176.xy, 0.0)) * (1.0 / length(float3(CBPerDraw.CD_WorldMatrix[0].xyz)))).xy).xy * (_200 * _200));
    float3 _209 = fast::normalize(float3(_206.x, _206.y, _86.z)) * length(_86.xyz);
    float4 _211 = float4(_209.x, _209.y, _209.z, _86.w) * _123;
    float4 _212 = _211 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float3 _216 = fast::normalize(_82.xyz * _192);
    float4 _222 = float4(_211.x, _211.y, _211.z, float4(0.0).w);
    float2 _234 = (((_212.xy * float2(1.0, -1.0)) + _212.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _222.w = 1.0;
    out.gl_Position = _212;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_92.xyz * _192), _81.w);
    out.out_var_TEXCOORD2 = float4(_216.x, _216.y, _216.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _222;
    out.out_var_TEXCOORD4 = float4(_234.x, _234.y, _212.z, _212.w);
    return out;
}

