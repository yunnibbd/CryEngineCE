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

fragment Common_DebugPassPS_out Common_DebugPassPS(Common_DebugPassPS_in in [[stage_in]], constant type_CBPerPassCustom& CBPerPassCustom [[buffer(0)]], device type_RWStructuredBuffer_uint& CounterTarget [[buffer(1)]], device type_RWStructuredBuffer_uint& DepthTarget [[buffer(2)]], device type_RWStructuredBuffer_uint& StatsTarget [[buffer(3)]], device type_RWStructuredBuffer_uint& HistogramTarget [[buffer(4)]], texture2d<float> texelPerMeterTex [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], sampler ssMaterialBilinearClamp [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], uint gl_SampleMaskIn [[sample_mask]])
{
    Common_DebugPassPS_out out = {};
    float4 _391;
    if (CBPerPassCustom.CP_Custom_ViewMode.x == 0.0)
    {
        _391 = mix(float4(0.0, 0.699999988079071044921875, 0.89999997615814208984375, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(gl_FragCoord.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    }
    else
    {
        float4 _390;
        if (CBPerPassCustom.CP_Custom_ViewMode.x == 1.0)
        {
            uint2 _98 = uint2(diffuseTex.get_width(), diffuseTex.get_height());
            float _100 = float(_98.x);
            float _102 = float(_98.y);
            float2 _127 = fract((in.in_var_TEXCOORD0.xy * float2(_100, _102)) * float2(0.0625));
            bool _131 = _127.y < 0.5;
            _390 = float4((float3((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy) * 9.9999997473787516355514526367188e-05).xyz) + float3(texelPerMeterTex.sample(ssMaterialBilinearClamp, float2(precise::max((((length(dfdx(in.in_var_TEXCOORD0.xy)) / length(dfdx(in.in_var_TEXCOORD1.xyz))) * _100) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y, (((length(dfdy(in.in_var_TEXCOORD0.xy)) / length(dfdy(in.in_var_TEXCOORD1.xyz))) * _102) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y), 0.0)).xyz)) * ((_127.x < 0.5) ? (_131 ? 0.89999997615814208984375 : 1.0) : (_131 ? 1.0 : 0.89999997615814208984375)), 1.0);
        }
        else
        {
            bool _159 = CBPerPassCustom.CP_Custom_ViewMode.x == 2.0;
            if (_159)
            {
                uint _164 = as_type<uint>(gl_FragCoord.z);
                uint _173 = uint((gl_FragCoord.y * CBPerPassCustom.CP_Custom_ViewMode.z) + gl_FragCoord.x);
                bool _179 = CBPerPassCustom.CP_Custom_ViewMode.y == 3.0;
                bool _181 = CBPerPassCustom.CP_Custom_ViewMode.y == 6.0;
                uint _183 = uint((((CBPerPassCustom.CP_Custom_ViewMode.y == 2.0) || (CBPerPassCustom.CP_Custom_ViewMode.y == 5.0)) || _179) || _181);
                uint _185 = uint(_179 || _181);
                if (CBPerPassCustom.CP_Custom_ViewMode.y < 4.0)
                {
                    bool _190 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                    uint _204;
                    if (_190 && true)
                    {
                        uint _195 = DepthTarget._m0[_173];
                        uint _200;
                        if (_183 != 0u)
                        {
                            uint _199 = atomic_fetch_max_explicit((device atomic_uint*)&DepthTarget._m0[_173], _164, memory_order_relaxed);
                            _200 = _199;
                        }
                        else
                        {
                            _200 = _195;
                        }
                        _204 = uint(_164 >= _200) ^ _185;
                    }
                    else
                    {
                        _204 = 1u;
                    }
                    if (_190 && (_204 != 0u))
                    {
                        uint _210 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_173], 1u, memory_order_relaxed);
                        if (_210 < 255u)
                        {
                            uint _215 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_210], 4294967295u, memory_order_relaxed);
                            uint _218 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_210 + 1u], 1u, memory_order_relaxed);
                        }
                    }
                }
                else
                {
                    if (CBPerPassCustom.CP_Custom_ViewMode.y < 7.0)
                    {
                        float _222 = float((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0]);
                        float _223 = dfdx(_222);
                        int _224 = int(_223);
                        uint _227 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_224));
                        float _228 = dfdy(_222);
                        int _229 = int(_228);
                        uint _232 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_229));
                        float _234 = dfdx(float(_232));
                        int _235 = int(_234);
                        int3 _236 = int3(_224, _229, _235);
                        uint _239 = _232 ^ uint(abs(_235));
                        int3 _247;
                        if (_227 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_224)))
                        {
                            int3 _246 = _236;
                            _246.x = -_224;
                            _247 = _246;
                        }
                        else
                        {
                            _247 = _236;
                        }
                        int3 _256;
                        if (_232 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_247.y)))
                        {
                            int3 _255 = _247;
                            _255.y = -_247.y;
                            _256 = _255;
                        }
                        else
                        {
                            _256 = _247;
                        }
                        int3 _265;
                        if (_239 != (_232 * uint(_256.z)))
                        {
                            int3 _264 = _256;
                            _264.z = -_256.z;
                            _265 = _264;
                        }
                        else
                        {
                            _265 = _256;
                        }
                        float _266 = float(_164);
                        float _268 = float(_265.x);
                        float _269 = dfdx(_266);
                        float _274 = float(_265.y);
                        float _275 = dfdy(_266);
                        uint _278 = uint(_266 + (_274 * _275));
                        float _279 = float(_278);
                        float _282 = dfdx(_279);
                        bool _286 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                        uint _316;
                        if (_286 && true)
                        {
                            uint _291 = DepthTarget._m0[_173];
                            uint _295 = DepthTarget._m0[_173 + uint(_265.x)];
                            float _298 = float(_173) + (CBPerPassCustom.CP_Custom_ViewMode.z * _274);
                            uint _301 = DepthTarget._m0[uint(_298)];
                            uint _305 = DepthTarget._m0[uint(_298 + _268)];
                            if (_183 != 0u)
                            {
                                uint _310 = atomic_fetch_max_explicit((device atomic_uint*)&DepthTarget._m0[_173], _164, memory_order_relaxed);
                            }
                            _316 = uint(any(uint4(_164, uint(_266 + (_268 * _269)), _278, uint(_279 + (float(_265.z) * _282))) >= uint4(_291, _295, _301, _305))) ^ _185;
                        }
                        else
                        {
                            _316 = 1u;
                        }
                        if (_286 && (_316 != 0u))
                        {
                            uint _326 = atomic_fetch_add_explicit((device atomic_uint*)&StatsTarget._m0[((((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] + _227) + _232) + _239) - 1u], 1u, memory_order_relaxed);
                            uint _328 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_173], 1u, memory_order_relaxed);
                            if (_328 < 255u)
                            {
                                uint _333 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_328], 4294967295u, memory_order_relaxed);
                                uint _336 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_328 + 1u], 1u, memory_order_relaxed);
                            }
                            bool _338 = !(_227 != 0u);
                            if (_338)
                            {
                                uint _344 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_173 + uint(_265.x)], 1u, memory_order_relaxed);
                                if (_344 < 255u)
                                {
                                    uint _349 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_344], 4294967295u, memory_order_relaxed);
                                    uint _352 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_344 + 1u], 1u, memory_order_relaxed);
                                }
                            }
                            if ((!(_232 != 0u)) && (!(_239 != 0u)))
                            {
                                float _362 = float(_173) + (CBPerPassCustom.CP_Custom_ViewMode.z * _274);
                                uint _365 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[uint(_362)], 1u, memory_order_relaxed);
                                if (_365 < 255u)
                                {
                                    uint _370 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_365], 4294967295u, memory_order_relaxed);
                                    uint _373 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_365 + 1u], 1u, memory_order_relaxed);
                                }
                                if (_338)
                                {
                                    uint _379 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[uint(_362 + _268)], 1u, memory_order_relaxed);
                                    if (_379 < 255u)
                                    {
                                        uint _384 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_379], 4294967295u, memory_order_relaxed);
                                        uint _387 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_379 + 1u], 1u, memory_order_relaxed);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            _390 = select(float4(0.0), float4(0.0), bool4(_159));
        }
        _391 = _390;
    }
    out.out_var_SV_Target0 = _391;
    return out;
}

