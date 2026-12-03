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

constant float3 _103 = {};
constant float4 _105 = {};

constant spvUnsafeArray<float, 4> _93 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _94 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _95 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _96 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _97 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> specularTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> normalsFittingTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    int2 _123 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_97[_123.y & 3][_123.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _143 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _144 = float3(_143.y, _143.x, _103.z);
    float2 _145 = _143.yx;
    _144.z = sqrt(fast::clamp(1.0 + dot(_145, -_145), 0.0, 1.0));
    float4 _174 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    int _186 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _188 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _144) * 0.5) + float3(0.5);
    float4 _189 = float4(_188.x, _188.y, _188.z, float4(0.0).w);
    _189.w = 0.0;
    float3 _196 = fast::normalize(((_189.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _197 = abs(_196);
    float _198 = _197.z;
    float _200 = _197.y;
    float _202 = precise::max(_198, precise::max(_197.x, _200));
    float2 _211 = select(_197.xy, select(_197.xz, _197.yz, bool2(_200 < _202)), bool2(_198 < _202));
    float2 _217 = select(_211, _211.yx, bool2(_211.x < _211.y));
    float _218 = _217.x;
    float3 _234 = (((_196 / float3(_202)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_218, _217.y / _218, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _235 = float4(_234.x, _234.y, _234.z, _189.w);
    float3 _236 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _237 = float4(_236.x, _236.y, _236.z, float4(0.0).w);
    _237.w = 0.0;
    float4 _239;
    _239.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _240 = sqrt(PER_MATERIAL.MatSpecColor.xyz * _174.xyz);
    float3 _248 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _240), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _240) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _240) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _249 = float4(_239.x, _248.x, _248.y, _248.z);
    float4 _266;
    float4 _267;
    float4 _268;
    if (_186 == 1)
    {
        float4 _263 = _237;
        _263.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _264 = _235;
        _264.w = 0.0;
        _266 = _263;
        _267 = float4(_249.x, _249.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _268 = _264;
    }
    else
    {
        float4 _258;
        if (_186 == 2)
        {
            float4 _257 = _249;
            _257.z = 0.4980392158031463623046875;
            _258 = _257;
        }
        else
        {
            _258 = _249;
        }
        _266 = _237;
        _267 = _258;
        _268 = _235;
    }
    float4 _274 = _268;
    _274.w = (float(_186) + (_268.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _274;
    out.out_var_SV_Target1 = _266;
    out.out_var_SV_Target2 = _267;
    return out;
}

