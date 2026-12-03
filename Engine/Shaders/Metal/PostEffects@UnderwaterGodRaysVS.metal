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
    float _63 = float((gl_VertexIndex << 1u) & 2u);
    bool _65 = gl_VertexIndex == 0u;
    float2 _73 = float4(float2(_63 * 2.0, _65 ? (-4.0) : 0.0) + float2(-1.0, 1.0), 0.0, 1.0).xy * 1.2000000476837158203125;
    float4 _74 = float4(_73.x, _73.y, _56.z, _56.w);
    _74.z = 0.100000001490116119384765625 + (0.87999999523162841796875 * fast::clamp(PER_BATCH.PB_GodRaysParamsVS.z * PER_BATCH.PB_GodRaysParamsVS.w, 0.0, 1.0));
    _74.w = 1.0;
    float4 _87 = _74 * CBPerViewGlobal.CV_InvViewProj;
    float4 _90 = _87 / float4(_87.w);
    float2 _95 = float2(_63, _65 ? 2.0 : 0.0);
    float3 _100 = float3(_90.xyz);
    float4 _101 = float4(_100.x, _100.y, _100.z, float4(0.0).w);
    _101.w = 1.0;
    float3 _107 = fast::normalize(cross(float3(0.0, 0.0, 1.0), PER_BATCH.CausticSmoothSunDir.xyz));
    float2 _114 = (_101.xyz * float3x3(_107, fast::normalize(cross(PER_BATCH.CausticSmoothSunDir.xyz, _107)), PER_BATCH.CausticSmoothSunDir.xyz)).xy * 0.5;
    float2 _116 = (_114 * 2.0) * 0.00999999977648258209228515625;
    float2 _122 = (_116 * 0.01200000010430812835693359375) + float2(CBPerViewGlobal.CV_AnimGenParams.w * 0.0599999986588954925537109375);
    float2 _126 = (_116 * 0.00999999977648258209228515625) + float2(CBPerViewGlobal.CV_AnimGenParams.w * 0.0500000007450580596923828125);
    float2 _128 = _114 * 0.00999999977648258209228515625;
    float2 _132 = float2(CBPerViewGlobal.CV_AnimGenParams.w * 0.100000001490116119384765625);
    float2 _133 = ((_128 * 0.5) * 2.0) + _132;
    float2 _135 = _114.yx * 0.00999999977648258209228515625;
    float2 _139 = float2(CBPerViewGlobal.CV_AnimGenParams.w * 0.10999999940395355224609375);
    float2 _140 = ((_135 * 0.5) * 2.0) - _139;
    float2 _144 = ((_128 * 2.0) * 2.0) + _132;
    float2 _147 = ((_135 * 2.0) * 2.0) - _139;
    out.gl_Position = _90 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = float4(_95.x, _95.y, float4(0.0).z, float4(0.0).w);
    out.out_var_TEXCOORD1 = float4(_122.x, _122.y, _126.y, _126.x);
    out.out_var_TEXCOORD2 = float4(_133.x, _133.y, _140.y, _140.x);
    out.out_var_TEXCOORD3 = float4(_144.x, _144.y, _147.y, _147.x);
    out.out_var_TEXCOORD4 = _101;
    return out;
}

