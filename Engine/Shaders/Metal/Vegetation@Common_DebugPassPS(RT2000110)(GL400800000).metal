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
    float _0CapOpacityFalloff_1_2_3;
    float4 TransmittanceColor;
    float2 _0NormalViewDependency_1BackDiffuseMultiplier_2_3;
    char _m5_pad[40];
    float _0VertexAlphaBlendFactor_1_2_3;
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

constant spvUnsafeArray<float, 8> _117 = spvUnsafeArray<float, 8>({ 0.0, 0.5, 0.25, 0.75, 0.0625, 0.5625, 0.3125, 0.8125 });
constant spvUnsafeArray<float, 8> _118 = spvUnsafeArray<float, 8>({ 0.375, 0.875, 0.125, 0.625, 0.4375, 0.9375, 0.1875, 0.6875 });
constant spvUnsafeArray<float, 8> _119 = spvUnsafeArray<float, 8>({ 0.09375, 0.59375, 0.34375, 0.84375, 0.03125, 0.53125, 0.28125, 0.78125 });
constant spvUnsafeArray<float, 8> _120 = spvUnsafeArray<float, 8>({ 0.46875, 0.96875, 0.21875, 0.71875, 0.40625, 0.90625, 0.15625, 0.65625 });
constant spvUnsafeArray<spvUnsafeArray<float, 8>, 4> _121 = spvUnsafeArray<spvUnsafeArray<float, 8>, 4>({ spvUnsafeArray<float, 8>({ 0.0, 0.5, 0.25, 0.75, 0.0625, 0.5625, 0.3125, 0.8125 }), spvUnsafeArray<float, 8>({ 0.375, 0.875, 0.125, 0.625, 0.4375, 0.9375, 0.1875, 0.6875 }), spvUnsafeArray<float, 8>({ 0.09375, 0.59375, 0.34375, 0.84375, 0.03125, 0.53125, 0.28125, 0.78125 }), spvUnsafeArray<float, 8>({ 0.46875, 0.96875, 0.21875, 0.71875, 0.40625, 0.90625, 0.15625, 0.65625 }) });

struct Common_DebugPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Common_DebugPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment Common_DebugPassPS_out Common_DebugPassPS(Common_DebugPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerPassCustom& CBPerPassCustom [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], device type_RWStructuredBuffer_uint& CounterTarget [[buffer(3)]], device type_RWStructuredBuffer_uint& DepthTarget [[buffer(4)]], device type_RWStructuredBuffer_uint& StatsTarget [[buffer(5)]], device type_RWStructuredBuffer_uint& HistogramTarget [[buffer(6)]], texture2d<float> texelPerMeterTex [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], sampler ssMaterialBilinearClamp [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], uint gl_SampleMaskIn [[sample_mask]])
{
    Common_DebugPassPS_out out = {};
    float4 _137 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    bool _142 = (_137.w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0;
    int2 _146 = int2(gl_FragCoord.xy);
    bool _159 = (float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_121[_146.y & 3][_146.x & 7] - abs(CBPerDraw.CD_CustomData.w))) < 0.0;
    float4 _471;
    if (CBPerPassCustom.CP_Custom_ViewMode.x == 0.0)
    {
        _471 = mix(float4(0.0, 0.699999988079071044921875, 0.89999997615814208984375, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(gl_FragCoord.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    }
    else
    {
        float4 _464;
        if (CBPerPassCustom.CP_Custom_ViewMode.x == 1.0)
        {
            uint2 _404 = uint2(diffuseTex.get_width(), diffuseTex.get_height());
            float _406 = float(_404.x);
            float _408 = float(_404.y);
            float2 _432 = fract((in.in_var_TEXCOORD0.xy * float2(_406, _408)) * float2(0.0625));
            bool _436 = _432.y < 0.5;
            _464 = float4((float3((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy) * 9.9999997473787516355514526367188e-05).xyz) + float3(texelPerMeterTex.sample(ssMaterialBilinearClamp, float2(precise::max((((length(dfdx(in.in_var_TEXCOORD0.xy)) / length(dfdx(in.in_var_TEXCOORD1.xyz))) * _406) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y, (((length(dfdy(in.in_var_TEXCOORD0.xy)) / length(dfdy(in.in_var_TEXCOORD1.xyz))) * _408) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y), 0.0)).xyz)) * ((_432.x < 0.5) ? (_436 ? 0.89999997615814208984375 : 1.0) : (_436 ? 1.0 : 0.89999997615814208984375)), 1.0);
        }
        else
        {
            bool _170 = CBPerPassCustom.CP_Custom_ViewMode.x == 2.0;
            if (_170)
            {
                uint _175 = as_type<uint>(gl_FragCoord.z);
                uint _184 = uint((gl_FragCoord.y * CBPerPassCustom.CP_Custom_ViewMode.z) + gl_FragCoord.x);
                bool _190 = CBPerPassCustom.CP_Custom_ViewMode.y == 3.0;
                bool _192 = CBPerPassCustom.CP_Custom_ViewMode.y == 6.0;
                uint _196 = uint(_190 || _192);
                uint _198 = (_142 || _159) ? 0u : uint((((CBPerPassCustom.CP_Custom_ViewMode.y == 2.0) || (CBPerPassCustom.CP_Custom_ViewMode.y == 5.0)) || _190) || _192);
                if (CBPerPassCustom.CP_Custom_ViewMode.y < 4.0)
                {
                    bool _372 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                    uint _386;
                    if (_372 && true)
                    {
                        uint _377 = DepthTarget._m0[_184];
                        uint _382;
                        if (_198 != 0u)
                        {
                            uint _381 = atomic_fetch_max_explicit((device atomic_uint*)&DepthTarget._m0[_184], _175, memory_order_relaxed);
                            _382 = _381;
                        }
                        else
                        {
                            _382 = _377;
                        }
                        _386 = uint(_175 >= _382) ^ _196;
                    }
                    else
                    {
                        _386 = 1u;
                    }
                    if (_372 && (_386 != 0u))
                    {
                        uint _392 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_184], 1u, memory_order_relaxed);
                        if (_392 < 255u)
                        {
                            uint _397 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_392], 4294967295u, memory_order_relaxed);
                            uint _400 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_392 + 1u], 1u, memory_order_relaxed);
                        }
                    }
                }
                else
                {
                    if (CBPerPassCustom.CP_Custom_ViewMode.y < 7.0)
                    {
                        float _206 = float((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0]);
                        float _207 = dfdx(_206);
                        int _208 = int(_207);
                        uint _211 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_208));
                        float _212 = dfdy(_206);
                        int _213 = int(_212);
                        uint _216 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] ^ uint(abs(_213));
                        float _218 = dfdx(float(_216));
                        int _219 = int(_218);
                        int3 _220 = int3(_208, _213, _219);
                        uint _223 = _216 ^ uint(abs(_219));
                        int3 _231;
                        if (_211 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_208)))
                        {
                            int3 _230 = _220;
                            _230.x = -_208;
                            _231 = _230;
                        }
                        else
                        {
                            _231 = _220;
                        }
                        int3 _240;
                        if (_216 != ((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] * uint(_231.y)))
                        {
                            int3 _239 = _231;
                            _239.y = -_231.y;
                            _240 = _239;
                        }
                        else
                        {
                            _240 = _231;
                        }
                        int3 _249;
                        if (_223 != (_216 * uint(_240.z)))
                        {
                            int3 _248 = _240;
                            _248.z = -_240.z;
                            _249 = _248;
                        }
                        else
                        {
                            _249 = _240;
                        }
                        float _250 = float(_175);
                        float _252 = float(_249.x);
                        float _253 = dfdx(_250);
                        float _258 = float(_249.y);
                        float _259 = dfdy(_250);
                        uint _262 = uint(_250 + (_258 * _259));
                        float _263 = float(_262);
                        float _266 = dfdx(_263);
                        bool _270 = (spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] != 0u;
                        uint _300;
                        if (_270 && true)
                        {
                            uint _275 = DepthTarget._m0[_184];
                            uint _279 = DepthTarget._m0[_184 + uint(_249.x)];
                            float _282 = float(_184) + (CBPerPassCustom.CP_Custom_ViewMode.z * _258);
                            uint _285 = DepthTarget._m0[uint(_282)];
                            uint _289 = DepthTarget._m0[uint(_282 + _252)];
                            if (_198 != 0u)
                            {
                                uint _294 = atomic_fetch_max_explicit((device atomic_uint*)&DepthTarget._m0[_184], _175, memory_order_relaxed);
                            }
                            _300 = uint(any(uint4(_175, uint(_250 + (_252 * _253)), _262, uint(_263 + (float(_249.z) * _266))) >= uint4(_275, _279, _285, _289))) ^ _196;
                        }
                        else
                        {
                            _300 = 1u;
                        }
                        if (_270 && (_300 != 0u))
                        {
                            uint _310 = atomic_fetch_add_explicit((device atomic_uint*)&StatsTarget._m0[((((spvUnsafeArray<uint, 1>({ uint(gl_SampleMaskIn) }))[0] + _211) + _216) + _223) - 1u], 1u, memory_order_relaxed);
                            uint _312 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_184], 1u, memory_order_relaxed);
                            if (_312 < 255u)
                            {
                                uint _317 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_312], 4294967295u, memory_order_relaxed);
                                uint _320 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_312 + 1u], 1u, memory_order_relaxed);
                            }
                            bool _322 = !(_211 != 0u);
                            if (_322)
                            {
                                uint _328 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[_184 + uint(_249.x)], 1u, memory_order_relaxed);
                                if (_328 < 255u)
                                {
                                    uint _333 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_328], 4294967295u, memory_order_relaxed);
                                    uint _336 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_328 + 1u], 1u, memory_order_relaxed);
                                }
                            }
                            if ((!(_216 != 0u)) && (!(_223 != 0u)))
                            {
                                float _346 = float(_184) + (CBPerPassCustom.CP_Custom_ViewMode.z * _258);
                                uint _349 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[uint(_346)], 1u, memory_order_relaxed);
                                if (_349 < 255u)
                                {
                                    uint _354 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_349], 4294967295u, memory_order_relaxed);
                                    uint _357 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_349 + 1u], 1u, memory_order_relaxed);
                                }
                                if (_322)
                                {
                                    uint _363 = atomic_fetch_add_explicit((device atomic_uint*)&CounterTarget._m0[uint(_346 + _252)], 1u, memory_order_relaxed);
                                    if (_363 < 255u)
                                    {
                                        uint _368 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_363], 4294967295u, memory_order_relaxed);
                                        uint _371 = atomic_fetch_add_explicit((device atomic_uint*)&HistogramTarget._m0[_363 + 1u], 1u, memory_order_relaxed);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            _464 = select(float4(0.0), float4(0.0), bool4(_170));
        }
        _471 = _464;
    }
    if (float((_142 || _159) ? (-1) : 1) < 0.0)
    {
        discard_fragment();
    }
    out.out_var_SV_Target0 = _471;
    return out;
}

