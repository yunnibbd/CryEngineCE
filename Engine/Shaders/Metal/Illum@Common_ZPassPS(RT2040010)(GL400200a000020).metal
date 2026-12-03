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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _140 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _142 = float(_140.x);
    float _144 = float(_140.y);
    float3 _151 = float3((float2(1.0) / float2(_142, _144)) * precise::min(_142, _144), 1.0);
    float3x3 _152 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _156 = -fast::normalize((in.in_var_TEXCOORD4 * _152) * _151);
    float _157 = -PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z;
    float3 _162;
    _162 = float3(in.in_var_TEXCOORD0.xy, 0.0);
    for (int _165 = 0; _165 < 2; )
    {
        float2 _174 = normalsTex.sample(ssMaterialAnisoHigh, _162.xy).yx;
        _162 += (_156 * (((PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.y * (heightTex.sample(ssMaterialTrilinear, _162.xy).x + _157)) - _162.z) * sqrt(fast::clamp(1.0 + dot(_174, -_174), 0.0, 1.0))));
        _165++;
        continue;
    }
    int2 _194 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_109[_194.y & 3][_194.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _214 = normalsTex.sample(ssMaterialAnisoHigh, _162.xy);
    float3 _215 = float3(_214.y, _214.x, _115.z);
    float2 _216 = _214.yx;
    _215.z = sqrt(fast::clamp(1.0 + dot(_216, -_216), 0.0, 1.0));
    float2 _260 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _152) * _151).xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.y;
    float4 _264 = heightTex.sample(ssMaterialTrilinear, _162.xy);
    float _265 = _264.x;
    float4 _271 = heightTex.sample(ssMaterialTrilinear, (_162.xy + (_260 * 1.0)));
    float4 _279 = heightTex.sample(ssMaterialTrilinear, (_162.xy + (_260 * 0.66600000858306884765625)));
    float4 _287 = heightTex.sample(ssMaterialTrilinear, (_162.xy + (_260 * 0.333000004291534423828125)));
    int _294 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _296 = (fast::normalize(_152 * _215) * 0.5) + float3(0.5);
    float4 _297 = float4(_296.x, _296.y, _296.z, float4(0.0).w);
    _297.w = 0.0;
    float3 _304 = fast::normalize(((_297.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _305 = abs(_304);
    float _306 = _305.z;
    float _308 = _305.y;
    float _310 = precise::max(_306, precise::max(_305.x, _308));
    float2 _319 = select(_305.xy, select(_305.xz, _305.yz, bool2(_308 < _310)), bool2(_306 < _310));
    float2 _325 = select(_319, _319.yx, bool2(_319.x < _319.y));
    float _326 = _325.x;
    float3 _342 = (((_304 / float3(_310)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_326, _325.y / _326, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _343 = float4(_342.x, _342.y, _342.z, _297.w);
    float3 _344 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _162.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _345 = float4(_344.x, _344.y, _344.z, float4(0.0).w);
    _345.w = 0.0;
    float4 _347;
    _347.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _162.xy).x;
    float3 _348 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _356 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _348), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _348) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _348) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _357 = float4(_347.x, _356.x, _356.y, _356.z);
    float4 _376;
    float4 _377;
    float4 _378;
    if (_294 == 1)
    {
        float4 _373 = _345;
        _373.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _374 = _343;
        _374.w = 0.0;
        _376 = _373;
        _377 = float4(_357.x, _357.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _378 = _374;
    }
    else
    {
        float4 _368;
        if (_294 == 2)
        {
            float4 _367 = _357;
            _367.z = (fast::clamp((precise::max(precise::max(precise::max(_265, _271.x), _279.x), _287.x) - _265) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _368 = _367;
        }
        else
        {
            _368 = _357;
        }
        _376 = _345;
        _377 = _368;
        _378 = _343;
    }
    float4 _384 = _378;
    _384.w = (float(_294) + (_378.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _384;
    out.out_var_SV_Target1 = _376;
    out.out_var_SV_Target2 = _377;
    return out;
}

