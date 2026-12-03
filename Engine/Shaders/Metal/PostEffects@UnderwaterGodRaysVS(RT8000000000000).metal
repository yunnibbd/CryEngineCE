#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 CausticSmoothSunDir;
    float4 PB_GodRaysParamsVS;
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

constant float4 _56 = {};

struct UnderwaterGodRaysVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 gl_Position [[position]];
};

vertex UnderwaterGodRaysVS_out UnderwaterGodRaysVS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], uint gl_VertexIndex [[vertex_id]])
{
    UnderwaterGodRaysVS_out out = {};
    float _64 = float((gl_VertexIndex << 1u) & 2u);
    bool _66 = gl_VertexIndex == 0u;
    float2 _74 = float4(float2(_64 * 2.0, _66 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0).xy * 1.2000000476837158203125;
    float4 _75 = float4(_74.x, _74.y, _56.z, _56.w);
    _75.w = 1.0;
    _75.z = 0.89999997615814208984375 - (0.87999999523162841796875 * fast::clamp(PER_BATCH.PB_GodRaysParamsVS.z * PER_BATCH.PB_GodRaysParamsVS.w, 0.0, 1.0));
    float4 _88 = _75 * CBPerViewGlobal.CV_InvViewProj;
    float4 _91 = _88 / float4(_88.w);
    float2 _96 = float2(_64, _66 ? 2.0 : 0.0);
    float3 _101 = float3(_91.xyz);
    float4 _102 = float4(_101.x, _101.y, _101.z, float4(0.0).w);
    _102.w = 1.0;
    float3 _108 = fast::normalize(cross(float3(0.0, 0.0, 1.0), PER_BATCH.CausticSmoothSunDir.xyz));
    float2 _115 = (_102.xyz * float3x3(_108, fast::normalize(cross(PER_BATCH.CausticSmoothSunDir.xyz, _108)), PER_BATCH.CausticSmoothSunDir.xyz)).xy * 0.5;
    float2 _117 = (_115 * 2.0) * 0.00999999977648258209228515625;
    float2 _123 = (_117 * 0.01200000010430812835693359375) + float2(CBPerViewGlobal.CV_AnimGenParams.w * 0.0599999986588954925537109375);
    float2 _127 = (_117 * 0.00999999977648258209228515625) + float2(CBPerViewGlobal.CV_AnimGenParams.w * 0.0500000007450580596923828125);
    float2 _129 = _115 * 0.00999999977648258209228515625;
    float2 _133 = float2(CBPerViewGlobal.CV_AnimGenParams.w * 0.100000001490116119384765625);
    float2 _134 = ((_129 * 0.5) * 2.0) + _133;
    float2 _136 = _115.yx * 0.00999999977648258209228515625;
    float2 _140 = float2(CBPerViewGlobal.CV_AnimGenParams.w * 0.10999999940395355224609375);
    float2 _141 = ((_136 * 0.5) * 2.0) - _140;
    float2 _145 = ((_129 * 2.0) * 2.0) + _133;
    float2 _148 = ((_136 * 2.0) * 2.0) - _140;
    out.gl_Position = _91 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = float4(_96.x, _96.y, float4(0.0).z, float4(0.0).w);
    out.out_var_TEXCOORD1 = float4(_123.x, _123.y, _127.y, _127.x);
    out.out_var_TEXCOORD2 = float4(_134.x, _134.y, _141.y, _141.x);
    out.out_var_TEXCOORD3 = float4(_145.x, _145.y, _148.y, _148.x);
    out.out_var_TEXCOORD4 = _102;
    return out;
}

