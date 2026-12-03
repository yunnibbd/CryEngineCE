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

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float3 _0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[64];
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

constant float3 _109 = {};

constant spvUnsafeArray<float, 4> _101 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _102 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _103 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _104 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _105 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_COLOR0 [[user(locn4)]];
    float3 in_var_TEXCOORD4 [[user(locn5)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], texture2d<float> heightTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _130 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _132 = float(_130.x);
    float _134 = float(_130.y);
    float3x3 _142 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _146 = -fast::normalize((in.in_var_TEXCOORD4 * _142) * float3((float2(1.0) / float2(_132, _134)) * precise::min(_132, _134), 1.0));
    float _147 = -PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z;
    float3 _152;
    _152 = float3(in.in_var_TEXCOORD0.xy, 0.0);
    for (int _155 = 0; _155 < 2; )
    {
        float2 _164 = normalsTex.sample(ssMaterialAnisoHigh, _152.xy).yx;
        _152 += (_146 * (((PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.y * (heightTex.sample(ssMaterialTrilinear, _152.xy).x + _147)) - _152.z) * sqrt(fast::clamp(1.0 + dot(_164, -_164), 0.0, 1.0))));
        _155++;
        continue;
    }
    int2 _184 = int2(gl_FragCoord.xy);
    int _185 = _184.y;
    int _187 = _184.x;
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_105[_185 & 3][_187 & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _204 = normalsTex.sample(ssMaterialAnisoHigh, _152.xy);
    float3 _205 = float3(_204.y, _204.x, _109.z);
    float2 _206 = _204.yx;
    _205.z = sqrt(fast::clamp(1.0 + dot(_206, -_206), 0.0, 1.0));
    float3 _246 = fast::normalize(_142 * _205) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _253 = (_246.xy * rsqrt((8.0 * _246.z) + 8.0)) + float2(0.5);
    bool _256 = (_187 & 1) == (_185 & 1);
    float3 _257 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _152.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float3 _265 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _257), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _257) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _257) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _269 = select(_265.xz, _265.xy, bool2(_256));
    float4 _270 = float4(_269.x, _269.y, float4(0.0).z, float4(0.0).w);
    _270.z = _256 ? (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _152.xy).x) : _253.x;
    _270.w = _256 ? dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _253.y;
    out.out_var_SV_Target0 = _270;
    return out;
}

