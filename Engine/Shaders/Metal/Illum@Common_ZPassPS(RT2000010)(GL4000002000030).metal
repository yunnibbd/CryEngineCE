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
    float2 _0EmittanceMapGamma_1ObmDisplacement_2_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[48];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
};

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

constant float3 _108 = {};
constant float4 _110 = {};

constant spvUnsafeArray<float, 4> _97 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _98 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _99 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _100 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _101 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> Bump2Tex [[texture(2)]], texture2d<float> normalsFittingTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> BlendTex [[texture(5)]], texture2d<float> smoothness2Tex [[texture(6)]], texture2d<float> diffuseTex [[texture(7)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _139 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _145 = fast::clamp(powr((in.in_var_COLOR0.w * _139.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    int2 _149 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_101[_149.y & 3][_149.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _168 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _169 = float3(_168.y, _168.x, _108.z);
    float2 _170 = _168.yx;
    _169.z = sqrt(fast::clamp(1.0 + dot(_170, -_170), 0.0, 1.0));
    float2 _178 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _181 = Bump2Tex.sample(ssMaterialAnisoHigh, _178);
    float3 _182 = float3(_181.y, _181.x, _108.z);
    float2 _183 = _181.yx;
    _182.z = sqrt(fast::clamp(1.0 + dot(_183, -_183), 0.0, 1.0));
    float3 _190 = float3(_145);
    int _234 = int(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y != 0.0);
    float3 _236 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * mix(_169, _182, _190)) * 0.5) + float3(0.5);
    float4 _237 = float4(_236.x, _236.y, _236.z, float4(0.0).w);
    _237.w = 0.0;
    float3 _244 = fast::normalize(((_237.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _245 = abs(_244);
    float _246 = _245.z;
    float _248 = _245.y;
    float _250 = precise::max(_246, precise::max(_245.x, _248));
    float2 _259 = select(_245.xy, select(_245.xz, _245.yz, bool2(_248 < _250)), bool2(_246 < _250));
    float2 _265 = select(_259, _259.yx, bool2(_259.x < _259.y));
    _265.y = _265.y / _265.x;
    float4 _275 = normalsFittingTex.sample(ssPointClamp, _265);
    float3 _281 = (((_244 / float3(_250)).xyz * _275.w).xyz * 0.5) + float3(0.5);
    float4 _282 = float4(_281.x, _281.y, _281.z, _237.w);
    float3 _283 = sqrt(mix(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _178).xyz, _190) * PER_MATERIAL.MatDifColor.xyz);
    float4 _284 = float4(_283.x, _283.y, _283.z, float4(0.0).w);
    _284.w = 0.0;
    float4 _286;
    _286.x = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _178).x, _145);
    float3 _287 = sqrt(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _190));
    float3 _295 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _287), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _287) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _287) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _296 = float4(_286.x, _295.x, _295.y, _295.z);
    float4 _313;
    float4 _314;
    float4 _315;
    if (_234 == 1)
    {
        float4 _310 = _284;
        _310.w = (fract(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _311 = _282;
        _311.w = 0.0;
        _313 = _310;
        _314 = float4(_296.x, _296.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _315 = _311;
    }
    else
    {
        float4 _305;
        if (_234 == 2)
        {
            float4 _304 = _296;
            _304.z = 0.4980392158031463623046875;
            _305 = _304;
        }
        else
        {
            _305 = _296;
        }
        _313 = _284;
        _314 = _305;
        _315 = _282;
    }
    float4 _321 = _315;
    _321.w = (float(_234) + (_315.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _321;
    out.out_var_SV_Target1 = _313;
    out.out_var_SV_Target2 = _314;
    return out;
}

