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
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> specularTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> normalsFittingTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    int2 _121 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_96[_121.y & 3][_121.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _141 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _142 = float3(_141.y, _141.x, _102.z);
    float2 _143 = _141.yx;
    _142.z = sqrt(fast::clamp(1.0 + dot(_143, -_143), 0.0, 1.0));
    float4 _172 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    int _182 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _184 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _142) * 0.5) + float3(0.5);
    float4 _185 = float4(_184.x, _184.y, _184.z, float4(0.0).w);
    _185.w = 0.0;
    float3 _192 = fast::normalize(((_185.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _193 = abs(_192);
    float _194 = _193.z;
    float _196 = _193.y;
    float _198 = precise::max(_194, precise::max(_193.x, _196));
    float2 _207 = select(_193.xy, select(_193.xz, _193.yz, bool2(_196 < _198)), bool2(_194 < _198));
    float2 _213 = select(_207, _207.yx, bool2(_207.x < _207.y));
    float _214 = _213.x;
    float3 _230 = (((_192 / float3(_198)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_214, _213.y / _214, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _231 = float4(_230.x, _230.y, _230.z, _185.w);
    float3 _232 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _233 = float4(_232.x, _232.y, _232.z, float4(0.0).w);
    _233.w = 0.0;
    float4 _235;
    _235.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _236 = sqrt(PER_MATERIAL.MatSpecColor.xyz * _172.xyz);
    float3 _244 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _236), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _236) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _236) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _245 = float4(_235.x, _244.x, _244.y, _244.z);
    float4 _262;
    float4 _263;
    float4 _264;
    if (_182 == 1)
    {
        float4 _259 = _233;
        _259.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _260 = _231;
        _260.w = 0.0;
        _262 = _259;
        _263 = float4(_245.x, _245.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _264 = _260;
    }
    else
    {
        float4 _254;
        if (_182 == 2)
        {
            float4 _253 = _245;
            _253.z = 0.4980392158031463623046875;
            _254 = _253;
        }
        else
        {
            _254 = _245;
        }
        _262 = _233;
        _263 = _254;
        _264 = _231;
    }
    float4 _270 = _264;
    _270.w = (float(_182) + (_264.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _270;
    out.out_var_SV_Target1 = _262;
    out.out_var_SV_Target2 = _263;
    return out;
}

