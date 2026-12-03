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

template <typename ImageT>
void spvImageFence(ImageT img) { img.fence(); }

struct type_CBPerPassCustom
{
    float4 CP_Custom_ViewMode;
};

constant float2 _74 = {};
constant int3 _75 = {};

struct Common_DebugPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Common_DebugPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment Common_DebugPassPS_out Common_DebugPassPS(Common_DebugPassPS_in in [[stage_in]], constant type_CBPerPassCustom& CBPerPassCustom [[buffer(0)]], texture2d<float> texelPerMeterTex [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], texture_buffer<uint, access::read_write> CounterTarget [[texture(2)]], texture_buffer<uint, access::read_write> DepthTarget [[texture(3)]], texture_buffer<uint, access::read_write> StatsTarget [[texture(4)]], texture_buffer<uint, access::read_write> HistogramTarget [[texture(5)]], sampler ssMaterialBilinearClamp [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], uint gl_SampleMaskIn [[sample_mask]])
{
    Common_DebugPassPS_out out = {};
    float4 _403;
    if (CBPerPassCustom.CP_Custom_ViewMode.x == 0.0)
    {
        _403 = mix(float4(0.0, 0.699999988079071044921875, 0.89999997615814208984375, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(gl_FragCoord.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    }
    else
    {
        float4 _402;
        if (CBPerPassCustom.CP_Custom_ViewMode.x == 1.0)
        {
            uint2 _99 = uint2(diffuseTex.get_width(), diffuseTex.get_height());
            float _101 = float(_99.x);
            float2 _102;
            _102.x = _101;
            float _104 = float(_99.y);
            _102.y = _104;
            float2 _129 = fract((in.in_var_TEXCOORD0.xy * _102) * float2(0.0625));
            bool _133 = _129.y < 0.5;
            _402 = float4((float3((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy) * 9.9999997473787516355514526367188e-05).xyz) + float3(texelPerMeterTex.sample(ssMaterialBilinearClamp, float2(fast::max((((length(dfdx(in.in_var_TEXCOORD0.xy)) / length(dfdx(in.in_var_TEXCOORD1.xyz))) * _101) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y, (((length(dfdy(in.in_var_TEXCOORD0.xy)) / length(dfdy(in.in_var_TEXCOORD1.xyz))) * _104) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y), 0.0)).xyz)) * ((_129.x < 0.5) ? (_133 ? 0.89999997615814208984375 : 1.0) : (_133 ? 1.0 : 0.89999997615814208984375)), 1.0);
        }
        else
        {
            bool _160 = CBPerPassCustom.CP_Custom_ViewMode.x == 2.0;
            if (_160)
            {
                uint _164 = as_type<uint>(gl_FragCoord.z);
                uint _171 = uint((gl_FragCoord.y * CBPerPassCustom.CP_Custom_ViewMode.z) + gl_FragCoord.x);
                bool _177 = CBPerPassCustom.CP_Custom_ViewMode.y == 3.0;
                bool _179 = CBPerPassCustom.CP_Custom_ViewMode.y == 6.0;
                uint _181 = uint((((CBPerPassCustom.CP_Custom_ViewMode.y == 2.0) || (CBPerPassCustom.CP_Custom_ViewMode.y == 5.0)) || _177) || _179);
                uint _183 = uint(_177 || _179);
                if (CBPerPassCustom.CP_Custom_ViewMode.y < 4.0)
                {
                    bool _188 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                    uint _204;
                    if (_188 && true)
                    {
                        spvImageFence(DepthTarget);
                        uint _200;
                        if (_181 != 0u)
                        {
                            uint _199 = DepthTarget.atomic_fetch_max(_171, _164).x;
                            _200 = _199;
                        }
                        else
                        {
                            _200 = DepthTarget.read(uint(_171)).x;
                        }
                        _204 = uint(_164 >= _200) ^ _183;
                    }
                    else
                    {
                        _204 = 1u;
                    }
                    if (_188 && (_204 != 0u))
                    {
                        uint _210 = CounterTarget.atomic_fetch_add(_171, 1u).x;
                        if (_210 < 255u)
                        {
                            uint _216 = HistogramTarget.atomic_fetch_add(_210 + 0u, 4294967295u).x;
                            uint _219 = HistogramTarget.atomic_fetch_add(_210 + 1u, 1u).x;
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
                        int3 _226;
                        _226.x = _225;
                        uint _229 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_225));
                        float _230 = dfdy(_223);
                        int _231 = int(_230);
                        _226.y = _231;
                        uint _235 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_231));
                        float _237 = dfdx(float(_235));
                        int _238 = int(_237);
                        _226.z = _238;
                        uint _242 = _235 ^ uint(abs(_238));
                        int3 _250;
                        if (_229 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_225)))
                        {
                            int3 _249 = _226;
                            _249.x = -_225;
                            _250 = _249;
                        }
                        else
                        {
                            _250 = _226;
                        }
                        int3 _259;
                        if (_235 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_250.y)))
                        {
                            int3 _258 = _250;
                            _258.y = -_250.y;
                            _259 = _258;
                        }
                        else
                        {
                            _259 = _250;
                        }
                        int3 _268;
                        if (_242 != (_235 * uint(_259.z)))
                        {
                            int3 _267 = _259;
                            _267.z = -_259.z;
                            _268 = _267;
                        }
                        else
                        {
                            _268 = _259;
                        }
                        float _269 = float(_164);
                        float _271 = float(_268.x);
                        float _272 = dfdx(_269);
                        float _277 = float(_268.y);
                        float _278 = dfdy(_269);
                        uint _281 = uint(_269 + (_277 * _278));
                        float _282 = float(_281);
                        float _285 = dfdx(_282);
                        bool _289 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                        uint _324;
                        if (_289 && true)
                        {
                            spvImageFence(DepthTarget);
                            spvImageFence(DepthTarget);
                            float _303 = float(_171) + (CBPerPassCustom.CP_Custom_ViewMode.z * _277);
                            spvImageFence(DepthTarget);
                            spvImageFence(DepthTarget);
                            if (_181 != 0u)
                            {
                                uint _318 = DepthTarget.atomic_fetch_max(_171, _164).x;
                            }
                            _324 = uint(any(uint4(_164, uint(_269 + (_271 * _272)), _281, uint(_282 + (float(_268.z) * _285))) >= uint4(DepthTarget.read(uint(_171)).x, DepthTarget.read(uint((_171 + uint(_268.x)))).x, DepthTarget.read(uint(uint(_303))).x, DepthTarget.read(uint(uint(_303 + _271))).x))) ^ _183;
                        }
                        else
                        {
                            _324 = 1u;
                        }
                        if (_289 && (_324 != 0u))
                        {
                            uint _334 = StatsTarget.atomic_fetch_add(((((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] + _229) + _235) + _242) - 1u, 1u).x;
                            uint _336 = CounterTarget.atomic_fetch_add(_171, 1u).x;
                            if (_336 < 255u)
                            {
                                uint _342 = HistogramTarget.atomic_fetch_add(_336 + 0u, 4294967295u).x;
                                uint _345 = HistogramTarget.atomic_fetch_add(_336 + 1u, 1u).x;
                            }
                            bool _347 = !(_229 != 0u);
                            if (_347)
                            {
                                uint _353 = CounterTarget.atomic_fetch_add(_171 + uint(_268.x), 1u).x;
                                if (_353 < 255u)
                                {
                                    uint _359 = HistogramTarget.atomic_fetch_add(_353 + 0u, 4294967295u).x;
                                    uint _362 = HistogramTarget.atomic_fetch_add(_353 + 1u, 1u).x;
                                }
                            }
                            if ((!(_235 != 0u)) && (!(_242 != 0u)))
                            {
                                float _372 = float(_171) + (CBPerPassCustom.CP_Custom_ViewMode.z * _277);
                                uint _375 = CounterTarget.atomic_fetch_add(uint(_372), 1u).x;
                                if (_375 < 255u)
                                {
                                    uint _381 = HistogramTarget.atomic_fetch_add(_375 + 0u, 4294967295u).x;
                                    uint _384 = HistogramTarget.atomic_fetch_add(_375 + 1u, 1u).x;
                                }
                                if (_347)
                                {
                                    uint _390 = CounterTarget.atomic_fetch_add(uint(_372 + _271), 1u).x;
                                    if (_390 < 255u)
                                    {
                                        uint _396 = HistogramTarget.atomic_fetch_add(_390 + 0u, 4294967295u).x;
                                        uint _399 = HistogramTarget.atomic_fetch_add(_390 + 1u, 1u).x;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            _402 = select(float4(0.0), float4(0.0), bool4(_160));
        }
        _403 = _402;
    }
    out.out_var_SV_Target0 = _403;
    return out;
}

