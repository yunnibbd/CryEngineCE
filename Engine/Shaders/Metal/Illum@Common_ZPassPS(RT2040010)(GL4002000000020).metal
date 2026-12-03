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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

constant float3 _102 = {};
constant float4 _104 = {};

constant spvUnsafeArray<float, 4> _92 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _93 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _94 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _95 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _96 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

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
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    int2 _122 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_96[_122.y & 3][_122.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _142 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _143 = float3(_142.y, _142.x, _102.z);
    float2 _144 = _142.yx;
    _143.z = sqrt(fast::clamp(1.0 + dot(_144, -_144), 0.0, 1.0));
    int _179 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _181 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _143) * 0.5) + float3(0.5);
    float4 _182 = float4(_181.x, _181.y, _181.z, float4(0.0).w);
    _182.w = 0.0;
    float3 _189 = fast::normalize(((_182.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _190 = abs(_189);
    float _191 = _190.z;
    float _193 = _190.y;
    float _195 = precise::max(_191, precise::max(_190.x, _193));
    float2 _204 = select(_190.xy, select(_190.xz, _190.yz, bool2(_193 < _195)), bool2(_191 < _195));
    float2 _210 = select(_204, _204.yx, bool2(_204.x < _204.y));
    float _211 = _210.x;
    float3 _227 = (((_189 / float3(_195)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_211, _210.y / _211, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _228 = float4(_227.x, _227.y, _227.z, _182.w);
    float3 _229 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _230 = float4(_229.x, _229.y, _229.z, float4(0.0).w);
    _230.w = 0.0;
    float4 _232;
    _232.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _233 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _241 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _233), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _233) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _233) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _242 = float4(_232.x, _241.x, _241.y, _241.z);
    float4 _259;
    float4 _260;
    float4 _261;
    if (_179 == 1)
    {
        float4 _256 = _230;
        _256.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _257 = _228;
        _257.w = 0.0;
        _259 = _256;
        _260 = float4(_242.x, _242.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _261 = _257;
    }
    else
    {
        float4 _251;
        if (_179 == 2)
        {
            float4 _250 = _242;
            _250.z = 0.4980392158031463623046875;
            _251 = _250;
        }
        else
        {
            _251 = _242;
        }
        _259 = _230;
        _260 = _251;
        _261 = _228;
    }
    float4 _267 = _261;
    _267.w = (float(_179) + (_261.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _267;
    out.out_var_SV_Target1 = _259;
    out.out_var_SV_Target2 = _260;
    return out;
}

