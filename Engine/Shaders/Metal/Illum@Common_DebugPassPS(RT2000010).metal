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

struct type_CBPerPassCustom
{
    float4 CP_Custom_ViewMode;
};

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

struct type_RWStructuredBuffer_uint
{
    uint _m0[1];
};

constant spvUnsafeArray<float, 8> _115 = spvUnsafeArray<float, 8>({ 0.0, 0.5, 0.25, 0.75, 0.0625, 0.5625, 0.3125, 0.8125 });
constant spvUnsafeArray<float, 8> _116 = spvUnsafeArray<float, 8>({ 0.375, 0.875, 0.125, 0.625, 0.4375, 0.9375, 0.1875, 0.6875 });
constant spvUnsafeArray<float, 8> _117 = spvUnsafeArray<float, 8>({ 0.09375, 0.59375, 0.34375, 0.84375, 0.03125, 0.53125, 0.28125, 0.78125 });
constant spvUnsafeArray<float, 8> _118 = spvUnsafeArray<float, 8>({ 0.46875, 0.96875, 0.21875, 0.71875, 0.40625, 0.90625, 0.15625, 0.65625 });
constant spvUnsafeArray<spvUnsafeArray<float, 8>, 4> _119 = spvUnsafeArray<spvUnsafeArray<float, 8>, 4>({ spvUnsafeArray<float, 8>({ 0.0, 0.5, 0.25, 0.75, 0.0625, 0.5625, 0.3125, 0.8125 }), spvUnsafeArray<float, 8>({ 0.375, 0.875, 0.125, 0.625, 0.4375, 0.9375, 0.1875, 0.6875 }), spvUnsafeArray<float, 8>({ 0.09375, 0.59375, 0.34375, 0.84375, 0.03125, 0.53125, 0.28125, 0.78125 }), spvUnsafeArray<float, 8>({ 0.46875, 0.96875, 0.21875, 0.71875, 0.40625, 0.90625, 0.15625, 0.65625 }) });

struct Common_DebugPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Common_DebugPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment Common_DebugPassPS_out Common_DebugPassPS(Common_DebugPassPS_in in [[stage_in]], constant type_CBPerPassCustom& CBPerPassCustom [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], device type_RWStructuredBuffer_uint& CounterTarget [[buffer(2)]], device type_RWStructuredBuffer_uint& DepthTarget [[buffer(3)]], device type_RWStructuredBuffer_uint& StatsTarget [[buffer(4)]], device type_RWStructuredBuffer_uint& HistogramTarget [[buffer(5)]], texture2d<float> texelPerMeterTex [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], sampler ssMaterialBilinearClamp [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], uint gl_SampleMaskIn [[sample_mask]])
{
    Common_DebugPassPS_out out = {};
    int2 _134 = int2(gl_FragCoord.xy);
    float4 _458;
    if (CBPerPassCustom.CP_Custom_ViewMode.x == 0.0)
    {
        _458 = mix(float4(0.0, 0.699999988079071044921875, 0.89999997615814208984375, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(gl_FragCoord.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    }
    else
    {
        float4 _451;
        if (CBPerPassCustom.CP_Custom_ViewMode.x == 1.0)
        {
            uint2 _390 = uint2(diffuseTex.get_width(), diffuseTex.get_height());
            float _392 = float(_390.x);
            float _394 = float(_390.y);
            float2 _419 = fract((in.in_var_TEXCOORD0.xy * float2(_392, _394)) * float2(0.0625));
            bool _423 = _419.y < 0.5;
            _451 = float4((float3((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy) * 9.9999997473787516355514526367188e-05).xyz) + float3(texelPerMeterTex.sample(ssMaterialBilinearClamp, float2(precise::max((((length(dfdx(in.in_var_TEXCOORD0.xy)) / length(dfdx(in.in_var_TEXCOORD1.xyz))) * _392) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y, (((length(dfdy(in.in_var_TEXCOORD0.xy)) / length(dfdy(in.in_var_TEXCOORD1.xyz))) * _394) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y), 0.0)).xyz)) * ((_419.x < 0.5) ? (_423 ? 0.89999997615814208984375 : 1.0) : (_423 ? 1.0 : 0.89999997615814208984375)), 1.0);
        }
        else
        {
            bool _158 = CBPerPassCustom.CP_Custom_ViewMode.x == 2.0;
            if (_158)
            {
                uint _163 = as_type<uint>(gl_FragCoord.z);
                uint _172 = uint((gl_FragCoord.y * CBPerPassCustom.CP_Custom_ViewMode.z) + gl_FragCoord.x);
                bool _178 = CBPerPassCustom.CP_Custom_ViewMode.y == 3.0;
                bool _180 = CBPerPassCustom.CP_Custom_ViewMode.y == 6.0;
                uint _182 = uint((((CBPerPassCustom.CP_Custom_ViewMode.y == 2.0) || (CBPerPassCustom.CP_Custom_ViewMode.y == 5.0)) || _178) || _180);
                uint _184 = uint(_178 || _180);
                if (CBPerPassCustom.CP_Custom_ViewMode.y < 4.0)
                {
                    bool _358 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                    uint _372;
                    if (_358 && true)
                    {
                        uint _363 = DepthTarget._m0[_172];
                        uint _368;
                        if (_182 != 0u)
                        {
                            uint _367 = atomic_fetch_max_explicit((device atomic_uint*)&DepthTarget._m0[_172], _163, memory_order_relaxed);
                            _368 = _367;
                        }
                        else
                        {
                            _368 = _363;
                        }
                        _372 = uint(_163 >= _368) ^ _184;
                    }
                    else
                    {
                        _372 = 1u;
                    }
                    if (_358 && (_372 != 0u))
                    {
                        uint _378 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_172], 1u, memory_order_relaxed);
                        if (_378 < 255u)
                        {
                            uint _383 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_378], 4294967295u, memory_order_relaxed);
                            uint _386 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_378 + 1u], 1u, memory_order_relaxed);
                        }
                    }
                }
                else
                {
                    if (CBPerPassCustom.CP_Custom_ViewMode.y < 7.0)
                    {
                        float _192 = float((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0]);
                        float _193 = dfdx(_192);
                        int _194 = int(_193);
                        uint _197 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_194));
                        float _198 = dfdy(_192);
                        int _199 = int(_198);
                        uint _202 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_199));
                        float _204 = dfdx(float(_202));
                        int _205 = int(_204);
                        int3 _206 = int3(_194, _199, _205);
                        uint _209 = _202 ^ uint(abs(_205));
                        int3 _217;
                        if (_197 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_194)))
                        {
                            int3 _216 = _206;
                            _216.x = -_194;
                            _217 = _216;
                        }
                        else
                        {
                            _217 = _206;
                        }
                        int3 _226;
                        if (_202 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_217.y)))
                        {
                            int3 _225 = _217;
                            _225.y = -_217.y;
                            _226 = _225;
                        }
                        else
                        {
                            _226 = _217;
                        }
                        int3 _235;
                        if (_209 != (_202 * uint(_226.z)))
                        {
                            int3 _234 = _226;
                            _234.z = -_226.z;
                            _235 = _234;
                        }
                        else
                        {
                            _235 = _226;
                        }
                        float _236 = float(_163);
                        float _238 = float(_235.x);
                        float _239 = dfdx(_236);
                        float _244 = float(_235.y);
                        float _245 = dfdy(_236);
                        uint _248 = uint(_236 + (_244 * _245));
                        float _249 = float(_248);
                        float _252 = dfdx(_249);
                        bool _256 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                        uint _286;
                        if (_256 && true)
                        {
                            uint _261 = DepthTarget._m0[_172];
                            uint _265 = DepthTarget._m0[_172 + uint(_235.x)];
                            float _268 = float(_172) + (CBPerPassCustom.CP_Custom_ViewMode.z * _244);
                            uint _271 = DepthTarget._m0[uint(_268)];
                            uint _275 = DepthTarget._m0[uint(_268 + _238)];
                            if (_182 != 0u)
                            {
                                uint _280 = atomic_fetch_max_explicit((device atomic_uint*)&DepthTarget._m0[_172], _163, memory_order_relaxed);
                            }
                            _286 = uint(any(uint4(_163, uint(_236 + (_238 * _239)), _248, uint(_249 + (float(_235.z) * _252))) >= uint4(_261, _265, _271, _275))) ^ _184;
                        }
                        else
                        {
                            _286 = 1u;
                        }
                        if (_256 && (_286 != 0u))
                        {
                            uint _296 = atomic_fetch_add_explicit((device atomic_uint*)&StatsTarget._m0[((((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] + _197) + _202) + _209) - 1u], 1u, memory_order_relaxed);
                            uint _298 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_172], 1u, memory_order_relaxed);
                            if (_298 < 255u)
                            {
                                uint _303 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_298], 4294967295u, memory_order_relaxed);
                                uint _306 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_298 + 1u], 1u, memory_order_relaxed);
                            }
                            bool _308 = !(_197 != 0u);
                            if (_308)
                            {
                                uint _314 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_172 + uint(_235.x)], 1u, memory_order_relaxed);
                                if (_314 < 255u)
                                {
                                    uint _319 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_314], 4294967295u, memory_order_relaxed);
                                    uint _322 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_314 + 1u], 1u, memory_order_relaxed);
                                }
                            }
                            if ((!(_202 != 0u)) && (!(_209 != 0u)))
                            {
                                float _332 = float(_172) + (CBPerPassCustom.CP_Custom_ViewMode.z * _244);
                                uint _335 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[uint(_332)], 1u, memory_order_relaxed);
                                if (_335 < 255u)
                                {
                                    uint _340 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_335], 4294967295u, memory_order_relaxed);
                                    uint _343 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_335 + 1u], 1u, memory_order_relaxed);
                                }
                                if (_308)
                                {
                                    uint _349 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[uint(_332 + _238)], 1u, memory_order_relaxed);
                                    if (_349 < 255u)
                                    {
                                        uint _354 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_349], 4294967295u, memory_order_relaxed);
                                        uint _357 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_349 + 1u], 1u, memory_order_relaxed);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            _451 = select(float4(0.0), float4(0.0), bool4(_158));
        }
        _458 = _451;
    }
    if (float((false || ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_119[_134.y & 3][_134.x & 7] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)) ? (-1) : 1) < 0.0)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = _458;
    return out;
}

