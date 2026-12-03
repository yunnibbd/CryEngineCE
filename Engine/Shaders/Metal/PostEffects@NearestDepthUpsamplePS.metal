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

struct type_PER_BATCH
{
    float4 texToTexParams0;
};

constant spvUnsafeArray<uint2, 4> _54 = spvUnsafeArray<uint2, 4>({ uint2(0u), uint2(1u, 0u), uint2(1u), uint2(0u, 1u) });

struct NearestDepthUpsamplePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct NearestDepthUpsamplePS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment NearestDepthUpsamplePS_out NearestDepthUpsamplePS(NearestDepthUpsamplePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> HalfResColor [[texture(0)]], texture2d<float> HalfResDepth [[texture(1)]], texture2d<float> FullResDepth [[texture(2)]], sampler SampStatePoint [[sampler(0)]], sampler SampStateLinear [[sampler(1)]])
{
    NearestDepthUpsamplePS_out out = {};
    float4 _62 = FullResDepth.sample(SampStatePoint, in.in_var_TEXCOORD0);
    float _63 = _62.x;
    float4 _67 = HalfResDepth.gather(SampStatePoint, in.in_var_TEXCOORD0, int2(0), component::x);
    spvUnsafeArray<float, 4> _72 = spvUnsafeArray<float, 4>({ _67.w, _67.z, _67.y, _67.x });
    spvUnsafeArray<float, 4> _57 = _72;
    uint _77;
    bool _79;
    _77 = 0u;
    _79 = false;
    float _74 = 1.0;
    uint _81 = 0u;
    for (; _81 < 4u; )
    {
        float _88 = abs(_57[_81] - _63);
        bool _89 = _88 < _74;
        _74 = _89 ? _88 : _74;
        _77 = _89 ? _81 : _77;
        _79 = (_88 > (0.100000001490116119384765625 * _63)) ? true : _79;
        _81++;
        continue;
    }
    float4 _124;
    if (!_79)
    {
        _124 = HalfResColor.sample(SampStateLinear, in.in_var_TEXCOORD0, level(0.0));
    }
    else
    {
        float2 _105 = floor((in.in_var_TEXCOORD0 * PER_BATCH.texToTexParams0.zw) - float2(0.5));
        uint2 _113 = uint2(uint(_105.x), uint(_105.y)) + _54[_77];
        int3 _119 = int3(float3(float(_113.x), float(_113.y), 0.0));
        _124 = HalfResColor.read(uint2(_119.xy), _119.z);
    }
    out.out_var_SV_Target0 = _124;
    return out;
}

