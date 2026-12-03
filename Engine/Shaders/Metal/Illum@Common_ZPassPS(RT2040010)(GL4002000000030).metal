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
    char _m4_pad[64];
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
    float4 _140 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _146 = fast::clamp(powr((in.in_var_COLOR0.w * _140.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    int2 _150 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_101[_150.y & 3][_150.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _169 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _170 = float3(_169.y, _169.x, _108.z);
    float2 _171 = _169.yx;
    _170.z = sqrt(fast::clamp(1.0 + dot(_171, -_171), 0.0, 1.0));
    float2 _179 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _182 = Bump2Tex.sample(ssMaterialAnisoHigh, _179);
    float3 _183 = float3(_182.y, _182.x, _108.z);
    float2 _184 = _182.yx;
    _183.z = sqrt(fast::clamp(1.0 + dot(_184, -_184), 0.0, 1.0));
    float3 _191 = float3(_146);
    int _237 = int(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y != 0.0);
    float3 _239 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * mix(_170, _183, _191)) * 0.5) + float3(0.5);
    float4 _240 = float4(_239.x, _239.y, _239.z, float4(0.0).w);
    _240.w = 0.0;
    float3 _247 = fast::normalize(((_240.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _248 = abs(_247);
    float _249 = _248.z;
    float _251 = _248.y;
    float _253 = precise::max(_249, precise::max(_248.x, _251));
    float2 _262 = select(_248.xy, select(_248.xz, _248.yz, bool2(_251 < _253)), bool2(_249 < _253));
    float2 _268 = select(_262, _262.yx, bool2(_262.x < _262.y));
    float _269 = _268.x;
    float3 _285 = (((_247 / float3(_253)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_269, _268.y / _269, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _286 = float4(_285.x, _285.y, _285.z, _240.w);
    float3 _287 = sqrt((mix(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _179).xyz, _191) * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _288 = float4(_287.x, _287.y, _287.z, float4(0.0).w);
    _288.w = 0.0;
    float4 _290;
    _290.x = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _179).x, _146);
    float3 _291 = sqrt(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _191));
    float3 _299 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _291), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _291) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _291) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _300 = float4(_290.x, _299.x, _299.y, _299.z);
    float4 _317;
    float4 _318;
    float4 _319;
    if (_237 == 1)
    {
        float4 _314 = _288;
        _314.w = (fract(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _315 = _286;
        _315.w = 0.0;
        _317 = _314;
        _318 = float4(_300.x, _300.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _319 = _315;
    }
    else
    {
        float4 _309;
        if (_237 == 2)
        {
            float4 _308 = _300;
            _308.z = 0.4980392158031463623046875;
            _309 = _308;
        }
        else
        {
            _309 = _300;
        }
        _317 = _288;
        _318 = _309;
        _319 = _286;
    }
    float4 _325 = _319;
    _325.w = (float(_237) + (_319.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _325;
    out.out_var_SV_Target1 = _317;
    out.out_var_SV_Target2 = _318;
    return out;
}

