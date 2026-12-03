#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>
#include <metal_atomic>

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
    char _m0_pad[576];
    float4 CM_DetailTilingAndAlphaRef;
    char _m1_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float _0EmittanceMapGamma_1_2_3;
    char _m3_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m4_pad[32];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
};

struct type_CBPerPassCustom
{
    float4 CP_Custom_ViewMode;
};

struct type_RWStructuredBuffer_uint
{
    uint _m0[1];
};

struct Common_DebugPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Common_DebugPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment Common_DebugPassPS_out Common_DebugPassPS(Common_DebugPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerPassCustom& CBPerPassCustom [[buffer(1)]], device type_RWStructuredBuffer_uint& CounterTarget [[buffer(2)]], device type_RWStructuredBuffer_uint& DepthTarget [[buffer(3)]], device type_RWStructuredBuffer_uint& StatsTarget [[buffer(4)]], device type_RWStructuredBuffer_uint& HistogramTarget [[buffer(5)]], texture2d<float> texelPerMeterTex [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], sampler ssMaterialBilinearClamp [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], uint gl_SampleMaskIn [[sample_mask]])
{
    Common_DebugPassPS_out out = {};
    float4 _90 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    bool _95 = (_90.w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0;
    float4 _407;
    if (CBPerPassCustom.CP_Custom_ViewMode.x == 0.0)
    {
        _407 = mix(float4(0.0, 0.699999988079071044921875, 0.89999997615814208984375, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(gl_FragCoord.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    }
    else
    {
        float4 _406;
        if (CBPerPassCustom.CP_Custom_ViewMode.x == 1.0)
        {
            uint2 _113 = uint2(diffuseTex.get_width(), diffuseTex.get_height());
            float _115 = float(_113.x);
            float _117 = float(_113.y);
            float2 _141 = fract((in.in_var_TEXCOORD0.xy * float2(_115, _117)) * float2(0.0625));
            bool _145 = _141.y < 0.5;
            _406 = float4((float3((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy) * 9.9999997473787516355514526367188e-05).xyz) + float3(texelPerMeterTex.sample(ssMaterialBilinearClamp, float2(precise::max((((length(dfdx(in.in_var_TEXCOORD0.xy)) / length(dfdx(in.in_var_TEXCOORD1.xyz))) * _115) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y, (((length(dfdy(in.in_var_TEXCOORD0.xy)) / length(dfdy(in.in_var_TEXCOORD1.xyz))) * _117) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y), 0.0)).xyz)) * ((_141.x < 0.5) ? (_145 ? 0.89999997615814208984375 : 1.0) : (_145 ? 1.0 : 0.89999997615814208984375)), 1.0);
        }
        else
        {
            bool _173 = CBPerPassCustom.CP_Custom_ViewMode.x == 2.0;
            if (_173)
            {
                uint _178 = as_type<uint>(gl_FragCoord.z);
                uint _187 = uint((gl_FragCoord.y * CBPerPassCustom.CP_Custom_ViewMode.z) + gl_FragCoord.x);
                bool _193 = CBPerPassCustom.CP_Custom_ViewMode.y == 3.0;
                bool _195 = CBPerPassCustom.CP_Custom_ViewMode.y == 6.0;
                uint _199 = uint(_193 || _195);
                uint _201 = (_95 || false) ? 0u : uint((((CBPerPassCustom.CP_Custom_ViewMode.y == 2.0) || (CBPerPassCustom.CP_Custom_ViewMode.y == 5.0)) || _193) || _195);
                if (CBPerPassCustom.CP_Custom_ViewMode.y < 4.0)
                {
                    bool _206 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                    uint _220;
                    if (_206 && true)
                    {
                        uint _211 = DepthTarget._m0[_187];
                        uint _216;
                        if (_201 != 0u)
                        {
                            uint _215 = atomic_fetch_max_explicit((device atomic_uint*)&DepthTarget._m0[_187], _178, memory_order_relaxed);
                            _216 = _215;
                        }
                        else
                        {
                            _216 = _211;
                        }
                        _220 = uint(_178 >= _216) ^ _199;
                    }
                    else
                    {
                        _220 = 1u;
                    }
                    if (_206 && (_220 != 0u))
                    {
                        uint _226 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_187], 1u, memory_order_relaxed);
                        if (_226 < 255u)
                        {
                            uint _231 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_226], 4294967295u, memory_order_relaxed);
                            uint _234 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_226 + 1u], 1u, memory_order_relaxed);
                        }
                    }
                }
                else
                {
                    if (CBPerPassCustom.CP_Custom_ViewMode.y < 7.0)
                    {
                        float _238 = float((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0]);
                        float _239 = dfdx(_238);
                        int _240 = int(_239);
                        uint _243 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_240));
                        float _244 = dfdy(_238);
                        int _245 = int(_244);
                        uint _248 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_245));
                        float _250 = dfdx(float(_248));
                        int _251 = int(_250);
                        int3 _252 = int3(_240, _245, _251);
                        uint _255 = _248 ^ uint(abs(_251));
                        int3 _263;
                        if (_243 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_240)))
                        {
                            int3 _262 = _252;
                            _262.x = -_240;
                            _263 = _262;
                        }
                        else
                        {
                            _263 = _252;
                        }
                        int3 _272;
                        if (_248 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_263.y)))
                        {
                            int3 _271 = _263;
                            _271.y = -_263.y;
                            _272 = _271;
                        }
                        else
                        {
                            _272 = _263;
                        }
                        int3 _281;
                        if (_255 != (_248 * uint(_272.z)))
                        {
                            int3 _280 = _272;
                            _280.z = -_272.z;
                            _281 = _280;
                        }
                        else
                        {
                            _281 = _272;
                        }
                        float _282 = float(_178);
                        float _284 = float(_281.x);
                        float _285 = dfdx(_282);
                        float _290 = float(_281.y);
                        float _291 = dfdy(_282);
                        uint _294 = uint(_282 + (_290 * _291));
                        float _295 = float(_294);
                        float _298 = dfdx(_295);
                        bool _302 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                        uint _332;
                        if (_302 && true)
                        {
                            uint _307 = DepthTarget._m0[_187];
                            uint _311 = DepthTarget._m0[_187 + uint(_281.x)];
                            float _314 = float(_187) + (CBPerPassCustom.CP_Custom_ViewMode.z * _290);
                            uint _317 = DepthTarget._m0[uint(_314)];
                            uint _321 = DepthTarget._m0[uint(_314 + _284)];
                            if (_201 != 0u)
                            {
                                uint _326 = atomic_fetch_max_explicit((device atomic_uint*)&DepthTarget._m0[_187], _178, memory_order_relaxed);
                            }
                            _332 = uint(any(uint4(_178, uint(_282 + (_284 * _285)), _294, uint(_295 + (float(_281.z) * _298))) >= uint4(_307, _311, _317, _321))) ^ _199;
                        }
                        else
                        {
                            _332 = 1u;
                        }
                        if (_302 && (_332 != 0u))
                        {
                            uint _342 = atomic_fetch_add_explicit((device atomic_uint*)&StatsTarget._m0[((((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] + _243) + _248) + _255) - 1u], 1u, memory_order_relaxed);
                            uint _344 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_187], 1u, memory_order_relaxed);
                            if (_344 < 255u)
                            {
                                uint _349 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_344], 4294967295u, memory_order_relaxed);
                                uint _352 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_344 + 1u], 1u, memory_order_relaxed);
                            }
                            bool _354 = !(_243 != 0u);
                            if (_354)
                            {
                                uint _360 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_187 + uint(_281.x)], 1u, memory_order_relaxed);
                                if (_360 < 255u)
                                {
                                    uint _365 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_360], 4294967295u, memory_order_relaxed);
                                    uint _368 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_360 + 1u], 1u, memory_order_relaxed);
                                }
                            }
                            if ((!(_248 != 0u)) && (!(_255 != 0u)))
                            {
                                float _378 = float(_187) + (CBPerPassCustom.CP_Custom_ViewMode.z * _290);
                                uint _381 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[uint(_378)], 1u, memory_order_relaxed);
                                if (_381 < 255u)
                                {
                                    uint _386 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_381], 4294967295u, memory_order_relaxed);
                                    uint _389 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_381 + 1u], 1u, memory_order_relaxed);
                                }
                                if (_354)
                                {
                                    uint _395 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[uint(_378 + _284)], 1u, memory_order_relaxed);
                                    if (_395 < 255u)
                                    {
                                        uint _400 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_395], 4294967295u, memory_order_relaxed);
                                        uint _403 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_395 + 1u], 1u, memory_order_relaxed);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            _406 = select(float4(0.0), float4(0.0), bool4(_173));
        }
        _407 = _406;
    }
    if (float((_95 || false) ? (-1) : 1) < 0.0)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = _407;
    return out;
}

