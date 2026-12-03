#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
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

constant float _84 = {};

constant spvUnsafeArray<float, 8> _77 = spvUnsafeArray<float, 8>({ 0.0, 0.5, 0.25, 0.75, 0.0625, 0.5625, 0.3125, 0.8125 });
constant spvUnsafeArray<float, 8> _78 = spvUnsafeArray<float, 8>({ 0.375, 0.875, 0.125, 0.625, 0.4375, 0.9375, 0.1875, 0.6875 });
constant spvUnsafeArray<float, 8> _79 = spvUnsafeArray<float, 8>({ 0.09375, 0.59375, 0.34375, 0.84375, 0.03125, 0.53125, 0.28125, 0.78125 });
constant spvUnsafeArray<float, 8> _80 = spvUnsafeArray<float, 8>({ 0.46875, 0.96875, 0.21875, 0.71875, 0.40625, 0.90625, 0.15625, 0.65625 });
constant spvUnsafeArray<spvUnsafeArray<float, 8>, 4> _81 = spvUnsafeArray<spvUnsafeArray<float, 8>, 4>({ spvUnsafeArray<float, 8>({ 0.0, 0.5, 0.25, 0.75, 0.0625, 0.5625, 0.3125, 0.8125 }), spvUnsafeArray<float, 8>({ 0.375, 0.875, 0.125, 0.625, 0.4375, 0.9375, 0.1875, 0.6875 }), spvUnsafeArray<float, 8>({ 0.09375, 0.59375, 0.34375, 0.84375, 0.03125, 0.53125, 0.28125, 0.78125 }), spvUnsafeArray<float, 8>({ 0.46875, 0.96875, 0.21875, 0.71875, 0.40625, 0.90625, 0.15625, 0.65625 }) });

struct Common_DebugPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Common_DebugPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment Common_DebugPassPS_out Common_DebugPassPS(Common_DebugPassPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> linearDepthTex [[texture(0)]], float4 gl_FragCoord [[position]])
{
    Common_DebugPassPS_out out = {};
    int2 _91 = int2(gl_FragCoord.xy);
    int _94 = _91.x;
    if (float((false || ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_81[_91.y & 3][_94 & 7] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)) ? (-1) : 1) < 0.0)
    {
        discard_fragment();
    }
    float4 _113 = float4(_84, in.in_var_TEXCOORD0.y, 0.0, 0.0);
    uint _116 = as_type<uint>(CBPerDraw.CD_CustomData2.x);
    uint _132;
    if ((gl_FragCoord.w * CBPerViewGlobal.CV_NearFarClipDist.w) > (linearDepthTex.read(uint2(int3(_94, _91.y, 0).xy), 0).x * 1.00100004673004150390625))
    {
        _132 = _116 | 4u;
    }
    else
    {
        _132 = _116;
    }
    _113.x = as_type<float>(_132);
    out.out_var_SV_Target0 = _113;
    return out;
}

