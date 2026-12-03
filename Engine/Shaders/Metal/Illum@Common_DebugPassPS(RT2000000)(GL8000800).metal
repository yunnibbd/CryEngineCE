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

struct Common_DebugPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Common_DebugPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment Common_DebugPassPS_out Common_DebugPassPS(Common_DebugPassPS_in in [[stage_in]], constant type_CBPerPassCustom& CBPerPassCustom [[buffer(0)]], texture2d<float> texelPerMeterTex [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], texture_buffer<uint> CounterTarget [[texture(2)]], device atomic_uint* CounterTarget_atomic [[buffer(1)]], texture_buffer<uint> DepthTarget [[texture(3)]], device atomic_uint* DepthTarget_atomic [[buffer(2)]], texture_buffer<uint> StatsTarget [[texture(4)]], device atomic_uint* StatsTarget_atomic [[buffer(3)]], texture_buffer<uint> HistogramTarget [[texture(5)]], device atomic_uint* HistogramTarget_atomic [[buffer(4)]], sampler ssMaterialBilinearClamp [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], uint gl_SampleMaskIn [[sample_mask]])
{
    Common_DebugPassPS_out out = {};
    float4 _397;
    if (CBPerPassCustom.CP_Custom_ViewMode.x == 0.0)
    {
        _397 = mix(float4(0.0, 0.699999988079071044921875, 0.89999997615814208984375, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(gl_FragCoord.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    }
    else
    {
        float4 _396;
        if (CBPerPassCustom.CP_Custom_ViewMode.x == 1.0)
        {
            uint2 _97 = uint2(diffuseTex.get_width(), diffuseTex.get_height());
            float _99 = float(_97.x);
            float _101 = float(_97.y);
            float2 _126 = fract((in.in_var_TEXCOORD0.xy * float2(_99, _101)) * float2(0.0625));
            bool _130 = _126.y < 0.5;
            _396 = float4((float3((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy) * 9.9999997473787516355514526367188e-05).xyz) + float3(texelPerMeterTex.sample(ssMaterialBilinearClamp, float2(precise::max((((length(dfdx(in.in_var_TEXCOORD0.xy)) / length(dfdx(in.in_var_TEXCOORD1.xyz))) * _99) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y, (((length(dfdy(in.in_var_TEXCOORD0.xy)) / length(dfdy(in.in_var_TEXCOORD1.xyz))) * _101) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y), 0.0)).xyz)) * ((_126.x < 0.5) ? (_130 ? 0.89999997615814208984375 : 1.0) : (_130 ? 1.0 : 0.89999997615814208984375)), 1.0);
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
                    bool _189 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                    uint _205;
                    if (_189 && true)
                    {
                        uint _201;
                        if (_182 != 0u)
                        {
                            uint _200 = atomic_fetch_max_explicit((device atomic_uint*)&DepthTarget_atomic[_172], _163, memory_order_relaxed);
                            _201 = _200;
                        }
                        else
                        {
                            _201 = DepthTarget.read(uint(_172)).x;
                        }
                        _205 = uint(_163 >= _201) ^ _184;
                    }
                    else
                    {
                        _205 = 1u;
                    }
                    if (_189 && (_205 != 0u))
                    {
                        uint _211 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget_atomic[_172], 1u, memory_order_relaxed);
                        if (_211 < 255u)
                        {
                            uint _216 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget_atomic[_211], 4294967295u, memory_order_relaxed);
                            uint _219 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget_atomic[_211 + 1u], 1u, memory_order_relaxed);
                        }
                    }
                }
                else
                {
                    if (CBPerPassCustom.CP_Custom_ViewMode.y < 7.0)
                    {
                        float _223 = float((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0]);
                        float _224 = dfdx(_223);
                        int _225 = int(_224);
                        uint _228 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_225));
                        float _229 = dfdy(_223);
                        int _230 = int(_229);
                        uint _233 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_230));
                        float _235 = dfdx(float(_233));
                        int _236 = int(_235);
                        int3 _237 = int3(_225, _230, _236);
                        uint _240 = _233 ^ uint(abs(_236));
                        int3 _248;
                        if (_228 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_225)))
                        {
                            int3 _247 = _237;
                            _247.x = -_225;
                            _248 = _247;
                        }
                        else
                        {
                            _248 = _237;
                        }
                        int3 _257;
                        if (_233 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_248.y)))
                        {
                            int3 _256 = _248;
                            _256.y = -_248.y;
                            _257 = _256;
                        }
                        else
                        {
                            _257 = _248;
                        }
                        int3 _266;
                        if (_240 != (_233 * uint(_257.z)))
                        {
                            int3 _265 = _257;
                            _265.z = -_257.z;
                            _266 = _265;
                        }
                        else
                        {
                            _266 = _257;
                        }
                        float _267 = float(_163);
                        float _269 = float(_266.x);
                        float _270 = dfdx(_267);
                        float _275 = float(_266.y);
                        float _276 = dfdy(_267);
                        uint _279 = uint(_267 + (_275 * _276));
                        float _280 = float(_279);
                        float _283 = dfdx(_280);
                        bool _287 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                        uint _322;
                        if (_287 && true)
                        {
                            float _301 = float(_172) + (CBPerPassCustom.CP_Custom_ViewMode.z * _275);
                            if (_182 != 0u)
                            {
                                uint _316 = atomic_fetch_max_explicit((device atomic_uint*)&DepthTarget_atomic[_172], _163, memory_order_relaxed);
                            }
                            _322 = uint(any(uint4(_163, uint(_267 + (_269 * _270)), _279, uint(_280 + (float(_266.z) * _283))) >= uint4(DepthTarget.read(uint(_172)).x, DepthTarget.read(uint((_172 + uint(_266.x)))).x, DepthTarget.read(uint(uint(_301))).x, DepthTarget.read(uint(uint(_301 + _269))).x))) ^ _184;
                        }
                        else
                        {
                            _322 = 1u;
                        }
                        if (_287 && (_322 != 0u))
                        {
                            uint _332 = atomic_fetch_add_explicit((device atomic_uint*)&StatsTarget_atomic[((((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] + _228) + _233) + _240) - 1u], 1u, memory_order_relaxed);
                            uint _334 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget_atomic[_172], 1u, memory_order_relaxed);
                            if (_334 < 255u)
                            {
                                uint _339 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget_atomic[_334], 4294967295u, memory_order_relaxed);
                                uint _342 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget_atomic[_334 + 1u], 1u, memory_order_relaxed);
                            }
                            bool _344 = !(_228 != 0u);
                            if (_344)
                            {
                                uint _350 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget_atomic[_172 + uint(_266.x)], 1u, memory_order_relaxed);
                                if (_350 < 255u)
                                {
                                    uint _355 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget_atomic[_350], 4294967295u, memory_order_relaxed);
                                    uint _358 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget_atomic[_350 + 1u], 1u, memory_order_relaxed);
                                }
                            }
                            if ((!(_233 != 0u)) && (!(_240 != 0u)))
                            {
                                float _368 = float(_172) + (CBPerPassCustom.CP_Custom_ViewMode.z * _275);
                                uint _371 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget_atomic[uint(_368)], 1u, memory_order_relaxed);
                                if (_371 < 255u)
                                {
                                    uint _376 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget_atomic[_371], 4294967295u, memory_order_relaxed);
                                    uint _379 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget_atomic[_371 + 1u], 1u, memory_order_relaxed);
                                }
                                if (_344)
                                {
                                    uint _385 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget_atomic[uint(_368 + _269)], 1u, memory_order_relaxed);
                                    if (_385 < 255u)
                                    {
                                        uint _390 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget_atomic[_385], 4294967295u, memory_order_relaxed);
                                        uint _393 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget_atomic[_385 + 1u], 1u, memory_order_relaxed);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            _396 = select(float4(0.0), float4(0.0), bool4(_158));
        }
        _397 = _396;
    }
    out.out_var_SV_Target0 = _397;
    return out;
}

