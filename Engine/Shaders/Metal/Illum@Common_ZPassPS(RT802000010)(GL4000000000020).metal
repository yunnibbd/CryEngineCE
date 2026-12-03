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
    float _0EmittanceMapGamma_1_2_3;
    char _m4_pad[88];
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

constant float3 _115 = {};
constant float4 _117 = {};

constant spvUnsafeArray<float, 4> _105 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _106 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _107 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _108 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _109 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
    float4 out_var_SV_Target3 [[color(3)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float3 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    int2 _135 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_109[_135.y & 3][_135.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _155 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _156 = float3(_155.y, _155.x, _115.z);
    float2 _157 = _155.yx;
    _156.z = sqrt(fast::clamp(1.0 + dot(_157, -_157), 0.0, 1.0));
    int _190 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _192 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _156) * 0.5) + float3(0.5);
    float4 _193 = float4(_192.x, _192.y, _192.z, float4(0.0).w);
    _193.w = 0.0;
    float3 _200 = fast::normalize(((_193.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _201 = abs(_200);
    float _202 = _201.z;
    float _204 = _201.y;
    float _206 = precise::max(_202, precise::max(_201.x, _204));
    float2 _215 = select(_201.xy, select(_201.xz, _201.yz, bool2(_204 < _206)), bool2(_202 < _206));
    float2 _221 = select(_215, _215.yx, bool2(_215.x < _215.y));
    _221.y = _221.y / _221.x;
    float4 _231 = normalsFittingTex.sample(ssPointClamp, _221);
    float3 _237 = (((_200 / float3(_206)).xyz * _231.w).xyz * 0.5) + float3(0.5);
    float4 _238 = float4(_237.x, _237.y, _237.z, _193.w);
    float3 _239 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _240 = float4(_239.x, _239.y, _239.z, float4(0.0).w);
    _240.w = 0.0;
    float4 _242;
    _242.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _243 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _251 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _243), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _243) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _243) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _252 = float4(_242.x, _251.x, _251.y, _251.z);
    float4 _269;
    float4 _270;
    float4 _271;
    if (_190 == 1)
    {
        float4 _266 = _240;
        _266.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _267 = _238;
        _267.w = 0.0;
        _269 = _266;
        _270 = float4(_252.x, _252.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _271 = _267;
    }
    else
    {
        float4 _261;
        if (_190 == 2)
        {
            float4 _260 = _252;
            _260.z = 0.4980392158031463623046875;
            _261 = _260;
        }
        else
        {
            _261 = _252;
        }
        _269 = _240;
        _270 = _261;
        _271 = _238;
    }
    float4 _277 = _271;
    _277.w = (float(_190) + (_271.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _289 = ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _277;
    out.out_var_SV_Target1 = _269;
    out.out_var_SV_Target2 = _270;
    out_var_SV_Target3 = ((sqrt(abs(_289)) * select(float2(-1.0), float2(1.0), _289 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

